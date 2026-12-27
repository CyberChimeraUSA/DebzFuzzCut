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

//
#define TEST_1
#define TEST_2
#define TEST_3 
#define TEST_4 
#define TEST_5 
#define TEST_6 
#define TEST_7
#define TEST_8
#define TEST_9
#define TEST_10
#define TEST_11
#define TEST_12
#define TEST_13
#define TEST_14
#define TEST_15
#define TEST_16
#define TEST_17
#define TEST_18
#define TEST_19
#define TEST_20
#define TEST_21
#define TEST_22
#define TEST_23
#define TEST_24
#define TEST_25
#define TEST_26
#define TEST_27
#define TEST_28
#define TEST_29
#define TEST_30
#define TEST_31
#define TEST_32
#define TEST_33
#define TEST_34
#define TEST_35
#define TEST_36
#define TEST_37
#define TEST_38

class WindowsReconTests : public ::testing::Test
{
public:
	static inline std::string logName = "WindowsReconTests.log";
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

		auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/WindowsReconTests.log", max_size, max_files);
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
					fs::path logDir = "logs/WindowsRecon";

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
/// <summary>
/// Goal: 
/// - Start engine going through nominal startup (skips enabling the CLI)
/// - Stops the engine going through nominal shutdown
/// - Ensure something is written to database
/// - Do multiple times in a row to ensure static objects revert at shutdown
/// </summary>
/// <param name=""></param>
/// <param name=""></param>
//-------------------------------------------
#ifdef TEST_1
TEST_F(WindowsReconTests, SE_MT_T1_ITime_ISteps_Dbg_Test1)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 2 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test1.configWindows.Recon.Thread1.InfiniteSteps.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindows.Recon.Thread1.InfiniteSteps.InfiniteTimeSystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_2
TEST_F(WindowsReconTests, SE_MT_T1_ITime_ISteps_Rel_Test2)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test2.configWindows.Recon.Thread1.InfiniteSteps.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindows.Recon.Thread1.InfiniteSteps.InfiniteTimeSystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_3
TEST_F(WindowsReconTests, SE_MT_AT_ITime_ISteps_Dbg_Test3)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test3.configWindows.Recon.AllThreads.InfiniteSteps.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindows.Recon.AllThreads.InfiniteSteps.InfiniteTimeSystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GT(uniqueThreadIds.size(),1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_4
TEST_F(WindowsReconTests, SE_MT_AT_ITime_ISteps_Rel_Test4)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test4.configWindows.Recon.AllThreads.InfiniteSteps.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindows.Recon.AllThreads.InfiniteSteps.InfiniteTimeSystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GT(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_5
//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_BpAtAsmFunction_AT_ITime_FSteps_Dbg_Test5)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test5.configWindows.Recon.BpAtAssemblyFxn.AllThreads.FiniteSteps.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindows.Recon.BpAtAssemblyFxn.AllThreads.FiniteSteps.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(15));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 16); //16 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 16); //16 disassembled instuctions

			orm.CloseConnection(u32TestId);

			EXPECT_EQ(disasmData[3].m_strMnemonic, "push");
			EXPECT_EQ(disasmData[3].m_strOpcode, "rbx");
			EXPECT_EQ(disasmData[4].m_strMnemonic, "push");
			EXPECT_EQ(disasmData[4].m_strOpcode, "rsi");
			EXPECT_EQ(disasmData[5].m_strMnemonic, "push");
			EXPECT_EQ(disasmData[5].m_strOpcode, "rdi");
			EXPECT_EQ(disasmData[6].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[6].m_strOpcode, "eax, ecx");
			EXPECT_EQ(disasmData[7].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[7].m_strOpcode, "rbx, rdx");
			EXPECT_EQ(disasmData[8].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[8].m_strOpcode, "ecx, r8d");
			EXPECT_EQ(disasmData[9].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[9].m_strOpcode, "rdx, r9");
			EXPECT_EQ(disasmData[10].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[10].m_strOpcode, "esi, dword ptr [rsp + 0x40]");
			EXPECT_EQ(disasmData[11].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[11].m_strOpcode, "rdi, qword ptr [rsp + 0x48]");
			EXPECT_EQ(disasmData[12].m_strMnemonic, "pop");
			EXPECT_EQ(disasmData[12].m_strOpcode, "rdi");
			EXPECT_EQ(disasmData[13].m_strMnemonic, "pop");
			EXPECT_EQ(disasmData[13].m_strOpcode, "rsi");
			EXPECT_EQ(disasmData[14].m_strMnemonic, "pop");
			EXPECT_EQ(disasmData[14].m_strOpcode, "rbx");
			EXPECT_EQ(disasmData[15].m_strMnemonic, "ret");
		}
	}
}

#endif

#ifdef TEST_6

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_BpAtAsmFunction_AT_ITime_FSteps_Rel_Test6)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test6.configWindows.Recon.BpAtAssemblyFxn.AllThreads.FiniteSteps.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindows.Recon.BpAtAssemblyFxn.AllThreads.FiniteSteps.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(15));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 15); //16 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 15); //16 disassembled instuctions

			orm.CloseConnection(u32TestId);

			EXPECT_EQ(disasmData[2].m_strMnemonic, "push");
			EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");
			EXPECT_EQ(disasmData[3].m_strMnemonic, "push");
			EXPECT_EQ(disasmData[3].m_strOpcode, "rsi");
			EXPECT_EQ(disasmData[4].m_strMnemonic, "push");
			EXPECT_EQ(disasmData[4].m_strOpcode, "rdi");
			EXPECT_EQ(disasmData[5].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[5].m_strOpcode, "eax, ecx");
			EXPECT_EQ(disasmData[6].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[6].m_strOpcode, "rbx, rdx");
			EXPECT_EQ(disasmData[7].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[7].m_strOpcode, "ecx, r8d");
			EXPECT_EQ(disasmData[8].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[8].m_strOpcode, "rdx, r9");
			EXPECT_EQ(disasmData[9].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[9].m_strOpcode, "esi, dword ptr [rsp + 0x40]");
			EXPECT_EQ(disasmData[10].m_strMnemonic, "mov");
			EXPECT_EQ(disasmData[10].m_strOpcode, "rdi, qword ptr [rsp + 0x48]");
			EXPECT_EQ(disasmData[11].m_strMnemonic, "pop");
			EXPECT_EQ(disasmData[11].m_strOpcode, "rdi");
			EXPECT_EQ(disasmData[12].m_strMnemonic, "pop");
			EXPECT_EQ(disasmData[12].m_strOpcode, "rsi");
			EXPECT_EQ(disasmData[13].m_strMnemonic, "pop");
			EXPECT_EQ(disasmData[13].m_strOpcode, "rbx");
			EXPECT_EQ(disasmData[14].m_strMnemonic, "ret");
		}
	}
}

#endif

#ifdef TEST_7

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_BpAtAsmFunction_AT_ITime_1Step_Dbg_Test7)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test7.configWindows.Recon.BpAtAssemblyFxn.AllThreads.OneSteps.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindows.Recon.BpAtAssemblyFxn.AllThreads.OneSteps.InfiniteTime.SystemEngineTests.json";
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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 3); //3 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(disasmData[0].m_strMnemonic,"int3"); //initial bp
			EXPECT_EQ(disasmData[1].m_strMnemonic,"int3"); //set bp
			EXPECT_EQ(disasmData[2].m_strMnemonic,"jmp");  //reverted instruction

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 3); //16 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_8

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_BpAtAsmFunction_AT_ITime_1Step_Rel_Test8)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test8.configWindows.Recon.BpAtAssemblyFxn.AllThreads.OneSteps.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindows.Recon.BpAtAssemblyFxn.AllThreads.OneSteps.InfiniteTime.SystemEngineTests.json";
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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 3); //3 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(disasmData[0].m_strMnemonic, "int3"); //initial bp
			EXPECT_EQ(disasmData[1].m_strMnemonic, "int3"); //set bp
			EXPECT_EQ(disasmData[2].m_strMnemonic, "push"); //reverted instruction
			EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 3); //3 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_9

TEST_F(WindowsReconTests, SE_MT_AT_FTime_ISteps_Dbg_Test9)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test9.configWindowsRecon.BpAtAssemblyFxn.AllThreads.InfiniteStep.FiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.AllThreads.InfiniteStep.FiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_10

TEST_F(WindowsReconTests, SE_MT_AT_FTime_ISteps_Rel_Test10)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test10.configWindowsRecon.BpAtAssemblyFxn.AllThreads.InfiniteStep.FiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.AllThreads.InfiniteStep.FiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_11

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepsAtInit_Dbg_Test11)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test11.configWindowsRecon.AllThreads.FiniteStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.AllThreads.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 10); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(2, uniqueThreadIds.size());

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			//auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			//EXPECT_EQ(disasmData[2].m_strMnemonic, "push");
			//EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_12

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepsAtInit_Rel_Test12)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test12.configWindowsRecon.AllThreads.FiniteStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.AllThreads.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 10); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(2, uniqueThreadIds.size());

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			//auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			//EXPECT_EQ(disasmData[2].m_strMnemonic, "push");
			//EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_13

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_Dbg_Test13)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test13.configWindowsRecon.Thread1.FiniteStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 10); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 10); //10 disassembled instuctions

			//auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			//EXPECT_EQ(disasmData[2].m_strMnemonic, "push");
			//EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_14

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_Rel_Test14)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test14.configWindowsRecon.Thread1.FiniteStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 10); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			
			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 10); //10 disassembled instuctions
			//auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			//EXPECT_EQ(disasmData[2].m_strMnemonic, "push");
			//EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_15

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_1Step_Dbg_Test15)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test15.configWindowsRecon.Thread1.FiniteStep.SingleStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 1); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(disasmData[0].m_strMnemonic, "int3");
			EXPECT_EQ(disasmData[0].m_u32ThreadNum, 1);
			EXPECT_EQ(disasmData[0].m_u64ThreadTraps, 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1); //1 disassembled instuctions

			//EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_16

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_1Step_Rel_Test16)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test16.configWindowsRecon.Thread1.FiniteStep.SingleStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 1); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(disasmData[0].m_strMnemonic, "int3");
			EXPECT_EQ(disasmData[0].m_u32ThreadNum, 1);
			EXPECT_EQ(disasmData[0].m_u64ThreadTraps, 1);
			//EXPECT_EQ(disasmData[2].m_strOpcode, "rbx");

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1); //1 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_17

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepAtInit_1Step_Dbg_Test17)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test17.configWindowsRecon.AllThreads.FiniteStep.SingleStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 1); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(disasmData[0].m_strMnemonic, "sub"); //keeping for now
			EXPECT_EQ(disasmData[0].m_u32ThreadNum, 2);
			EXPECT_EQ(disasmData[0].m_u64ThreadTraps, 1);
			EXPECT_EQ(disasmData[0].m_u64RipHitOrder, 1);
			EXPECT_EQ(disasmData[0].m_u64RipTimesHit, 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1); //1 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_18

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepAtInit_1Step_Rel_Test18)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test18.configWindowsRecon.AllThreads.FiniteStep.SingleStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 1); //10 disassembled instuctions
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			auto disasmData = orm.ReadAllData<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(disasmData[0].m_strMnemonic, "sub"); //keeping for now
			EXPECT_EQ(disasmData[0].m_u32ThreadNum, 2);
			EXPECT_EQ(disasmData[0].m_u64ThreadTraps, 1);
			EXPECT_EQ(disasmData[0].m_u64RipHitOrder, 1);
			EXPECT_EQ(disasmData[0].m_u64RipTimesHit, 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1); //1 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_19

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_100Step_Dbg_Test19)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test19.configWindowsRecon.Thread1.FiniteStep.HundredStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 100); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_20

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_100Step_Rel_Test20)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test20.configWindowsRecon.Thread1.FiniteStep.HundredStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 100); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_21

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_1000Step_Dbg_Test21)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test21.configWindowsRecon.Thread1.FiniteStep.ThousandStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1000); //1000 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_22

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1_ITime_FStepAtInit_1000Step_Rel_Test22)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test22.configWindowsRecon.Thread1.FiniteStep.ThousandStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1000); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_23

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepAtInit_100Step_Dbg_Test23)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test23.configWindowsRecon.AllThreads.FiniteStep.HundredStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 100); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_24

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepAtInit_100Step_Rel_Test24)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test24.configWindowsRecon.AllThreads.FiniteStep.HundredStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 100); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif


#ifdef TEST_25

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepAtInit_1000Step_Dbg_Test25)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test25.configWindowsRecon.AllThreads.FiniteStep.ThousandStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1000); //1000 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_26

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_AT_ITime_FStepAtInit_1000Step_Rel_Test26)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test26.configWindowsRecon.AllThreads.FiniteStep.ThousandStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(10));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 1000); //1000 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_27

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1T2_ITime_ISteps_Dbg_Test27)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 1; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test27.configWindowsRecon.T1T2.InfiniteStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(180));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 2);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0])); //Fix, only giving first index.
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_28

//TODO: Validate assembly
TEST_F(WindowsReconTests, SE_MT_T1T2_ITime_ISteps_Rel_Test28)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 1; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test28.configWindowsRecon.T1T2.InfiniteStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
					std::this_thread::sleep_for(std::chrono::seconds(180));
					std::string msg = "Test Over";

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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 10);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 2);

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}

#endif

#ifdef TEST_29
TEST_F(WindowsReconTests, SE_MT_T1_FTime_ISteps_Dbg_Test29)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test29.configWindowsRecon.Thread1.InfiniteStep.FiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_30
TEST_F(WindowsReconTests, SE_MT_T1_FTime_ISteps_Rel_Test30)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test30.configWindowsRecon.Thread1.InfiniteStep.FiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(1, uniqueThreadIds.size());
			EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_31
TEST_F(WindowsReconTests, SE_MT_AT_FTime_ISteps_Dbg_Test31)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test31.configWindowsRecon.AllThreads.InfiniteStep.FiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(uniqueThreadIds.size(),2);
			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_32
TEST_F(WindowsReconTests, SE_MT_AT_FTime_ISteps_Rel_Test32)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test32.configWindowsRecon.AllThreads.InfiniteStep.FiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_GE(uniqueThreadIds.size(), 2);

			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_33
TEST_F(WindowsReconTests, SE_MT_T2_FTime_ISteps_Dbg_Test33)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test33.configWindowsRecon.Thread2.FiniteStep.FiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			//EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			EXPECT_EQ(2, uniqueThreadIds[0]); //Tracking only thread 1

			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 100); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_34
TEST_F(WindowsReconTests, SE_MT_T2_FTime_ISteps_Rel_Test34)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test34.configWindowsRecon.Thread2.FiniteStep.FiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			//EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 1);
			EXPECT_EQ(2, uniqueThreadIds[0]); //Tracking only thread 1

			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));
			EXPECT_EQ(regHitCount[0], 100); //100 disassembled instuctions

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_35
TEST_F(WindowsReconTests, SE_MT_T2T3_FTime_ISteps_Dbg_Test35)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test35.configWindowsRecon.T2T3.InfifiniteStep.FiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			//EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 2);

			if (uniqueThreadIds.size() == 2)
			{
				EXPECT_EQ(2, uniqueThreadIds[0]);
				EXPECT_EQ(3, uniqueThreadIds[1]); 
			}


			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif


#ifdef TEST_36
TEST_F(WindowsReconTests, SE_MT_T2T3_FTime_ISteps_Rel_Test36)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test36.configWindowsRecon.T2T3.InfifiniteStep.FiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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

					auto procsCreated = MetricsRegistry::ProcessesCreated.load();
					EXPECT_EQ(1, procsCreated);
					auto procsExited = MetricsRegistry::ProcessesExited.load();
					EXPECT_EQ(1, procsExited);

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
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			//EXPECT_GE(valuesCountDisasm, 1000);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 2);

			if (uniqueThreadIds.size() == 2)
			{
				EXPECT_EQ(2, uniqueThreadIds[0]);
				EXPECT_EQ(3, uniqueThreadIds[1]);
			}


			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_37
TEST_F(WindowsReconTests, SE_MT_BpAtAsmFunction_T2_ITime_IStep_NoDisasm_Dbg_Test37)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test37.configWindowsRecon.BpAtAssemblyFxn.T2.InfifiniteStep.InfiniteTime.Debug.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 0);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 0);

	/*		if (uniqueThreadIds.size() == 2)
			{
				EXPECT_EQ(2, uniqueThreadIds[0]);
				EXPECT_EQ(3, uniqueThreadIds[1]);
			}*/


			//EXPECT_EQ(1, uniqueThreadIds.size());
			//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			//logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#ifdef TEST_38
TEST_F(WindowsReconTests, SE_MT_BpAtAsmFunction_T2_ITime_IStep_NoDisasm_Rel_Test38)
{
	//return;
	const char* env = std::getenv("AGENT");

	//Run 5 times, make sure static settings get cleared out correctly by app
	for (int i = 0; i < 2; i++)
	{
		//Run app
		{
			std::string cfgPath = "./test38.configWindowsRecon.BpAtAssemblyFxn.T2.InfifiniteStep.InfiniteTime.Release.json";
			std::string cfgSystemPath = "./configWindowsRecon.Thread1.FiniteStep.InfiniteTime.SystemEngineTests.json";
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
			auto valuesCountResults = orm.GetCount<SchemaResultsData>(u32TestId);
			EXPECT_EQ(1, valuesCountResults);
			auto valuesCountBinaries = orm.GetCount<SchemaBinariesData>(u32TestId);
			EXPECT_GE(valuesCountBinaries, 3);
			auto valuesCountDisasm = orm.GetCount<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(valuesCountDisasm, 0);
			auto uniqueThreadIds = orm.GetUniqueThreadNumbers<SchemaMapThreadsData>(u32TestId);
			EXPECT_EQ(uniqueThreadIds.size(), 0);

			/*		if (uniqueThreadIds.size() == 2)
					{
						EXPECT_EQ(2, uniqueThreadIds[0]);
						EXPECT_EQ(3, uniqueThreadIds[1]);
					}*/


					//EXPECT_EQ(1, uniqueThreadIds.size());
					//EXPECT_EQ(1, uniqueThreadIds[0]); //Tracking only thread 1

			auto regHitCount = orm.GetTotalRipHitCount<SchemaMapThreadsData>(u32TestId);
			logger->info(std::format("Testing Iteration: {}", i));
			logger->info(std::format("Summary: "));
			logger->info(std::format("   Binaries Loaded: {}", valuesCountBinaries));
			//logger->info(std::format("   Unique Threads: {}", uniqueThreadIds[0]));
			logger->info(std::format("   SchemaMapThreadsData Rows: {}", valuesCountDisasm));
			logger->info(std::format("   RipHitCount: {}", regHitCount[0]));

			orm.CloseConnection(u32TestId);
		}
	}
}
#endif

#endif


