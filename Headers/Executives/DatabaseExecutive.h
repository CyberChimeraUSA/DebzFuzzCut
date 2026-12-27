#ifndef EXEC_DATABASE
#define EXEC_DATABASE

#include "../Common/Database/SqlError.h"

#include "../Interfaces/IExecutive.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/MessageQueues/MessageQueue.h"
#include "../DataStore/MessageTransactionQueueRegistry.h"

#include "../Common/Database/SqliteOrm.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include "../Common/Data/SchemaSpineData.h"
#include "../Common/Data/SchemaResultsData.h"
#include "../Common/Data/SchemaBinariesData.h"
#include "../Common/Data/SchemaMapThreadsData.h"
#include "../Common/Data/SchemaRegSnapshotData.h"
#include "../Common/Data/SchemaWindowsData.h"

#include <thread>
#include <functional>
#include <barrier>
#include <variant>
#include <future>
#include <format>

class DatabaseExecutive : public IExecutive
{
private:

	//---------------------------------
	// Private Data Structures
	//---------------------------------

	//Constants
	const uint32_t m_u32ExecId = ConstRootExecId;
	const std::string m_strExecType = "DatabaseExecutive";

	//Primitive types
	bool m_bTxnFlush = false;

	//Standard types
	std::barrier<> m_barSyncPoint; //Syncs Start() and DbWriteManagerThread ()
	std::function<void(std::string)> m_fxnCallbackShutdown; //Triggers shutdown
	std::jthread m_jtDbWriteManager; //Entry point DbWriteManagerThread, used in conjunction with m_syncPoint
	std::shared_ptr<MessageQueue<std::unique_ptr<Job>>> m_spMessageQueue; //Ingestion queue
	std::shared_ptr<spdlog::logger> m_spLogger; //Logger
	std::string m_strTimeCreated; //Timestamp created
	std::unique_ptr<SqliteOrm> m_upSqliteOrm; //Sqlite ORM

	//---------------------------------
	// Private Functions
	//---------------------------------
	
	//Handlers
	void HandlePayload(SchemaBinariesData schema);
	void HandlePayload(SchemaMapThreadsData schema);
	void HandlePayload(SchemaRegSnapshotData schema);
	void HandlePayload(SchemaResultsData schema);
	void HandlePayload(SchemaSpineData schema);
	void HandlePayload(SchemaThreadMetadataData schema);
	void HandlePayload(SchemaWindowsData schema);

	//Message Processing
	void ProcessMessageData(std::unique_ptr<Job> data);

	void DbWriteManager(std::stop_token st);

public:
	//---------------------------------
	// Special Functions
	//---------------------------------
	
	//Constructors/Destructors
	explicit DatabaseExecutive(std::function<void(std::string)> shutdown);
	virtual ~DatabaseExecutive();

	//---------------------------------
	// Public Functions
	//---------------------------------
	
	//Virtual overrides
	virtual std::string GetCreatedTime() override;
	
	//Core
	virtual void Start() override;
	virtual void Stop() override;
};

#endif