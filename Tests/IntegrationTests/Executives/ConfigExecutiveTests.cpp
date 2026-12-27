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

class ConfigExecutiveTests : public ::testing::Test
{
public:
	static inline std::string logName = "ConfigExecutiveTests.log";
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

			auto logger = spdlog::rotating_logger_mt("EngineLog", "logs/EngineLogsConfigExecutiveTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_on(spdlog::level::level_enum::err);
			spdlog::flush_every(std::chrono::seconds(flushRate));
			spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
			});

		//Initialize Logger
		{
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/ConfigExecutiveTests.log", max_size, max_files);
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
private:

};
#if defined (_WIN32) || defined(_WIN64)
TEST_F(ConfigExecutiveTests, ConfigWindows_SingleExec_Recon_MapThreads)
{
	LogTestStartInEngineLogs();

	const char* env = std::getenv("AGENT");

	std::string cfgPath = "./configWindows_SingleExec_Recon_MapThreads.json";
	std::string cfgSystemPath = "./configSystem.json";
	try {
		std::unique_ptr< ConfigExecutive> upCfgExec = std::make_unique<ConfigExecutive>(cfgPath, cfgSystemPath);
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->error(ex.what());
	}

	auto dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	EXPECT_EQ(dbSettings.m_bDropOnRestart, true);
	EXPECT_EQ(dbSettings.m_strDatabasePath, "EngineDatabase.db");
	EXPECT_EQ(dbSettings.m_u32RunId, 12345678);

	auto logSettings = ConfigRegistry::GetSystemLogSettings();
	EXPECT_EQ(logSettings.m_bClearOldLogs, true);
	EXPECT_EQ(logSettings.m_u32FlushRate, 1);
	EXPECT_EQ(logSettings.m_strLogLevel, "debug");
	EXPECT_EQ(logSettings.m_u32MaxFiles, 3);
	EXPECT_EQ(logSettings.m_u32MaxSize, 5);


	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	auto it = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigWindows_SingleExec_Recon_MapThreads";
		});

	EXPECT_NE(it, opSettings.end());
	EXPECT_EQ(it->m_strExecutablePath, "..\\..\\..\\..\\Projects\\CodeUnderTestV2\\out\\build\\windows-debug\\Source\\TestCode.exe");
	EXPECT_EQ(it->m_strExecutableArgs, "--keep_alive=true --test=WindowsTest_ImportedHelloworld");
	EXPECT_EQ(it->m_strExecutiveNiceName, "ConfigWindows_SingleExec_Recon_MapThreads");
	EXPECT_EQ(it->m_strOperationype, "RECON");

	EXPECT_EQ(it->m_dataStartOptions.m_bClearDbgFlag, true);
	EXPECT_EQ(it->m_dataStartOptions.m_bStorePeb, true);
	EXPECT_EQ(it->m_dataStartOptions.m_strParamaters, "DEBUG");

	for (auto& profile : it->m_dataManagerOptions.m_dataProfiles)
	{
		EXPECT_EQ(profile.m_i64Timespan, -1);
		EXPECT_EQ(profile.m_strProfileType, "RECON_MAP_THREADS");

		auto threadsToProcess = profile.m_mapProfileOptions.find("threadsToProcess");
		EXPECT_NE(threadsToProcess, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["threadsToProcess"], "ALL");

		auto takeRegSnapshot = profile.m_mapProfileOptions.find("takeRegSnapshot");
		EXPECT_NE(takeRegSnapshot, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["takeRegSnapshot"], "true");

		auto startLocation = profile.m_mapProfileOptions.find("startLocation");
		EXPECT_NE(startLocation, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["startLocation"], "SayHelloWorldExternal");

		auto stepsToTake = profile.m_mapProfileOptions.find("stepsToTake");
		EXPECT_NE(stepsToTake, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["stepsToTake"], "-1");

	}

	LogTestEndInEngineLogs();
}

TEST_F(ConfigExecutiveTests, ConfigWindows_SingleExec_Attack_FuzzThreads)
{
	LogTestStartInEngineLogs();

	std::string cfgPath = "./configWindows_SingleExec_Attack_FuzzThreads.json";
	std::string cfgSystemPath = "./configSystem.json";
	try {
		std::unique_ptr< ConfigExecutive> upCfgExec = std::make_unique<ConfigExecutive>(cfgPath, cfgSystemPath);
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->error(ex.what());
	}

	auto dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	EXPECT_EQ(dbSettings.m_bDropOnRestart, true);
	EXPECT_EQ(dbSettings.m_strDatabasePath, "EngineDatabase.db");
	EXPECT_EQ(dbSettings.m_u32RunId, 12345678);

	auto logSettings = ConfigRegistry::GetSystemLogSettings();
	EXPECT_EQ(logSettings.m_bClearOldLogs, true);
	EXPECT_EQ(logSettings.m_u32FlushRate, 1);
	EXPECT_EQ(logSettings.m_strLogLevel, "debug");
	EXPECT_EQ(logSettings.m_u32MaxFiles, 3);
	EXPECT_EQ(logSettings.m_u32MaxSize, 5);


	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	auto it = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigWindows_SingleExec_Attack_FuzzThreads";
		});

	EXPECT_NE(it, opSettings.end());
	EXPECT_EQ(it->m_strExecutablePath, "..\\..\\..\\..\\Projects\\CodeUnderTestV2\\out\\build\\windows-debug\\Source\\TestCode.exe");
	EXPECT_EQ(it->m_strExecutableArgs, "--keep_alive=true --test=WindowsTest_ImportedHelloworld");
	EXPECT_EQ(it->m_strExecutiveNiceName, "ConfigWindows_SingleExec_Attack_FuzzThreads");
	EXPECT_EQ(it->m_strOperationype, "ATTACK");

	EXPECT_EQ(it->m_dataStartOptions.m_bClearDbgFlag, true);
	EXPECT_EQ(it->m_dataStartOptions.m_bStorePeb, true);
	EXPECT_EQ(it->m_dataStartOptions.m_strParamaters, "DEBUG");

	for (auto& profile : it->m_dataManagerOptions.m_dataProfiles)
	{
		EXPECT_EQ(profile.m_i64Timespan, -1);
		EXPECT_EQ(profile.m_strProfileType, "ATTACK_FUZZ_RANDOM_REGISTERS");

		auto threadsToProcess = profile.m_mapProfileOptions.find("threadsToFuzz");
		EXPECT_NE(threadsToProcess, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["threadsToFuzz"], "1,2,3");

		auto takeRegSnapshot = profile.m_mapProfileOptions.find("takeRegSnapshot");
		EXPECT_NE(takeRegSnapshot, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["takeRegSnapshot"], "true");

		auto startLocation = profile.m_mapProfileOptions.find("startLocation");
		EXPECT_NE(startLocation, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["startLocation"], "INIT");

		auto stepsToTake = profile.m_mapProfileOptions.find("stepsToTake");
		EXPECT_NE(stepsToTake, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["stepsToTake"], "-1");

	}

	LogTestEndInEngineLogs();
}

TEST_F(ConfigExecutiveTests, ConfigWindows_MultiExec_InvalidMixedExecTypes)
{
	LogTestStartInEngineLogs();

	std::string cfgPath = "./configWindows_MultiExec_InvalidMixedExecTypes.json";
	std::string cfgSystemPath = "./configSystem.json";
	std::unique_ptr< ConfigExecutive> upCfgExec;
	try {
		upCfgExec = std::make_unique<ConfigExecutive>(cfgPath, cfgSystemPath);
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->error(ex.what());
	}

	auto dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	EXPECT_EQ(dbSettings.m_bDropOnRestart, true);
	EXPECT_EQ(dbSettings.m_strDatabasePath, "EngineDatabase.db");
	EXPECT_EQ(dbSettings.m_u32RunId, 12345678);

	auto logSettings = ConfigRegistry::GetSystemLogSettings();
	EXPECT_EQ(logSettings.m_bClearOldLogs, true);
	EXPECT_EQ(logSettings.m_u32FlushRate, 1);
	EXPECT_EQ(logSettings.m_strLogLevel, "debug");
	EXPECT_EQ(logSettings.m_u32MaxFiles, 3);
	EXPECT_EQ(logSettings.m_u32MaxSize, 5);


	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	auto itAttack = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigWindows_MultiExec_InvalidMixedExecTypes_Attack_FuzzThreads";
		});

	auto itRecon = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigWindows_MultiExec_InvalidMixedExecTypes_Recon_MapThreads";
		});

	std::vector< ExecutiveOperatorConfig> vecInvalidSettings;
	vecInvalidSettings.push_back(*itAttack);
	vecInvalidSettings.push_back(*itRecon);

	try
	{
		upCfgExec->ValidateConfigSettings(vecInvalidSettings);
		FAIL();
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->info(ex.what());
	}

	LogTestEndInEngineLogs();
}

#elif defined(__linux__)
TEST_F(ConfigExecutiveTests, ConfigLinux_SingleExec_Recon_MapThreads)
{
	LogTestStartInEngineLogs();
	auto logger = spdlog::get("MainTestLog");

	auto cp = std::filesystem::current_path();
	logger->info("Current path: {}", cp.string());

	std::string cfgPath = "./configLinux_SingleExec_Recon_MapThreads.json";
	const char* env = std::getenv("AGENT");

	bool isJenkins = false;
	if (env != nullptr)
	{
		if (std::string(env) == "JENKINS")
		{
			isJenkins = true;
			cfgPath = "./configLinux_SingleExec_Recon_MapThreads.agent.json";
		}
	}

	std::string cfgSystemPath = "./configSystem.json";
	try {
		std::unique_ptr< ConfigExecutive> upCfgExec = std::make_unique<ConfigExecutive>(cfgPath, cfgSystemPath);
	}
	catch (std::exception& ex)
	{
		logger->error(ex.what());
	}
	auto dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	EXPECT_EQ(dbSettings.m_bDropOnRestart, true);
	EXPECT_EQ(dbSettings.m_strDatabasePath, "EngineDatabase.db");
	EXPECT_EQ(dbSettings.m_u32RunId, 12345678);

	auto logSettings = ConfigRegistry::GetSystemLogSettings();
	EXPECT_EQ(logSettings.m_bClearOldLogs, true);
	EXPECT_EQ(logSettings.m_u32FlushRate, 1);
	EXPECT_EQ(logSettings.m_strLogLevel, "debug");
	EXPECT_EQ(logSettings.m_u32MaxFiles, 3);
	EXPECT_EQ(logSettings.m_u32MaxSize, 5);

	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	auto it = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigLinux_SingleExec_Recon_MapThreads";
		});

	EXPECT_NE(it, opSettings.end());
	if (!isJenkins)
		EXPECT_EQ(it->m_strExecutablePath, "../../../../../CodeUnderTestV2/out/build/wsl-debug/Source/TestCode");
	else
		EXPECT_EQ(it->m_strExecutablePath, "../../../../Projects/CodeUnderTestV2/out/build/wsl-debug/Source/TestCode");

	EXPECT_EQ(it->m_strExecutableArgs, "--keep_alive=true --test=LinuxTest_Helloworld");
	EXPECT_EQ(it->m_strExecutiveNiceName, "ConfigLinux_SingleExec_Recon_MapThreads");
	EXPECT_EQ(it->m_strOperationype, "RECON");

	for (auto& profile : it->m_dataManagerOptions.m_dataProfiles)
	{
		EXPECT_EQ(profile.m_i64Timespan, -1);
		EXPECT_EQ(profile.m_strProfileType, "RECON_MAP_THREADS");

		auto threadsToProcess = profile.m_mapProfileOptions.find("threadsToProcess");
		EXPECT_NE(threadsToProcess, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["threadsToProcess"], "ALL");

		auto takeRegSnapshot = profile.m_mapProfileOptions.find("takeRegSnapshot");
		EXPECT_NE(takeRegSnapshot, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["takeRegSnapshot"], "true");

		auto startLocation = profile.m_mapProfileOptions.find("startLocation");
		EXPECT_NE(startLocation, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["startLocation"], "INIT");

		auto stepsToTake = profile.m_mapProfileOptions.find("stepsToTake");
		EXPECT_NE(stepsToTake, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["stepsToTake"], "-1");

	}

	LogTestEndInEngineLogs();
}

TEST_F(ConfigExecutiveTests, ConfigLinux_SingleExec_Attack_FuzzThreads)
{
	LogTestStartInEngineLogs();

	auto cp = std::filesystem::current_path();

	std::string cfgPath = "./configLinux_SingleExec_Attack_FuzzThreads.json";
	const char* env = std::getenv("AGENT");

	bool isJenkins = false;
	if (env != nullptr)
	{
		if (std::string(env) == "JENKINS")
		{
			isJenkins = true;
			cfgPath = "./configLinux_SingleExec_Attack_FuzzThreads.agent.json";
		}
	}


	std::string cfgSystemPath = "./configSystem.json";
	try {
		std::unique_ptr< ConfigExecutive> upCfgExec = std::make_unique<ConfigExecutive>(cfgPath, cfgSystemPath);
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->error(ex.what());
	}
	auto dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	EXPECT_EQ(dbSettings.m_bDropOnRestart, true);
	EXPECT_EQ(dbSettings.m_strDatabasePath, "EngineDatabase.db");
	EXPECT_EQ(dbSettings.m_u32RunId, 12345678);

	auto logSettings = ConfigRegistry::GetSystemLogSettings();
	EXPECT_EQ(logSettings.m_bClearOldLogs, true);
	EXPECT_EQ(logSettings.m_u32FlushRate, 1);
	EXPECT_EQ(logSettings.m_strLogLevel, "debug");
	EXPECT_EQ(logSettings.m_u32MaxFiles, 3);
	EXPECT_EQ(logSettings.m_u32MaxSize, 5);

	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	auto it = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigLinux_SingleExec_Attack_FuzzThreads";
		});

	EXPECT_NE(it, opSettings.end());
	if (!isJenkins)
		EXPECT_EQ(it->m_strExecutablePath, "../../../../../CodeUnderTestV2/out/build/wsl-debug/Source/TestCode");
	else
		EXPECT_EQ(it->m_strExecutablePath, "../../../../Projects/CodeUnderTestV2/out/build/wsl-debug/Source/TestCode");

	EXPECT_EQ(it->m_strExecutableArgs, "--keep_alive=true --test=LinuxTest_Helloworld");
	EXPECT_EQ(it->m_strExecutiveNiceName, "ConfigLinux_SingleExec_Attack_FuzzThreads");
	EXPECT_EQ(it->m_strOperationype, "ATTACK");

	for (auto& profile : it->m_dataManagerOptions.m_dataProfiles)
	{
		EXPECT_EQ(profile.m_i64Timespan, -1);
		EXPECT_EQ(profile.m_strProfileType, "ATTACK_FUZZ_RANDOM_REGISTERS");

		auto threadsToProcess = profile.m_mapProfileOptions.find("threadsToFuzz");
		EXPECT_NE(threadsToProcess, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["threadsToFuzz"], "1,2,3");

		auto takeRegSnapshot = profile.m_mapProfileOptions.find("takeRegSnapshot");
		EXPECT_NE(takeRegSnapshot, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["takeRegSnapshot"], "true");

		auto startLocation = profile.m_mapProfileOptions.find("startLocation");
		EXPECT_NE(startLocation, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["startLocation"], "INIT");

		auto stepsToTake = profile.m_mapProfileOptions.find("stepsToTake");
		EXPECT_NE(stepsToTake, profile.m_mapProfileOptions.end());
		EXPECT_EQ(profile.m_mapProfileOptions["stepsToTake"], "-1");

	}

	LogTestEndInEngineLogs();
}

TEST_F(ConfigExecutiveTests, ConfigLinux_MultiExec_InvalidMixedExecTypes)
{
	LogTestStartInEngineLogs();

	std::string cfgPath = "./configLinux_MultiExec_InvalidMixedExecTypes.json";

	const char* env = std::getenv("AGENT");

	bool isJenkins = false;
	if (env != nullptr)
	{
		if (std::string(env) == "JENKINS")
		{
			isJenkins = true;
			cfgPath = "./configLinux_MultiExec_InvalidMixedExecTypes.agent.json";
		}
	}
	std::string cfgSystemPath = "./configSystem.json";
	std::unique_ptr< ConfigExecutive> upCfgExec;
	try {
		upCfgExec = std::make_unique<ConfigExecutive>(cfgPath, cfgSystemPath);
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->error(ex.what());
	}

	auto dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	EXPECT_EQ(dbSettings.m_bDropOnRestart, true);
	EXPECT_EQ(dbSettings.m_strDatabasePath, "EngineDatabase.db");
	EXPECT_EQ(dbSettings.m_u32RunId, 12345678);

	auto logSettings = ConfigRegistry::GetSystemLogSettings();
	EXPECT_EQ(logSettings.m_bClearOldLogs, true);
	EXPECT_EQ(logSettings.m_u32FlushRate, 1);
	EXPECT_EQ(logSettings.m_strLogLevel, "debug");
	EXPECT_EQ(logSettings.m_u32MaxFiles, 3);
	EXPECT_EQ(logSettings.m_u32MaxSize, 5);


	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	auto itAttack = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigLinux_MultiExec_InvalidMixedExecTypes_Attack_FuzzThreads";
		});

	auto itRecon = std::find_if(opSettings.begin(), opSettings.end(),
		[&](ExecutiveOperatorConfig& s)
		{
			return s.m_strExecutiveNiceName == "ConfigLinux_MultiExec_InvalidMixedExecTypes_Recon_MapThreads";
		});

	std::vector< ExecutiveOperatorConfig> vecInvalidSettings;
	vecInvalidSettings.push_back(*itAttack);
	vecInvalidSettings.push_back(*itRecon);

	try
	{
		upCfgExec->ValidateConfigSettings(vecInvalidSettings);
		FAIL();
	}
	catch (std::exception& ex)
	{
		auto logger = spdlog::get("MainTestLog");
		logger->info(ex.what());
	}

	LogTestEndInEngineLogs();
}

#endif


