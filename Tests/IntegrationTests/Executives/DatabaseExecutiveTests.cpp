#include <gtest/gtest.h>

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"


#include <memory>
#include <filesystem>
#include <format>
#include <barrier>
#include <latch>
#include <future>
#include <thread>
#include <semaphore>

#include "../../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../../Headers/DataStore/MessageTransactionQueueRegistry.h"
#include "../../../Headers/Executives/DatabaseExecutive.h"
#include "../../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../../Headers/DataStore/ConfigRegistry.h"

#include "../../../Headers/Common/Helpers/TimeHelper.h"
class DatabaseExecutiveTests : public ::testing::Test
{
public:
	static inline std::string logName = "DatabaseExecutiveTests.log";
	static inline std::string m_strTestName;

	static void SetUpTestSuite()
	{
		SetupLogs(logName);
		const ::testing::TestSuite* testInfo = ::testing::UnitTest::GetInstance()->current_test_suite();
		auto logger = spdlog::get("MainTestLog");
		logger->info("Starting TestSuite: {}", testInfo->name());

	}

	static void TearDownTestSuite()
	{
		const ::testing::TestSuite* testInfo = ::testing::UnitTest::GetInstance()->current_test_suite();
		auto logger = spdlog::get("MainTestLog");
		logger->info("Stopping TestSuite: {}\n", testInfo->name());
	}

protected:

	void SetUp()override
	{
		const ::testing::TestInfo* testInfo = ::testing::UnitTest::GetInstance()->current_test_info();
		auto logger = spdlog::get("MainTestLog");
		logger->info("Starting Test: {}.{}", testInfo->test_suite_name(), testInfo->name());
		logger->info("--------------------------");
		m_strTestName = testInfo->name();
		logger->flush();
	}
	void TearDown()override
	{
		const ::testing::TestInfo* testInfo = ::testing::UnitTest::GetInstance()->current_test_info();
		auto logger = spdlog::get("MainTestLog");
		logger->info("--------------------------");
		logger->info("Ending Test: {}.{}", testInfo->test_suite_name(), testInfo->name());
		logger->flush();
	}

	static void SetupLogs(std::string& log)
	{
		auto flushRate = 1;
		auto max_size = 1048576 / 5;
		auto max_files = 3;
		auto path = std::filesystem::current_path();
		auto clearOldLogs = true;

		//Clean old logs 
		{
			if (clearOldLogs)
			{
				namespace fs = std::filesystem;

				fs::path logDir = "logs";

				if (fs::exists(logDir) && fs::is_directory(logDir)) {
					for (const auto& entry : fs::directory_iterator(logDir))
					{
						if (fs::is_regular_file(entry.status()))
						{
							if (entry.path().filename() == log)
							{
								fs::remove(entry);
							}
							else if (entry.path().filename() == "EngineLogs" + log)
							{
								fs::remove(entry);
							}
						}
					}
				}
			}
		}

		static std::once_flag flag;

		std::call_once(flag, [&] {

			auto logger = spdlog::rotating_logger_mt("EngineLog", "logs/EngineLogsDatabaseExecutiveTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_on(spdlog::level::level_enum::err);
			spdlog::flush_every(std::chrono::seconds(flushRate));
			spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
			});

		//Initialize Logger
		{
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/DatabaseExecutiveTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_every(std::chrono::seconds(flushRate));

			logger->info("Engine runtime directory at {}", path.string());
			logger->info("  Max File Size: " + std::to_string(max_size));
			logger->info("  Max Files: " + std::to_string(max_files));
		}

	}

	void LogTestStartInEngineLogs()
	{
		auto logger = spdlog::get("EngineLog");
		logger->info(std::format("{} Test Start", m_strTestName));
		logger->info("--------------------------");
		logger->flush();
	}

	void LogTestEndInEngineLogs()
	{
		auto logger = spdlog::get("EngineLog");
		logger->info("--------------------------");
		logger->info(std::format("{} Test End", m_strTestName));
		logger->flush();
	}

	std::mutex m_mtxShutdownLock;
	std::condition_variable m_cvShutdownReady;
	std::atomic<bool> m_bShutdownTriggered{ false };

	void ShutdownCallback(std::string reason)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->info(std::format("Shutdown callback triggered: {}", reason));
		SUCCEED();
		m_bShutdownTriggered.store(true);
		m_cvShutdownReady.notify_all();
	}

	void DatabaseExecutiveTests_SimpleHelper_SpineTable(uint32_t msgs, uint32_t txns, uint32_t msgQWait, uint32_t txnQWait, uint32_t addShutdownDelay = 0);
	void DatabaseExecutiveTests_MixedHelper_SpineResultsTable(uint32_t msgs, uint32_t txns, uint32_t msgQWait, uint32_t txnQWait, uint32_t addedShutdownDelay = 0);
	void DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(uint32_t msgs, uint32_t txns, uint32_t msgQWait, uint32_t txnQWait, uint32_t addedShutdownDelay = 0, uint32_t dataRepeats = 5);
	void DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(uint32_t msgs, uint32_t txns, uint32_t msgQWait, uint32_t txnQWait, uint32_t addedShutdownDelay = 0, uint32_t dataRepeats = 5);
	void DatabaseExecutiveTests_MixedHelper_RegSnapShotDataValidation(uint32_t msgs, uint32_t txns, uint32_t msgQWait, uint32_t txnQWait, uint32_t addedShutdownDelay = 0, uint32_t dataRepeats = 5);
private:

};

TEST_F(DatabaseExecutiveTests, CreationTest)
{
	LogTestStartInEngineLogs();

	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	auto createdTime = upDatabaseExecutive->GetCreatedTime();
	EXPECT_NE("", createdTime);

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 1);
	}

	upDatabaseExecutive.reset();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
	}

	LogTestEndInEngineLogs();
}

//TEST_F(DatabaseExecutiveTests, HelloworldTest)
//{
//	//Log Start
//	LogTestStartInEngineLogs();
//
//	DatabaseConfigData cfg;
//	cfg.m_strDatabasePath = "DatabaseExecutiveTests.HelloworldTest.db";
//	cfg.m_bDropOnRestart = true;
//	cfg.m_u32RunId = 1234;
//	cfg.m_u32MaxTxns = 2;
//
//	ConfigRegistry::RegisterSystemDatabaseSettings(cfg);
//
//	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
//	upDatabaseExecutive->Start();
//
//	{
//		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
//		EXPECT_TRUE(createdList.has_value());
//		EXPECT_EQ(createdList.value().size(), 1);
//		auto runningList = OperationsRegistry::ExecsRunning.GetValue(1);
//		EXPECT_TRUE(runningList.has_value());
//		EXPECT_EQ(runningList.value().size(), 1);
//	}
//
//
//	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
//	EXPECT_NE(std::nullopt, queue);
//
//
//	//TEST
//	{
//		std::future<void> msg1;
//		std::future<void> msg2;
//
//		if (auto locked = queue.value().lock())
//		{
//			std::unique_ptr<Job> job = std::make_unique<Job>();
//			SchemaSpineData data;
//			data.m_u32RunId = 1234;
//			data.m_strRunName = "AmIHere1";
//			data.m_strRunType = "AmIHere2";
//			job->schema = std::move(data);
//			msg1 = job->done.get_future();
//			locked->Push(std::move(job));
//		}
//
//		if (auto locked = queue.value().lock())
//		{
//			std::unique_ptr<Job> job = std::make_unique<Job>();
//			SchemaResultsData data;
//			data.m_u32RunId = 1234;
//			//data.m_strResultsType = "YesIAm";
//			job->schema = std::move(data);
//			msg2 = job->done.get_future();
//			locked->Push(std::move(job));
//		}
//
//		msg1.get();
//		msg2.get();
//	}
//
//	//if (auto spQueue = queue.value().lock())
//	//{
//	//	std::unique_ptr <MessageData> shutdownMsg = std::make_unique<MessageData>();
//	//	shutdownMsg->m_enumMessageType = MessageData::MESSAGE_TYPE::ERR;
//	//	shutdownMsg->m_enumMessageTypeErr = MessageData::MESSAGE_TYPE_ERR::CRITICAL;
//	//	shutdownMsg->m_strOptionalMessage = "ErrorExecutiveTests->ShutdownTest";
//	//	spQueue->Push(std::move(shutdownMsg));
//	//}
//
//	std::unique_lock lock(m_mtxShutdownLock);
//	bool ok = m_cvShutdownReady.wait_for(lock,std::chrono::seconds(1), [this] { return m_bShutdownTriggered.load(); });
//	//m_cvShutdownReady.wait(lock, [this] { return m_bShutdownTriggered.load(); });
//
//	//EXPECT_TRUE(m_bShutdownTriggered.load());
//	//EXPECT_TRUE(ok);
//
//
//	{
//		SqliteOrm orm;
//		orm.OpenConnection(2, cfg.m_strDatabasePath, SQLITE_OPEN_READONLY);
//		auto values1 = orm.ReadAllData<SchemaSpineData>(2);
//		EXPECT_EQ(1, values1.size());
//		auto values2 = orm.ReadAllData<SchemaResultsData>(2);
//		EXPECT_EQ(1, values2.size());
//
//	}
//
//	upDatabaseExecutive.reset();
//
//	{
//		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
//		EXPECT_TRUE(createdList.has_value());
//		EXPECT_EQ(createdList.value().size(), 0);
//		auto runningList = OperationsRegistry::ExecsRunning.GetValue(1);
//		EXPECT_TRUE(runningList.has_value());
//		EXPECT_EQ(runningList.value().size(), 0);
//	}
//
//	//Log End
//	LogTestEndInEngineLogs();
//}


void DatabaseExecutiveTests::DatabaseExecutiveTests_SimpleHelper_SpineTable(
	uint32_t msgs,
	uint32_t txns,
	uint32_t msgQWait,
	uint32_t txnQWait,
	uint32_t addedShutdownDelay)
{
	uint32_t u32TestId = 2;

	//Log Start
	LogTestStartInEngineLogs();

	DatabaseConfigData cfg;
	cfg.m_strDatabasePath = "DatabaseExecutiveTests.DatabaseExecutiveTests_SimpleHelper_SpineTable.db";
	cfg.m_bDropOnRestart = true;
	cfg.m_u32RunId = 1234;
	cfg.m_u32MaxTxns = txns;
	cfg.m_u32MaxMsgQueueWait = msgQWait;
	cfg.m_u32MaxTxnQueueWait = txnQWait;

	ConfigRegistry::RegisterSystemDatabaseSettings(cfg);

	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDatabaseExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), ConstRootExecId);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), ConstRootExecId);
	}

	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);


	std::vector< std::future<void>> vecFutures;

	for (int i = 0; i < msgs; i++)
	{
		std::future<void> fut;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaSpineData data;
			data.m_u32RunId = 1234 + i;
			data.m_strRunName = "Run" + std::to_string(i);
			data.m_strRunType = "RunType" + std::to_string(i);
			job->schema = std::move(data);
			fut = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut));
	}

	for (auto& fut : vecFutures)
	{
		fut.get();
	}

	std::this_thread::sleep_for(std::chrono::seconds(addedShutdownDelay));

	upDatabaseExecutive.reset();

	{
		SqliteOrm orm;
		orm.OpenConnection(u32TestId, cfg.m_strDatabasePath, SQLITE_OPEN_READONLY);
		auto valuesCount = orm.GetCount<SchemaSpineData>(u32TestId);
		EXPECT_EQ(msgs, valuesCount);

		orm.CloseConnection(u32TestId);
	}

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 0);

		auto queuePostDelete = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		EXPECT_EQ(std::nullopt, queuePostDelete);

	}

	//Log End
	LogTestEndInEngineLogs();
}

#if 1

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_100_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(99, 100, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_100_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(100, 100, 100, 2000);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_1000_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(999, 1000, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_1000_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(1000, 1000, 100, 2000);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_10000_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(9999, 10000, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_10000_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(10000, 10000, 100, 10000);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_100000_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(99999, 100000, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineTableIngestion_100000_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_SimpleHelper_SpineTable(100000, 100000, 100, 10000);
}
#endif

void DatabaseExecutiveTests::DatabaseExecutiveTests_MixedHelper_SpineResultsTable(uint32_t msgs, uint32_t txns, uint32_t msgQWait, uint32_t txnQWait, uint32_t addedShutdownDelay)
{
	uint32_t u32TestId = 2;

	//Log Start
	LogTestStartInEngineLogs();

	DatabaseConfigData cfg;
	cfg.m_strDatabasePath = "DatabaseExecutiveTests.DatabaseExecutiveTests_MixedHelper_SpineResultsTable.db";
	cfg.m_bDropOnRestart = true;
	cfg.m_u32RunId = 1234;
	cfg.m_u32MaxTxns = txns;
	cfg.m_u32MaxMsgQueueWait = msgQWait;
	cfg.m_u32MaxTxnQueueWait = txnQWait;

	ConfigRegistry::RegisterSystemDatabaseSettings(cfg);

	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDatabaseExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), ConstRootExecId);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), ConstRootExecId);
	}

	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);


	std::vector< std::future<void>> vecFutures;

	for (int i = 0; i < msgs; i++)
	{
		std::future<void> fut1;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaSpineData data;
			data.m_u32RunId = 1234 + i;
			data.m_strRunName = "Run" + std::to_string(i);
			data.m_strRunType = "RunType" + std::to_string(i);
			job->schema = std::move(data);
			fut1 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut1));

		std::future<void> fut2;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaResultsData data;
			data.m_u32RunId = 1234;
			data.m_u32ResultsId = 5678 + i;
			data.m_u32ExecutiveId = 1234 + i;
			data.m_strExecutable = "Some Executable";
			data.m_strExecutableArgs = "SomeExecutable Args";
			data.m_strExecutiveType = "ThreadMapper";
			job->schema = std::move(data);
			fut2 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut2));

	}

	for (auto& fut : vecFutures)
	{
		fut.get();
	}

	std::this_thread::sleep_for(std::chrono::seconds(addedShutdownDelay));

	upDatabaseExecutive.reset();

	{
		SqliteOrm orm;
		orm.OpenConnection(u32TestId, cfg.m_strDatabasePath, SQLITE_OPEN_READONLY);
		auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
		EXPECT_EQ(msgs, valuesCountSpine);
		auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
		EXPECT_EQ(msgs, valuesCountResults);
		orm.CloseConnection(u32TestId);
	}

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 0);

		auto queuePostDelete = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		EXPECT_EQ(std::nullopt, queuePostDelete);

	}

	//Log End
	LogTestEndInEngineLogs();
}

#if 1

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_100_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(99, 100, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_100_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(100, 100, 100, 2000);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_1000_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(999, 100, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_1000_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(1000, 100, 100, 2000);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_10000_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(9999, 100, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_10000_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(10000, 100, 100, 2000);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_100000_Writes_FlushOnTimeout)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(99999, 100, 100, 2000, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsTableMixedIngestion_100000_Writes_FlushOnDataMax)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsTable(100000, 100, 100, 10000);
}
#endif

void DatabaseExecutiveTests::DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(
	uint32_t msgs,
	uint32_t txns,
	uint32_t msgQWait,
	uint32_t txnQWait,
	uint32_t addedShutdownDelay,
	uint32_t dataRepeats)
{
	uint32_t u32TestId = 2;

	//Log Start
	LogTestStartInEngineLogs();

	DatabaseConfigData cfg;
	cfg.m_strDatabasePath = "DatabaseExecutiveTests.DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable.db";
	cfg.m_bDropOnRestart = true;
	cfg.m_u32RunId = 1234;
	cfg.m_u32MaxTxns = txns;
	cfg.m_u32MaxMsgQueueWait = msgQWait;
	cfg.m_u32MaxTxnQueueWait = txnQWait;

	ConfigRegistry::RegisterSystemDatabaseSettings(cfg);

	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDatabaseExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), ConstRootExecId);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), ConstRootExecId);
	}

	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);


	std::vector< std::future<void>> vecFutures;

	//Create a Run entry
	{
		std::future<void> fut1;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaSpineData data;
			data.m_u32RunId = 1234;
			data.m_strRunName = "Run" + std::to_string(0);
			data.m_strRunType = "RunType" + std::to_string(0);
			data.m_bFlushTxn = false;
			job->schema = std::move(data);
			fut1 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut1));
	}


	//Create a Results entry
	{
		std::future<void> fut2;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaResultsData data;
			data.m_u32RunId = 1234;
			data.m_u32ResultsId = 5678;
			data.m_u32ExecutiveId = 1234;
			data.m_strExecutable = "Some Executable";
			data.m_strExecutableArgs = "SomeExecutable Args";
			data.m_strExecutiveType = "ThreadMapper";
			data.m_bFlushTxn = false;
			job->schema = std::move(data);
			fut2 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut2));
	}

	//Create Binaries
	{
		for (int i = 0; i < msgs / 10; i++)
		{
			std::future<void> fut3;

			if (auto locked = queue.value().lock())
			{
				std::unique_ptr<Job> job = std::make_unique<Job>();
				SchemaBinariesData data;
				data.m_u32BinaryId = 1111 + i;
				data.m_u32ResultsId = 5678;
				data.m_strBinaryPath = "Some Executable Path";
				data.m_u32BinarySize = 1234;
				data.m_u64BinaryBase = 0x7ffff1234 + i;
				data.m_u64BinaryEntryPoint = 0x7ffff5678 + i;
				data.m_bFlushTxn = false;
				job->schema = std::move(data);
				fut3 = job->done.get_future();
				locked->Push(std::move(job));
			}

			vecFutures.push_back(std::move(fut3));
		}
	}

	//Create MapThreads
	{
		for (int j = 0; j < dataRepeats; j++)
		{
			for (int i = 0; i < msgs; i++)
			{
				std::future<void> fut4;

				if (auto locked = queue.value().lock())
				{
					std::unique_ptr<Job> job = std::make_unique<Job>();
					SchemaMapThreadsData data;
					data.m_u32BinaryId = 1111 + (i % 10);
					data.m_u32ResultsId = 5678;

					data.m_u32ThreadId = 666 + (i % 10);
					data.m_u32ThreadNum = 1 + (i % 10);
					data.m_u64ThreadTraps = i + 1 + (msgs * j);

					data.m_u64RipHitOrder = i + 1;
					data.m_u64RipOffset = 0x7ffff0000 + i;

					data.m_strMnemonic = "mnemonic" + std::to_string(i);
					data.m_strOpcode = "opcode" + std::to_string(i);

					data.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();
					data.m_strUpdatedTimestamp = TimeHelper::GetCurrentTimestamp();

					data.m_bFlushTxn = false;
					job->schema = std::move(data);
					fut4 = job->done.get_future();
					locked->Push(std::move(job));
				}

				vecFutures.push_back(std::move(fut4));
			}
		}

	}

	for (auto& fut : vecFutures)
	{
		fut.get();
	}

	std::this_thread::sleep_for(std::chrono::seconds(addedShutdownDelay));

	upDatabaseExecutive.reset();

	{
		SqliteOrm orm;
		orm.OpenConnection(u32TestId, cfg.m_strDatabasePath, SQLITE_OPEN_READONLY);
		auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
		EXPECT_EQ(1, valuesCountSpine);
		auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
		EXPECT_EQ(1, valuesCountResults);
		auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
		EXPECT_EQ(msgs / 10, valuesCountBinaries);
		auto valuesCountMappedThreadData = orm.GetCount<SchemaMapThreadsData>(u32TestId);
		EXPECT_EQ(msgs, valuesCountMappedThreadData);
		orm.CloseConnection(u32TestId);
	}

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 0);

		auto queuePostDelete = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		EXPECT_EQ(std::nullopt, queuePostDelete);

	}

	//Log End
	LogTestEndInEngineLogs();
}

#if 1

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesMapThreadsTableMixedIngestion_100_Writes)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(100, 100, 100, 2000, 0, 1);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesMapThreadsTableMixedIngestion_100_Writes_5_Repeats)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(100, 100, 100, 2000, 0, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesMapThreadsTableMixedIngestion_1000_Writes)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(1000, 100, 100, 2000, 0, 1);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesMapThreadsTableMixedIngestion_1000_Writes_5_Repeats)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(1000, 100, 100, 2000, 0, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesMapThreadsTableMixedIngestion_10000_Writes)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(10000, 100, 100, 2000, 0, 1);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesMapThreadsTableMixedIngestion_10000_Writes_5_Repeats)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesMapThreadsTable(10000, 100, 100, 2000, 0, 5);
}

#endif

void DatabaseExecutiveTests::DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(
	uint32_t msgs,
	uint32_t txns,
	uint32_t msgQWait,
	uint32_t txnQWait,
	uint32_t addedShutdownDelay,
	uint32_t dataRepeats)
{
	uint32_t u32TestId = 2;

	//Log Start
	LogTestStartInEngineLogs();

	DatabaseConfigData cfg;
	cfg.m_strDatabasePath = "DatabaseExecutiveTests.DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable.db";
	cfg.m_bDropOnRestart = true;
	cfg.m_u32RunId = 1234;
	cfg.m_u32MaxTxns = txns;
	cfg.m_u32MaxMsgQueueWait = msgQWait;
	cfg.m_u32MaxTxnQueueWait = txnQWait;

	ConfigRegistry::RegisterSystemDatabaseSettings(cfg);

	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDatabaseExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), ConstRootExecId);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), ConstRootExecId);
	}

	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);


	std::vector< std::future<void>> vecFutures;

	//Create a Run entry
	{
		std::future<void> fut1;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaSpineData data;
			data.m_u32RunId = 1234;
			data.m_strRunName = "Run" + std::to_string(0);
			data.m_strRunType = "RunType" + std::to_string(0);
			data.m_bFlushTxn = false;
			job->schema = std::move(data);
			fut1 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut1));
	}


	//Create a Results entry
	{
		std::future<void> fut2;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaResultsData data;
			data.m_u32RunId = 1234;
			data.m_u32ResultsId = 5678;
			data.m_u32ExecutiveId = 1234;
			data.m_strExecutable = "Some Executable";
			data.m_strExecutableArgs = "SomeExecutable Args";
			data.m_strExecutiveType = "ThreadMapper";
			data.m_bFlushTxn = false;
			job->schema = std::move(data);
			fut2 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut2));
	}

	//Create Binaries
	{
		for (int i = 0; i < msgs / 10; i++)
		{
			std::future<void> fut3;

			if (auto locked = queue.value().lock())
			{
				std::unique_ptr<Job> job = std::make_unique<Job>();
				SchemaBinariesData data;
				data.m_u32BinaryId = 1111 + i;
				data.m_u32ResultsId = 5678;
				data.m_strBinaryPath = "Some Executable Path";
				data.m_u32BinarySize = 1234;
				data.m_u64BinaryBase = 0x7ffff1234 + i;
				data.m_u64BinaryEntryPoint = 0x7ffff5678 + i;
				data.m_bFlushTxn = false;
				job->schema = std::move(data);
				fut3 = job->done.get_future();
				locked->Push(std::move(job));
			}

			vecFutures.push_back(std::move(fut3));
		}
	}

	//Create MapThreads
	{
		for (int j = 0; j < dataRepeats; j++)
		{
			for (int i = 0; i < msgs; i++)
			{
				std::future<void> fut4;

				if (auto locked = queue.value().lock())
				{
					std::vector<uint8_t> regModels;
					regModels.push_back(1);
					regModels.push_back(2);
					regModels.push_back(3);
					regModels.push_back(4);
					regModels.push_back(5);

					std::unique_ptr<Job> job = std::make_unique<Job>();
					SchemaRegSnapshotData data;
					data.m_u32BinaryId = 1111 + (i % 10);
					data.m_u32ResultsId = 5678;

					data.m_u32ThreadNum = 1 + (i % 10);

					data.m_u64RipOffset = 0x7ffff0000 + i;
					data.m_vecRegisters = regModels;
					data.m_strMnemonic = "mnemonic" + std::to_string(i);
					data.m_strOpcode = "opcode" + std::to_string(i);

					data.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();

					data.m_bFlushTxn = false;
					job->schema = std::move(data);
					fut4 = job->done.get_future();
					locked->Push(std::move(job));
				}

				vecFutures.push_back(std::move(fut4));
			}
		}

	}

	for (auto& fut : vecFutures)
	{
		fut.get();
	}

	std::this_thread::sleep_for(std::chrono::seconds(addedShutdownDelay));

	upDatabaseExecutive.reset();

	{
		SqliteOrm orm;
		orm.OpenConnection(u32TestId, cfg.m_strDatabasePath, SQLITE_OPEN_READONLY);
		auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
		EXPECT_EQ(1, valuesCountSpine);
		auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
		EXPECT_EQ(1, valuesCountResults);
		auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
		EXPECT_EQ(msgs / 10, valuesCountBinaries);
		auto valuesCountRegSnapData = orm.GetCount<SchemaRegSnapshotData>(u32TestId);
		EXPECT_EQ(msgs * dataRepeats, valuesCountRegSnapData);
		orm.CloseConnection(u32TestId);
	}

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 0);

		auto queuePostDelete = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		EXPECT_EQ(std::nullopt, queuePostDelete);

	}

	//Log End
	LogTestEndInEngineLogs();
}

#if 1
TEST_F(DatabaseExecutiveTests, SpineResultsBinariesRegSnapTableMixedIngestion_100_Writes)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(100, 100, 100, 2000, 0, 1);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesRegSnapTableMixedIngestion_100_Writes_5_Repeats)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(100, 100, 100, 2000, 0, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesRegSnapTableMixedIngestion_1000_Writes)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(1000, 100, 100, 2000, 0, 1);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesRegSnapTableMixedIngestion_1000_Writes_5_Repeats)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(1000, 100, 100, 2000, 0, 5);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesRegSnapTableMixedIngestion_10000_Writes)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(10000, 100, 100, 2000, 0, 1);
}

TEST_F(DatabaseExecutiveTests, SpineResultsBinariesRegSnapTableMixedIngestion_10000_Writes_5_Repeats)
{
	DatabaseExecutiveTests_MixedHelper_SpineResultsBinariesRegistersTable(10000, 100, 100, 2000, 0, 5);
}
#endif

void DatabaseExecutiveTests::DatabaseExecutiveTests_MixedHelper_RegSnapShotDataValidation(
	uint32_t msgs,
	uint32_t txns,
	uint32_t msgQWait,
	uint32_t txnQWait,
	uint32_t addedShutdownDelay,
	uint32_t dataRepeats)
{
	uint32_t u32TestId = 2;

	//Log Start
	LogTestStartInEngineLogs();

	DatabaseConfigData cfg;
	cfg.m_strDatabasePath = "DatabaseExecutiveTests.DatabaseExecutiveTests_MixedHelper_RegSnapShotDataValidation.db";
	cfg.m_bDropOnRestart = true;
	cfg.m_u32RunId = 1234;
	cfg.m_u32MaxTxns = txns;
	cfg.m_u32MaxMsgQueueWait = msgQWait;
	cfg.m_u32MaxTxnQueueWait = txnQWait;

	ConfigRegistry::RegisterSystemDatabaseSettings(cfg);

	std::unique_ptr< DatabaseExecutive> upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDatabaseExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), ConstRootExecId);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), ConstRootExecId);
	}

	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);


	std::vector< std::future<void>> vecFutures;

	//Create a Run entry
	{
		std::future<void> fut1;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaSpineData data;
			data.m_u32RunId = 1234;
			data.m_strRunName = "Run" + std::to_string(0);
			data.m_strRunType = "RunType" + std::to_string(0);
			data.m_bFlushTxn = false;
			job->schema = std::move(data);
			fut1 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut1));
	}


	//Create a Results entry
	{
		std::future<void> fut2;

		if (auto locked = queue.value().lock())
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			SchemaResultsData data;
			data.m_u32RunId = 1234;
			data.m_u32ResultsId = 5678;
			data.m_u32ExecutiveId = 1234;
			data.m_strExecutable = "Some Executable";
			data.m_strExecutableArgs = "SomeExecutable Args";
			data.m_strExecutiveType = "ThreadMapper";
			data.m_bFlushTxn = false;
			job->schema = std::move(data);
			fut2 = job->done.get_future();
			locked->Push(std::move(job));
		}

		vecFutures.push_back(std::move(fut2));
	}

	//Create Binaries
	{
		for (int i = 0; i < msgs / 10; i++)
		{
			std::future<void> fut3;

			if (auto locked = queue.value().lock())
			{
				std::unique_ptr<Job> job = std::make_unique<Job>();
				SchemaBinariesData data;
				data.m_u32BinaryId = 1111 + i;
				data.m_u32ResultsId = 5678;
				data.m_strBinaryPath = "Some Executable Path";
				data.m_u32BinarySize = 1234;
				data.m_u64BinaryBase = 0x7ffff1234 + i;
				data.m_u64BinaryEntryPoint = 0x7ffff5678 + i;
				data.m_bFlushTxn = false;
				job->schema = std::move(data);
				fut3 = job->done.get_future();
				locked->Push(std::move(job));
			}

			vecFutures.push_back(std::move(fut3));
		}
	}

	//Create MapThreads
	{
		for (int j = 0; j < dataRepeats; j++)
		{
			for (int i = 0; i < msgs; i++)
			{
				std::future<void> fut4;

				if (auto locked = queue.value().lock())
				{
					std::vector<uint8_t> regModels;
					regModels.push_back(1);
					regModels.push_back(2);
					regModels.push_back(3);
					regModels.push_back(4);
					regModels.push_back(5);

					std::unique_ptr<Job> job = std::make_unique<Job>();
					SchemaRegSnapshotData data;
					data.m_u32BinaryId = 1111 + (i % 10);
					data.m_u32ResultsId = 5678;

					data.m_u32ThreadNum = 1 + (i % 10);

					data.m_u64RipOffset = 0x7ffff0000 + i;
					data.m_vecRegisters = regModels;
					data.m_strMnemonic = "mnemonic" + std::to_string(i);
					data.m_strOpcode = "opcode" + std::to_string(i);

					data.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();

					data.m_bFlushTxn = false;
					job->schema = std::move(data);
					fut4 = job->done.get_future();
					locked->Push(std::move(job));
				}

				vecFutures.push_back(std::move(fut4));
			}
		}

	}

	for (auto& fut : vecFutures)
	{
		fut.get();
	}

	std::this_thread::sleep_for(std::chrono::seconds(addedShutdownDelay));

	upDatabaseExecutive.reset();

	{
		SqliteOrm orm;
		orm.OpenConnection(u32TestId, cfg.m_strDatabasePath, SQLITE_OPEN_READONLY);
		auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
		EXPECT_EQ(1, valuesCountSpine);
		auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
		EXPECT_EQ(1, valuesCountResults);
		auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
		EXPECT_EQ(msgs / 10, valuesCountBinaries);

		auto valuesCountRegSnapData = orm.ReadAllData<SchemaRegSnapshotData>(u32TestId);
		EXPECT_EQ(msgs * dataRepeats, valuesCountRegSnapData.size());

		for (const auto& regVal : valuesCountRegSnapData)
		{
			EXPECT_EQ(5, regVal.m_vecRegisters.size());
			EXPECT_EQ(1, regVal.m_vecRegisters[0]);
			EXPECT_EQ(2, regVal.m_vecRegisters[1]);
			EXPECT_EQ(3, regVal.m_vecRegisters[2]);
			EXPECT_EQ(4, regVal.m_vecRegisters[3]);
			EXPECT_EQ(5, regVal.m_vecRegisters[4]);
		}

		orm.CloseConnection(u32TestId);
	}

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(ConstRootExecId);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(ConstRootExecId);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 0);

		auto queuePostDelete = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		EXPECT_EQ(std::nullopt, queuePostDelete);

	}

	//Log End
	LogTestEndInEngineLogs();
}

#if 1
TEST_F(DatabaseExecutiveTests, SRegSnapShotDataValidation_100_Writes)
{
	DatabaseExecutiveTests_MixedHelper_RegSnapShotDataValidation(100, 100, 100, 2000, 0, 1);
}
#endif