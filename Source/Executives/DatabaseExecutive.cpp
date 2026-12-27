
#include "../../Headers/Executives/DatabaseExecutive.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../Headers/DataStore/ConfigRegistry.h"

//-------------------------------------------
/// <summary>
/// Constructor
/// - Stores/Reports start time
/// - Allocates/Registers a message queue
/// - Allocate sqlite orm
/// </summary>
//-------------------------------------------
DatabaseExecutive::DatabaseExecutive(std::function<void(std::string)> shutdown)
	:m_fxnCallbackShutdown(std::move(shutdown))
	,m_barSyncPoint(2)
{
	//Created time
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");

	//Message queue allocation and registration
	m_spMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<Job>>>(ConstMaxErrorQueueSize);
	MessageTransactionQueueRegistry::RegisterQueue(m_strExecType, m_u32ExecId, m_spMessageQueue);

	//Sqlite allocation
	m_upSqliteOrm = std::make_unique<SqliteOrm>();

	//Log
	m_spLogger->info(std::format("{} was created at {} | ExecId {}", m_strExecType, m_strTimeCreated, m_u32ExecId));

	//Add metrics
	OperationsRegistry::ExecsCreated.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Destructor
/// - Triggers management thread to stop
///	- Unregisters queue
///	- Reports exit time
/// </summary>
//-------------------------------------------
DatabaseExecutive::~DatabaseExecutive()
{
	//Stop management thread
	Stop();

	//Unregister queue
	auto isUnregistered = MessageTransactionQueueRegistry::UnregisterQueue(m_strExecType, m_u32ExecId);
	m_spMessageQueue.reset();

	//Close/Free sqlite connection
	m_upSqliteOrm->CloseConnection(m_u32ExecId);
	m_upSqliteOrm.reset();

	//Log and free logger
	m_spLogger->info(std::format("{} was destroyed at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
	m_spLogger.reset();

	//Add metrics
	OperationsRegistry::ExecsCreated.EraseValueOfType_string(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Write manager
/// </summary>
/// <param name="st"></param>
//-------------------------------------------
void DatabaseExecutive::DbWriteManager(std::stop_token st)
{
	try
	{
		const auto& databaseSettings = ConfigRegistry::GetSystemDatabaseSettings();

		m_upSqliteOrm->OpenConnection(m_u32ExecId, databaseSettings.m_strDatabasePath, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI);

		//Drop reverse order
		if (databaseSettings.m_bDropOnRestart)
		{
#if defined (_WIN32) || defined(_WIN64)
			m_upSqliteOrm->DropTable<SchemaWindowsData>(m_u32ExecId);
#endif
			m_upSqliteOrm->DropTable<SchemaThreadMetadataData>(m_u32ExecId);
			m_upSqliteOrm->DropTable<SchemaRegSnapshotData>(m_u32ExecId);
			m_upSqliteOrm->DropTable<SchemaMapThreadsData>(m_u32ExecId);
			m_upSqliteOrm->DropTable<SchemaBinariesData>(m_u32ExecId);
			m_upSqliteOrm->DropTable<SchemaResultsData>(m_u32ExecId);
			m_upSqliteOrm->DropTable<SchemaSpineData>(m_u32ExecId);
		}

		m_upSqliteOrm->MakeTable<SchemaSpineData>(m_u32ExecId);
		m_upSqliteOrm->MakeTable<SchemaResultsData>(m_u32ExecId);
		m_upSqliteOrm->MakeTable<SchemaBinariesData>(m_u32ExecId);
		m_upSqliteOrm->MakeTable<SchemaMapThreadsData>(m_u32ExecId);
		m_upSqliteOrm->MakeTable<SchemaRegSnapshotData>(m_u32ExecId);
		m_upSqliteOrm->MakeTable<SchemaThreadMetadataData>(m_u32ExecId);
#if defined (_WIN32) || defined(_WIN64)
		m_upSqliteOrm->MakeTable<SchemaWindowsData>(m_u32ExecId);
#endif

		m_barSyncPoint.arrive_and_wait();

		uint32_t dataCount = 0;
		auto start = std::chrono::steady_clock::now();

		//Core processing loop
		while (!st.stop_requested())
		{
			//Check elapsed time. If 'expired, set flush flag, reset timer
			//TODO: Research doing a better time check, doing a duration_cast every iteration feel expensive
			auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
			if (elapsed >= std::chrono::milliseconds(databaseSettings.m_u32MaxTxnQueueWait))
			{
				m_bTxnFlush = true;
				start = std::chrono::steady_clock::now();
			}

			//Handle incoming messages
			auto opt = m_spMessageQueue->PopWait(databaseSettings.m_u32MaxMsgQueueWait);
			if (opt.has_value())
			{
				//Begin TXN at first message
				if (!dataCount)
				{
					m_upSqliteOrm->TransactionBegin(m_u32ExecId);
				}

				//Track messages, once batch max is reached set flush flag
				if (++dataCount >= databaseSettings.m_u32MaxTxns)
				{
					m_bTxnFlush = true;
				}

				//Try to write, rollback on failures
				try
				{
					std::unique_ptr<Job, std::default_delete<Job>> ptr = std::move(*opt);
					ProcessMessageData(std::move(ptr));
				}
				catch (std::exception& ex)
				{
					m_spLogger->error(std::format("{} caught exception {} in DbWriteManagerThread (Mid-Transaction), rolling back | ExecId {}", m_strExecType, ex.what(), m_u32ExecId));
					m_upSqliteOrm->TransactionRollback(m_u32ExecId);
					m_bTxnFlush = false;
					dataCount = 0;
				}
			}

			if (dataCount && m_bTxnFlush)
			{
				m_upSqliteOrm->TransactionCommit(m_u32ExecId);
				dataCount = 0;
				m_bTxnFlush = false;
			}
		}

		//Flush last transaction
		if (dataCount > 0)
		{
			m_upSqliteOrm->TransactionCommit(m_u32ExecId);
			dataCount = 0;
			m_bTxnFlush = false;
		}
	}
	catch (std::exception& ex)
	{
		m_spLogger->error(std::format("{} caught exception {} in DbWriteManagerThread | ExecId {}", m_strExecType, ex.what(), m_u32ExecId));
		m_fxnCallbackShutdown(std::format("{} caught exception {} in DbWriteManagerThread | ExecId {}", m_strExecType, ex.what(), m_u32ExecId));
	}
}

//-------------------------------------------
/// <summary>
/// - Get created time
/// </summary>
/// <returns></returns>
//-------------------------------------------
std::string DatabaseExecutive::GetCreatedTime()
{
	return m_strTimeCreated;
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaThreadMetadataData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaThreadMetadataData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaBinariesData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaBinariesData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaMapThreadsData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaMapThreadsData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaRegSnapshotData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaRegSnapshotData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaResultsData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaResultsData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaSpineData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaSpineData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Handler for SchemaWindowsData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DatabaseExecutive::HandlePayload(SchemaWindowsData schema)
{
	m_upSqliteOrm->InsertData(m_u32ExecId, schema);
	if (schema.m_bFlushTxn)
	{
		m_bTxnFlush = true;
	}

	auto rowId = m_upSqliteOrm->WrapperGetLastRowId(m_u32ExecId);
}

//-------------------------------------------
/// <summary>
/// - Process message data
/// </summary>
/// <param name="data"></param>
//-------------------------------------------
void DatabaseExecutive::ProcessMessageData(std::unique_ptr<Job> data)
{
	std::visit([&](auto&& payload) { HandlePayload(payload); }, data->schema);
	data->done.set_value();

	//Writer.......
	data.reset();
}

//-------------------------------------------
/// <summary>
/// - Start database manager
/// </summary>
//-------------------------------------------
void DatabaseExecutive::Start()
{
	m_spLogger->info(std::format("{} was started at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

	//Start manager
	m_jtDbWriteManager = std::jthread([&](std::stop_token st) { DbWriteManager(st); });

	//Wait until threads allocated
	m_barSyncPoint.arrive_and_wait();

	//Add metrics
	OperationsRegistry::ExecsRunning.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Stop database manager
/// </summary>
//-------------------------------------------
void DatabaseExecutive::Stop()
{
	//Stop thread
	if (m_jtDbWriteManager.joinable())
	{
		m_spLogger->info(std::format("{} triggered stop at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
		m_jtDbWriteManager.request_stop();
		m_spMessageQueue->Shutdown();
		m_jtDbWriteManager.join();
		m_spLogger->info(std::format("{} was stopped at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
		
		//Add metrics
		OperationsRegistry::ExecsRunning.EraseValueOfType_string(m_u32ExecId, m_strExecType);
	}
}