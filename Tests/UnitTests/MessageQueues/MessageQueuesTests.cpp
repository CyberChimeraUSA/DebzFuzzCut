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

#include "../../../Headers/Common/Data/MessageData.h"
#include "../../../Headers/Common/MessageQueues/MessageQueue.h"
#include "../../../Headers/Common/MessageQueues/PriorityQueue.h"

class MessageQueuesTests : public ::testing::Test
{
public:
	static inline std::string logName = "MessageQueuesTests.log";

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
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/MessageQueuesTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_every(std::chrono::seconds(flushRate));

			logger->info("Engine runtime directory at {}", path.string());
			logger->info("  Max File Size: " + std::to_string(max_size));
			logger->info("  Max Files: " + std::to_string(max_files));
		}
	}
};

void MessageQueue_SimpleHelper_SingleThread(uint64_t msgCount)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(10000);
	int highPriMsgCount = 0;

	for (uint64_t i = 0; i < msgCount; i++)
	{
		std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
		msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
		msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;

		if (!(i % 100))
		{
			msg->m_u64MessageData = 12345678;
			msg->m_strOptionalMessage = "High";
			msgQueue->Push(std::move(msg));
			highPriMsgCount++;
		}
		else
		{
			msg->m_u64MessageData = i;
			msg->m_strOptionalMessage = "Low";
			msgQueue->Push(std::move(msg));
		}
	}

	auto count = msgQueue->GetMetricsCurrentQueueCount();
	EXPECT_EQ(msgCount, count);

	for (uint64_t i = 0; i < msgCount; i++)
	{
		auto opt = msgQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
			if (!(i % 100))
			{
				EXPECT_EQ(ptr->m_u64MessageData, 12345678);
				EXPECT_EQ(ptr->m_strOptionalMessage, std::string("High"));
				highPriMsgCount--;
			}
			else
			{
				EXPECT_EQ(ptr->m_strOptionalMessage, std::string("Low"));
			}
		}
	}

	msgQueue.reset();
}

TEST_F(MessageQueuesTests, MessageQueue_Simple__1_Messages)
{
	MessageQueue_SimpleHelper_SingleThread(1);
}

TEST_F(MessageQueuesTests, MessageQueue_Simple__100_Messages)
{
	MessageQueue_SimpleHelper_SingleThread(100);
}

TEST_F(MessageQueuesTests, MessageQueue_Simple__1000_Messages)
{
	MessageQueue_SimpleHelper_SingleThread(1000);
}

TEST_F(MessageQueuesTests, MessageQueue_Simple__10000_Messages)
{
	MessageQueue_SimpleHelper_SingleThread(10000);
}

void MessageQueue_MaxExceededBy1_MultiThread(uint64_t maxQueueSize, uint64_t msgCount)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(maxQueueSize);

	std::barrier syncPoint(2);
	std::binary_semaphore semSync{ 0 };

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread");

			syncPoint.arrive_and_wait();
			for (uint64_t i = 0; i < msgCount; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low";
				msgQueue->Push(std::move(msg));
			}
			logger->info("'core' wait flag set to {}", msgQueue->GetStatusIsWaiting());

			auto count = msgQueue->GetMetricsCurrentQueueCount();
			EXPECT_EQ(maxQueueSize, count);

			logger->info("'core' found {} messages", count);

			while (count != 0)
			{
				auto opt = msgQueue->Pop();
				if (opt.has_value())
				{
					std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
					EXPECT_EQ(ptr->m_strOptionalMessage, std::string("Low"));
				}
				count = msgQueue->GetMetricsCurrentQueueCount();
			}
		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'watcher' thread");

			syncPoint.arrive_and_wait();
			while (!msgQueue->GetStatusIsWaiting())
			{
				std::this_thread::sleep_for(std::chrono::seconds(1));
				logger->info("'watcher' waiting.....");
			}

			logger->info("'watcher' wait flag set to {}", msgQueue->GetStatusIsWaiting());

			auto count = msgQueue->GetMetricsCurrentQueueCount();
			logger->info("'watcher' found {} messages", count);
			logger->info("'watcher' popping message", count);

			auto opt = msgQueue->Pop();
			if (opt.has_value())
			{
				std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
				EXPECT_EQ(ptr->m_strOptionalMessage, std::string("Low"));
			}
		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	msgQueue.reset();
}

TEST_F(MessageQueuesTests, MessageQueue_MaxExceededBy1__1000_Messages)
{
	MessageQueue_MaxExceededBy1_MultiThread(1000, 1001);
}

TEST_F(MessageQueuesTests, MessageQueue_Shutdown__EmptyQueue)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(100);

	std::barrier syncPoint(2);

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread");

			syncPoint.arrive_and_wait();

			logger->info("'core' thread waiting on emtpy queue");
			auto opt = msgQueue->Pop();
			EXPECT_EQ(std::nullopt, opt);

			logger->info("'core' thread returned for emtpy queue");

		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'shutdown' thread");

			syncPoint.arrive_and_wait();
			logger->info("'shutdown' thread sleeping for 2 seconds");
			std::this_thread::sleep_for(std::chrono::seconds(2));
			logger->info("'shutdown' thread wokeup and triggering shutdown");
			msgQueue->Shutdown();

		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	msgQueue.reset();
}

TEST_F(MessageQueuesTests, MessageQueue_Shutdown__FullQueue)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(100);

	std::barrier syncPoint(2);
	std::binary_semaphore semSync{ 0 };

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread");

			syncPoint.arrive_and_wait();

			for (uint64_t i = 0; i < 101; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low";
				msgQueue->Push(std::move(msg));
			}
		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'shutdown' thread");

			syncPoint.arrive_and_wait();
			while (!msgQueue->GetStatusIsWaiting())
			{
				std::this_thread::sleep_for(std::chrono::seconds(1));
				logger->info("'shutdown' waiting.....");
			}

			msgQueue->Shutdown();
		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	msgQueue.reset();
}

void MessageQueue_SimpleHelper_MultiThread(uint64_t maxQueueSize, uint64_t msgCount)
{
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> msgQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(maxQueueSize);

	std::barrier syncPoint(2);
	std::binary_semaphore semSync{ 0 };

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread 1");

			syncPoint.arrive_and_wait();

			for (uint64_t i = 0; i < msgCount / 2; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low-T1";
				msgQueue->Push(std::move(msg));
			}
		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread 2");

			syncPoint.arrive_and_wait();

			for (uint64_t i = 0; i < msgCount / 2; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low-T2";
				msgQueue->Push(std::move(msg));
			}
		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	auto count = msgQueue->GetMetricsCurrentQueueCount();
	EXPECT_EQ(msgCount, count);

	while (count != 0)
	{
		auto opt = msgQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
		}
		count = msgQueue->GetMetricsCurrentQueueCount();
	}

	msgQueue.reset();
}

TEST_F(MessageQueuesTests, MessageQueue_SimpleMT__2_Messages)
{
	MessageQueue_SimpleHelper_MultiThread(2, 2);
}

TEST_F(MessageQueuesTests, MessageQueue_SimpleMT__100_Messages)
{
	MessageQueue_SimpleHelper_MultiThread(100, 100);
}

TEST_F(MessageQueuesTests, MessageQueue_SimpleMT__1000_Messages)
{
	MessageQueue_SimpleHelper_MultiThread(1000, 1000);
}

TEST_F(MessageQueuesTests, MessageQueue_SimpleMT__10000_Messages)
{
	MessageQueue_SimpleHelper_MultiThread(10000, 10000);
}


////////////////////////////////////////////
// Priority Queue Tests
////////////////////////////////////////////

void PriorityQueue_SimpleHelper_SingleThread(uint64_t msgCount)
{
	std::shared_ptr<PriorityQueue<std::unique_ptr<MessageData>>> priMsgQueue = std::make_shared<PriorityQueue<std::unique_ptr<MessageData>>>(10000);
	int highPriMsgCount = 0;

	for (uint64_t i = 0; i < msgCount; i++)
	{
		std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
		msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
		msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;

		if (!(i % 100))
		{
			msg->m_u64MessageData = 12345678;
			msg->m_strOptionalMessage = "High";
			priMsgQueue->Push(std::move(msg), 100);
			highPriMsgCount++;
		}
		else
		{
			msg->m_u64MessageData = i;
			msg->m_strOptionalMessage = "Low";
			priMsgQueue->Push(std::move(msg));
		}
	}

	auto count = priMsgQueue->GetMetricsCurrentQueueCount();
	EXPECT_EQ(msgCount, count);

	while (count != 0)
	{
		auto opt = priMsgQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);

			if (highPriMsgCount != 0)
			{
				EXPECT_EQ(ptr->m_u64MessageData, 12345678);
				EXPECT_EQ(ptr->m_strOptionalMessage, std::string("High"));
				highPriMsgCount--;
			}
			else
			{
				EXPECT_EQ(ptr->m_strOptionalMessage, std::string("Low"));
			}
		}
		count = priMsgQueue->GetMetricsCurrentQueueCount();
	}

	priMsgQueue.reset();
}

TEST_F(MessageQueuesTests, PriorityQueue_Simple__1_Messages)
{
	PriorityQueue_SimpleHelper_SingleThread(1);
}

TEST_F(MessageQueuesTests, PriorityQueue_Simple__100_Messages)
{
	PriorityQueue_SimpleHelper_SingleThread(100);
}

TEST_F(MessageQueuesTests, PriorityQueue_Simple__1000_Messages)
{
	PriorityQueue_SimpleHelper_SingleThread(1000);
}

TEST_F(MessageQueuesTests, PriorityQueue_Simple__10000_Messages)
{
	PriorityQueue_SimpleHelper_SingleThread(10000);
}

void PriorityQueue_MaxExceededBy1_MultiThread(uint64_t maxQueueSize, uint64_t msgCount)
{
	std::shared_ptr<PriorityQueue<std::unique_ptr<MessageData>>> priMsgQueue = std::make_shared<PriorityQueue<std::unique_ptr<MessageData>>>(maxQueueSize);

	std::barrier syncPoint(2);
	std::binary_semaphore semSync{ 0 };

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread");

			syncPoint.arrive_and_wait();
			for (uint64_t i = 0; i < msgCount; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low";
				priMsgQueue->Push(std::move(msg));
			}
			logger->info("'core' wait flag set to {}", priMsgQueue->GetStatusIsWaiting());

			auto count = priMsgQueue->GetMetricsCurrentQueueCount();
			EXPECT_EQ(maxQueueSize, count);

			logger->info("'core' found {} messages", count);

			while (count != 0)
			{
				auto opt = priMsgQueue->Pop();
				if (opt.has_value())
				{
					std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
					EXPECT_EQ(ptr->m_strOptionalMessage, std::string("Low"));
				}
				count = priMsgQueue->GetMetricsCurrentQueueCount();
			}
		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'watcher' thread");

			syncPoint.arrive_and_wait();
			while (!priMsgQueue->GetStatusIsWaiting())
			{
				std::this_thread::sleep_for(std::chrono::seconds(1));
				logger->info("'watcher' waiting.....");
			}

			logger->info("'watcher' wait flag set to {}", priMsgQueue->GetStatusIsWaiting());

			auto count = priMsgQueue->GetMetricsCurrentQueueCount();
			logger->info("'watcher' found {} messages", count);
			logger->info("'watcher' popping message", count);

			auto opt = priMsgQueue->Pop();
			if (opt.has_value())
			{
				std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
				EXPECT_EQ(ptr->m_strOptionalMessage, std::string("Low"));
			}
		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	priMsgQueue.reset();
}

TEST_F(MessageQueuesTests, PriorityQueue_MaxExceededBy1__1000_Messages)
{
	PriorityQueue_MaxExceededBy1_MultiThread(1000, 1001);
}

TEST_F(MessageQueuesTests, PriorityQueue_Shutdown__EmptyQueue)
{
	std::shared_ptr<PriorityQueue<std::unique_ptr<MessageData>>> priMsgQueue = std::make_shared<PriorityQueue<std::unique_ptr<MessageData>>>(100);

	std::barrier syncPoint(2);

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread");

			syncPoint.arrive_and_wait();

			logger->info("'core' thread waiting on emtpy queue");
			auto opt = priMsgQueue->Pop();
			EXPECT_EQ(std::nullopt, opt);

			logger->info("'core' thread returned for emtpy queue");

		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'shutdown' thread");

			syncPoint.arrive_and_wait();
			logger->info("'shutdown' thread sleeping for 2 seconds");
			std::this_thread::sleep_for(std::chrono::seconds(2));
			logger->info("'shutdown' thread wokeup and triggering shutdown");
			priMsgQueue->Shutdown();

		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	priMsgQueue.reset();
}

TEST_F(MessageQueuesTests, PriorityQueue_Shutdown__FullQueue)
{
	std::shared_ptr<PriorityQueue<std::unique_ptr<MessageData>>> priMsgQueue = std::make_shared<PriorityQueue<std::unique_ptr<MessageData>>>(100);

	std::barrier syncPoint(2);
	std::binary_semaphore semSync{ 0 };

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread");

			syncPoint.arrive_and_wait();

			for (uint64_t i = 0; i < 101; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low";
				priMsgQueue->Push(std::move(msg));
			}
		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'shutdown' thread");

			syncPoint.arrive_and_wait();
			while (!priMsgQueue->GetStatusIsWaiting())
			{
				std::this_thread::sleep_for(std::chrono::seconds(1));
				logger->info("'shutdown' waiting.....");
			}

			priMsgQueue->Shutdown();
		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	priMsgQueue.reset();
}

void PriorityQueue_SimpleHelper_MultiThread(uint64_t maxQueueSize, uint64_t msgCount)
{
	std::shared_ptr<PriorityQueue<std::unique_ptr<MessageData>>> priMsgQueue = std::make_shared<PriorityQueue<std::unique_ptr<MessageData>>>(maxQueueSize);

	std::barrier syncPoint(2);
	std::binary_semaphore semSync{ 0 };

	auto AsyncWritesThreadA = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread 1");

			syncPoint.arrive_and_wait();

			for (uint64_t i = 0; i < msgCount / 2; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low-T1";
				priMsgQueue->Push(std::move(msg));
			}
		};

	auto AsyncWritesThreadB = [&]()
		{
			auto logger = spdlog::get("MainTestLog");
			logger->info("Started 'core' thread 2");

			syncPoint.arrive_and_wait();

			for (uint64_t i = 0; i < msgCount / 2; i++)
			{
				std::unique_ptr<MessageData> msg = std::make_unique<MessageData>();
				msg->m_enumMessageType = MessageData::MESSAGE_TYPE::DATA;
				msg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::U64;
				msg->m_u64MessageData = i;
				msg->m_strOptionalMessage = "Low-T2";
				priMsgQueue->Push(std::move(msg));
			}
		};

	auto futureThreadA = std::async(std::launch::async, AsyncWritesThreadA);
	auto futureThreadB = std::async(std::launch::async, AsyncWritesThreadB);
	futureThreadA.wait();
	futureThreadB.wait();

	auto count = priMsgQueue->GetMetricsCurrentQueueCount();
	EXPECT_EQ(msgCount, count);

	while (count != 0)
	{
		auto opt = priMsgQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
		}
		count = priMsgQueue->GetMetricsCurrentQueueCount();
	}

	priMsgQueue.reset();
}

TEST_F(MessageQueuesTests, PriorityQueue_SimpleMT__2_Messages)
{
	PriorityQueue_SimpleHelper_MultiThread(2, 2);
}

TEST_F(MessageQueuesTests, PriorityQueue_SimpleMT__100_Messages)
{
	PriorityQueue_SimpleHelper_MultiThread(100, 100);
}

TEST_F(MessageQueuesTests, PriorityQueue_SimpleMT__1000_Messages)
{
	PriorityQueue_SimpleHelper_MultiThread(1000, 1000);
}

TEST_F(MessageQueuesTests, PriorityQueue_SimpleMT__10000_Messages)
{
	PriorityQueue_SimpleHelper_MultiThread(10000, 10000);
}