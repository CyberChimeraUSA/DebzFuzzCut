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
#include "../../../Headers/Common/Data/MessageData.h"
#include "../../../Headers/Common/MessageQueues/MessageQueue.h"
#include "../../../Headers/Common/MessageQueues/PriorityQueue.h"

class MessageQueueRegistryTests : public ::testing::Test
{
public:
	static inline std::string logName = "MessageQueueRegistryTests.log";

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

	}
	void TearDown()override
	{
		const ::testing::TestInfo* testInfo = ::testing::UnitTest::GetInstance()->current_test_info();
		auto logger = spdlog::get("MainTestLog");
		logger->info("Ending Test: {}.{}\n", testInfo->test_suite_name(), testInfo->name());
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
						}
					}
				}
			}
		}

		//Initialize Logger
		{
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/MessageQueueRegistryTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_every(std::chrono::seconds(flushRate));

			logger->info("Engine runtime directory at {}", path.string());
			logger->info("  Max File Size: " + std::to_string(max_size));
			logger->info("  Max Files: " + std::to_string(max_files));
		}
	}
};

TEST_F(MessageQueueRegistryTests, MessageQueueRegistry_AddGetDelete_Nominal)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(10000);

	MessageDataQueueRegistry::RegisterQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345, msgQueue);

	auto queue = MessageDataQueueRegistry::GetQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345);
	EXPECT_NE(queue,std::nullopt);

	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345);
	EXPECT_TRUE(isUnregistered);
}

TEST_F(MessageQueueRegistryTests, MessageQueueRegistry_DeleteQueueAfterRegistered)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(10000);

	MessageDataQueueRegistry::RegisterQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345, msgQueue);
	msgQueue.reset();

	auto queue = MessageDataQueueRegistry::GetQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345);
	if (auto sp = queue.value().lock())
	{
		FAIL();
	}

	if (!queue.value().expired())
	{
		FAIL();
	}

	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345);
	EXPECT_TRUE(isUnregistered);
}

TEST_F(MessageQueueRegistryTests, MessageQueueRegistry_Get_Error)
{
	auto queue = MessageDataQueueRegistry::GetQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345);
	EXPECT_EQ(queue, std::nullopt);
}

TEST_F(MessageQueueRegistryTests, MessageQueueRegistry_Delete_Error)
{
	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue("MessageQueueRegistry_AddGetDelete_Nominal", 12345);
	EXPECT_FALSE(isUnregistered);
}