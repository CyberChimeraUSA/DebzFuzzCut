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
#include "../../../Headers/Executives/ErrorExecutive.h"
#include "../../../Headers/DataStore/ExecutiveRegistry.h"

class ErrorExecutiveTests : public ::testing::Test
{
public:
	static inline std::string logName = "ErrorExecutiveTests.log";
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

			auto logger = spdlog::rotating_logger_mt("EngineLog", "logs/EngineLogsErrorExecutiveTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_on(spdlog::level::level_enum::err);
			spdlog::flush_every(std::chrono::seconds(flushRate));
			spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
			});

		//Initialize Logger
		{
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/ErrorExecutiveTests.log", max_size, max_files);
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


TEST_F(ErrorExecutiveTests, CreationTest)
{
	LogTestStartInEngineLogs();

	std::unique_ptr< ErrorExecutive> upErrorExecutive = std::make_unique<ErrorExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	auto createdTime = upErrorExecutive->GetCreatedTime();
	EXPECT_NE("", createdTime);

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 1);
	}

	upErrorExecutive.reset();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
	}

	LogTestEndInEngineLogs();
}

TEST_F(ErrorExecutiveTests, ShutdownTest)
{
	//Log Start
	LogTestStartInEngineLogs();


	std::unique_ptr< ErrorExecutive> upErrorExecutive = std::make_unique<ErrorExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upErrorExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 1);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(1);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 1);
	}


	auto queue = MessageDataQueueRegistry::GetQueue("ErrorExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);

	if (auto spQueue = queue.value().lock())
	{
		std::unique_ptr <MessageData> shutdownMsg = std::make_unique<MessageData>();
		shutdownMsg->m_enumMessageType = MessageData::MESSAGE_TYPE::ERR;
		shutdownMsg->m_enumMessageTypeErr = MessageData::MESSAGE_TYPE_ERR::CRITICAL;
		shutdownMsg->m_strOptionalMessage = "ErrorExecutiveTests->ShutdownTest";
		spQueue->Push(std::move(shutdownMsg));
	}

	std::unique_lock lock(m_mtxShutdownLock);
	bool ok = m_cvShutdownReady.wait_for(lock,std::chrono::seconds(5), [this] { return m_bShutdownTriggered.load(); });

	EXPECT_TRUE(m_bShutdownTriggered.load());
	EXPECT_TRUE(ok);

	upErrorExecutive.reset();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(1);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 0);
	}

	//Log End
	LogTestEndInEngineLogs();
}