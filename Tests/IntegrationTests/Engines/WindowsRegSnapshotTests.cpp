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
//#define TEST_3
//#define TEST_4

class WindowsRegSnapshotTests : public ::testing::Test
{
public:
	static inline std::string logName = "WindowsRegSnapshotTests.log";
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

		auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/WindowsRegSnapshotTests.log", max_size, max_files);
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
					fs::path logDir = "logs/WindowsRegSnapshotTests";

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
TEST_F(WindowsRegSnapshotTests, RegSnap_AT_ITime_ISteps_Dbg_Test1)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test1.regSnapWindows.Debug.json";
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

			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);

			auto valuesCountRegSnap = orm.GetCount<SchemaRegSnapshotData>(u32TestId);
			EXPECT_GE(valuesCountRegSnap, 1000);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);

			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   ProcsCreated: {}", MetricsRegistry::ProcessesCreated.load()));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(valuesCountRegSnap, regHitCount[0]);

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_2
TEST_F(WindowsRegSnapshotTests, RegSnap_AT_ITime_ISteps_Rel_Test2)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test2.regSnapWindows.Release.json";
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

			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);

			auto valuesCountRegSnap = orm.GetCount<SchemaRegSnapshotData>(u32TestId);
			EXPECT_GE(valuesCountRegSnap, 1000);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);

			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   ProcsCreated: {}", MetricsRegistry::ProcessesCreated.load()));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(valuesCountRegSnap, regHitCount[0]);

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_3

#endif //Test3

#ifdef TEST_4

#endif //Test4

#endif //EOF
