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
#include "../../../Headers/Executives/ConfigExecutive.h"
#include "../../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../../Headers/DataStore/ConfigRegistry.h"
#include "../../../Headers/DataStore/MetricsRegistry.h"
#include "../../../Headers/EntryPoint.h"

#define TEST_1
#define TEST_2
#define TEST_3
#define TEST_4
#define TEST_5
#define TEST_6

class WindowsMiscTests : public ::testing::Test
{
public:
	static inline std::string logName = "WindowsMiscTests.log";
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
		if (logger.get() == nullptr)
		{
			InitializeTestLogger();
			logger = spdlog::get("MainTestLog");
		}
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
		if (logger.get() == nullptr)
		{
			InitializeTestLogger();
			logger = spdlog::get("MainTestLog");
		}

		logger->info("--------------------------");
		logger->info("Ending Test: {}.{}", testInfo->test_suite_name(), testInfo->name());
		logger->flush();
	}

	static void InitializeTestLogger()
	{
		auto flushRate = 1;
		auto max_size = 1048576 / 5;
		auto max_files = 3;
		auto path = std::filesystem::current_path();

		auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/WindowsMiscTests.log", max_size, max_files);
		logger->set_level(spdlog::level::level_enum::debug);
		spdlog::set_default_logger(logger);
		spdlog::flush_every(std::chrono::seconds(flushRate));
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

				{
					fs::path logDir = "logs";

					if (fs::exists(logDir) && fs::is_directory(logDir))
					{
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

				{
					fs::path logDir = "logs/WindowsMiscTests";

					if (fs::exists(logDir) && fs::is_directory(logDir))
					{
						for (const auto& entry : fs::directory_iterator(logDir))
						{
							if (fs::is_regular_file(entry.status()))
							{
								if (entry.path().filename() == log)
								{
									fs::remove(entry);
								}
								else if (entry.path().filename() == "EngineLogs.log")
								{
									fs::remove(entry);
								}
							}
						}
					}
				}

			}
		}

		//Initialize Logger
		InitializeTestLogger();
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
private:

};


#if defined (_WIN32) || defined(_WIN64)
//-------------------------------------------
//-------------------------------------------
#ifdef TEST_1
TEST_F(WindowsMiscTests, MultipleProfiles_Dbg)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test1.miscWindows.MultipleProfiles.Debug.json";
			std::string cfgSystemPath = "./miscWindows.Recon.FlushDbs.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//2 procs crated
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(2, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}

		{
			auto logger = spdlog::get("MainTestLog");
			if (logger.get() == nullptr)
			{
				InitializeTestLogger();
				logger = spdlog::get("MainTestLog");
			}

			auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
			uint32_t u32TestId = 1234;

			SqliteOrm orm;
			orm.OpenConnection(u32TestId, dbSettings.m_strDatabasePath, SQLITE_OPEN_READONLY);
			auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
			EXPECT_EQ(1, valuesCountSpine);
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(2, valuesCountResults);

			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 32);

			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Results (Profiles): {}", valuesCountResults));
			logger->info(std::format("   ProcsCreated: {}", MetricsRegistry::ProcessesCreated.load()));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(32, regHitCount[0]);

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_2
TEST_F(WindowsMiscTests, MultipleProfiles_Rel)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test2.miscWindows.MultipleProfiles.Release.json";
			std::string cfgSystemPath = "./miscWindows.Recon.FlushDbs.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//2 procs crated
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(2, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}

		{
			auto logger = spdlog::get("MainTestLog");
			if (logger.get() == nullptr)
			{
				InitializeTestLogger();
				logger = spdlog::get("MainTestLog");
			}

			auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
			uint32_t u32TestId = 1234;

			SqliteOrm orm;
			orm.OpenConnection(u32TestId, dbSettings.m_strDatabasePath, SQLITE_OPEN_READONLY);
			auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
			EXPECT_EQ(1, valuesCountSpine);
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(2, valuesCountResults);

			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 32);

			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Results (Profiles): {}", valuesCountResults));
			logger->info(std::format("   ProcsCreated: {}", MetricsRegistry::ProcessesCreated.load()));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(32, regHitCount[0]);

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_3
TEST_F(WindowsMiscTests, NoDbDrop_Dbg)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Clear tables before test. Goal is to run back to back 
		{
			//Impersonate Exec-1
			SqliteOrm orm;
			orm.OpenConnection(1, "EngineDatabase.db", SQLITE_OPEN_READWRITE);
			orm.DropTable<SchemaThreadMetadataData>(1);
			orm.DropTable<SchemaRegSnapshotData>(1);
			orm.DropTable<SchemaMapThreadsData>(1);
			orm.DropTable<SchemaBinariesData>(1);
			orm.DropTable<SchemaResultsData>(1);
			orm.DropTable<SchemaSpineData>(1);
			orm.CloseConnection(1);
		}

		//Run app
		{
			std::string cfgPath = "./test3.miscWindows.Debug.json";
			std::string cfgSystemPath = "./miscWindows.Recon.NoFlushDbs1.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//1 procs crated
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}

		{
			std::string cfgPath = "./test3.miscWindows.Debug.json";
			std::string cfgSystemPath = "./miscWindows.Recon.NoFlushDbs2.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//1 procs created
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}


		{
			auto logger = spdlog::get("MainTestLog");
			if (logger.get() == nullptr)
			{
				InitializeTestLogger();
				logger = spdlog::get("MainTestLog");
			}

			auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
			uint32_t u32TestId = 1234;

			SqliteOrm orm;
			orm.OpenConnection(u32TestId, dbSettings.m_strDatabasePath, SQLITE_OPEN_READONLY);
			auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
			EXPECT_EQ(2, valuesCountSpine);
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(2, valuesCountResults);

			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 24);

			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Results (Profiles): {}", valuesCountResults));
			logger->info(std::format("   ProcsCreated: {}", MetricsRegistry::ProcessesCreated.load()));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(24, regHitCount[0]);

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif //Test3

#ifdef TEST_4
TEST_F(WindowsMiscTests, NoDbDrop_Rel)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Clear tables before test. Goal is to run back to back 
		{
			//Impersonate Exec-1
			SqliteOrm orm;
			orm.OpenConnection(1, "EngineDatabase.db", SQLITE_OPEN_READWRITE);
			orm.DropTable<SchemaThreadMetadataData>(1);
			orm.DropTable<SchemaRegSnapshotData>(1);
			orm.DropTable<SchemaMapThreadsData>(1);
			orm.DropTable<SchemaBinariesData>(1);
			orm.DropTable<SchemaResultsData>(1);
			orm.DropTable<SchemaSpineData>(1);
			orm.CloseConnection(1);
		}

		//Run app
		{
			std::string cfgPath = "./test4.miscWindows.Release.json";
			std::string cfgSystemPath = "./miscWindows.Recon.NoFlushDbs1.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//1 procs crated
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}

		{
			std::string cfgPath = "./test3.miscWindows.Debug.json";
			std::string cfgSystemPath = "./miscWindows.Recon.NoFlushDbs2.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//1 procs created
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}


		{
			auto logger = spdlog::get("MainTestLog");
			if (logger.get() == nullptr)
			{
				InitializeTestLogger();
				logger = spdlog::get("MainTestLog");
			}

			auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
			uint32_t u32TestId = 1234;

			SqliteOrm orm;
			orm.OpenConnection(u32TestId, dbSettings.m_strDatabasePath, SQLITE_OPEN_READONLY);
			auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
			EXPECT_EQ(2, valuesCountSpine);
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(2, valuesCountResults);

			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 24);

			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Results (Profiles): {}", valuesCountResults));
			logger->info(std::format("   ProcsCreated: {}", MetricsRegistry::ProcessesCreated.load()));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(24, regHitCount[0]);

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif //Test4

#ifdef TEST_5
TEST_F(WindowsMiscTests, PebCheck_Dbg)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test5.miscWindowsPebCheck.Debug.json";
			std::string cfgSystemPath = "./miscWindows.Recon.FlushDbs.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//1 procs crated
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}

		{
			auto logger = spdlog::get("MainTestLog");
			if (logger.get() == nullptr)
			{
				InitializeTestLogger();
				logger = spdlog::get("MainTestLog");
			}

			auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
			uint32_t u32TestId = 1234;

			SqliteOrm orm;
			orm.OpenConnection(u32TestId, dbSettings.m_strDatabasePath, SQLITE_OPEN_READONLY);
			auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
			EXPECT_EQ(1, valuesCountSpine);

			auto winDataCount = orm.GetCount<SchemaWindowsData>(u32TestId);
			EXPECT_EQ(1, winDataCount);

			auto winData = orm.ReadAllData<SchemaWindowsData>(u32TestId);
			EXPECT_EQ(1, winData.size());
			EXPECT_NE(0, winData[0].m_vecData.size());
			EXPECT_EQ(std::string("PEB"), winData[0].m_strDataStructName);

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif //Test5

#ifdef TEST_6
TEST_F(WindowsMiscTests, PebCheck_Rel)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test6.miscWindowsPebCheck.Release.json";
			std::string cfgSystemPath = "./miscWindows.Recon.FlushDbs.json";
			std::string type = "TEST";
			std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, cfgPath, cfgSystemPath);

			auto AsyncThread = [&]()
				{
					auto logger = spdlog::get("MainTestLog");
					if (logger.get() == nullptr)
					{
						InitializeTestLogger();
						logger = spdlog::get("MainTestLog");
					}
					logger->info("Started 'watcher' thread");
					std::this_thread::sleep_for(std::chrono::seconds(20));
					std::string msg = "Test Over";

					//1 procs crated
					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(0, procsExited);

					upEntryPoint->StopApp(msg);
				};

			auto futureThread = std::async(std::launch::async, AsyncThread);
			upEntryPoint->RunApp();

			futureThread.wait();
			upEntryPoint.reset();
		}

		{
			auto logger = spdlog::get("MainTestLog");
			if (logger.get() == nullptr)
			{
				InitializeTestLogger();
				logger = spdlog::get("MainTestLog");
			}

			auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
			uint32_t u32TestId = 1234;

			SqliteOrm orm;
			orm.OpenConnection(u32TestId, dbSettings.m_strDatabasePath, SQLITE_OPEN_READONLY);
			auto valuesCountSpine = orm.GetCount<SchemaSpineData>(u32TestId);
			EXPECT_EQ(1, valuesCountSpine);

			auto winDataCount = orm.GetCount<SchemaWindowsData>(u32TestId);
			EXPECT_EQ(1, winDataCount);

			auto winData = orm.ReadAllData<SchemaWindowsData>(u32TestId);
			EXPECT_EQ(1, winData.size());
			EXPECT_NE(0, winData[0].m_vecData.size());
			EXPECT_EQ(std::string("PEB"), winData[0].m_strDataStructName);

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif //Test6

#endif //EOF
