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

#include "../../../Headers/DataStore/MessageDisasmQueueRegistry.h"
#include "../../../Headers/DataStore/MessageTransactionQueueRegistry.h"
#include "../../../Headers/Executives/DisasmExecutive.h"
#include "../../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../../Headers/Common/Data/RawThreadData.h"
#include "../../../Headers/Common/Helpers/TimeHelper.h"


class DisasmExecutiveTests : public ::testing::Test
{
public:
	static inline std::string logName = "DisasmExecutiveTests.log";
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

			auto logger = spdlog::rotating_logger_mt("EngineLog", "logs/EngineLogsDisasmExecutiveTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_on(spdlog::level::level_enum::err);
			spdlog::flush_every(std::chrono::seconds(flushRate));
			spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
			});

		//Initialize Logger
		{
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/DisasmExecutiveTests.log", max_size, max_files);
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


TEST_F(DisasmExecutiveTests, CreationTest)
{
	LogTestStartInEngineLogs();

	std::unique_ptr< DisasmExecutive> upDisasmExecutive = std::make_unique<DisasmExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	auto createdTime = upDisasmExecutive->GetCreatedTime();
	EXPECT_NE("", createdTime);

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 1);
	}

	upDisasmExecutive.reset();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 0);
	}

	LogTestEndInEngineLogs();
}

TEST_F(DisasmExecutiveTests, SingleInstructionTest)
{
	//Log Start
	LogTestStartInEngineLogs();

	auto spDataBaseStubMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<Job>>>(ConstMaxErrorQueueSize);
	MessageTransactionQueueRegistry::RegisterQueue("DatabaseExecutive", 1, spDataBaseStubMessageQueue);

	std::unique_ptr< DisasmExecutive> upDisasmExecutive = std::make_unique<DisasmExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDisasmExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 1);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(1);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 1);
	}

	auto queue = MessageDisasmQueueRegistry::GetQueue("DisasmExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);

	//More than 1 run to force cache usage
	for (int i = 0; i < 5; i++)
	{
		std::future<void> fut;

		RawThreadData dataMsgCopy;
		if (auto spQueue = queue.value().lock())
		{
			RawThreadData dataMsg;
			std::unique_ptr<DisasmJobData> job = std::make_unique<DisasmJobData>();
			dataMsg.m_u64RipAddress = 0x00007ffbfa5bd78d;
			dataMsg.m_vecBytesMessageData.push_back(0xcc);

			dataMsg.m_u32BinaryId = 1111;
			dataMsg.m_u32ResultsId = 5678;
			dataMsg.m_u32ThreadNum = 1;
			dataMsg.m_u32ProcessId = 2222;
			dataMsg.m_u32ThreadId = 1234;
			dataMsg.m_u64ThreadTraps = 666;
			dataMsg.m_u64RipOffset = 0xbfa5bd78d;
			dataMsg.m_u64RipHitOrder = 500;
			dataMsg.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();

			dataMsgCopy = dataMsg;
			job->data = std::move(dataMsg);
			fut = job->done.get_future();
			spQueue->Push(std::move(job));
		}

		fut.get();

		auto opt = spDataBaseStubMessageQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<Job, std::default_delete<Job>> ptr = std::move(*opt);
			SchemaMapThreadsData payload = std::get< SchemaMapThreadsData>(ptr->schema);
			EXPECT_EQ(dataMsgCopy.m_u64RipOffset, payload.m_u64RipOffset);
			EXPECT_EQ(dataMsgCopy.m_u32BinaryId, payload.m_u32BinaryId);
			EXPECT_EQ(dataMsgCopy.m_u32ResultsId, payload.m_u32ResultsId);
			EXPECT_EQ(dataMsgCopy.m_u32ThreadNum, payload.m_u32ThreadNum);
			EXPECT_EQ(dataMsgCopy.m_u32ThreadId, payload.m_u32ThreadId);
			EXPECT_EQ(dataMsgCopy.m_u64ThreadTraps, payload.m_u64ThreadTraps);
			EXPECT_EQ(dataMsgCopy.m_u64RipHitOrder, payload.m_u64RipHitOrder);
			EXPECT_EQ(dataMsgCopy.m_strCreatedTimestamp, payload.m_strCreatedTimestamp);
			EXPECT_EQ("int3", payload.m_strMnemonic);
		}
	}

	auto isUnregistered = MessageTransactionQueueRegistry::UnregisterQueue("DatabaseExecutive", 1);

	upDisasmExecutive.reset();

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

TEST_F(DisasmExecutiveTests, MultipleInstructionTest)
{
	//Log Start
	LogTestStartInEngineLogs();

	auto spDataBaseStubMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<Job>>>(ConstMaxErrorQueueSize);
	MessageTransactionQueueRegistry::RegisterQueue("DatabaseExecutive", 1, spDataBaseStubMessageQueue);

	std::unique_ptr< DisasmExecutive> upDisasmExecutive = std::make_unique<DisasmExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
	upDisasmExecutive->Start();

	{
		auto createdList = OperationsRegistry::ExecsCreated.GetValue(1);
		EXPECT_TRUE(createdList.has_value());
		EXPECT_EQ(createdList.value().size(), 1);
		auto runningList = OperationsRegistry::ExecsRunning.GetValue(1);
		EXPECT_TRUE(runningList.has_value());
		EXPECT_EQ(runningList.value().size(), 1);
	}

	auto queue = MessageDisasmQueueRegistry::GetQueue("DisasmExecutive", ConstRootExecId);
	EXPECT_NE(std::nullopt, queue);

	//0x00007ffe771fd78e eb00                 jmp     00007FFE771FD790
	//0x00007ffe771fd790 4883c438             add     rsp, 38h
	//0x00007ffe771fd794 c3                   ret
	//0x00007ffe771fd758 4883ec38             sub     rsp, 38h
	//0x00007ffe771fd75c c644244000           mov     byte ptr[rsp + 40h], 0
	//0x00007ffe771fd761 488364242000		  and     qword ptr[rsp + 20h], 0
	//0x00007ffe771fd767 41b901000000         mov     r9d, 1
	//0x00007ffe771fd76d 4c8d442440           lea     r8, [rsp + 40h]
	//0x00007ffe771fd772 418d5110             lea     edx, [r9 + 10h]
	//0x00007ffe771fd77d e88e300400           call    00007FFE77240810
	//0x00007ffe771fd782 85c0                 test    eax, eax
	//0x00007ffe771fd784 780a                 js      00007FFE771FD790
	//0x00007ffe771fd786 807c244000           cmp     byte ptr[rsp + 40h], 0
	//0x00007ffe771fd78b 7503                 jne     00007FFE771FD790
	
	//(rip,machine-code)->(mnemonic,opcode)
	std::map<std::tuple<uint64_t, std::vector<uint8_t>>, std::tuple<std::string, std::string>> instructions;
	std::vector<uint8_t> inst_jmp = { 0xeb, 0x00 };
	std::vector<uint8_t> inst_add = { 0x48, 0x83,0xc4, 0x38 };
	std::vector<uint8_t> inst_ret = { 0xc3 };
	std::vector<uint8_t> inst_sub = { 0x48, 0x83, 0xec, 0x38 };
	std::vector<uint8_t> inst_mov_ptr = { 0xc6, 0x44, 0x24, 0x40, 0x00 };
	std::vector<uint8_t> inst_and = { 0x48, 0x83, 0x64, 0x24, 0x20, 0x00 };
	std::vector<uint8_t> inst_mov_reg = { 0x41, 0xb9, 0x01, 0x00, 0x00, 0x00 };
	std::vector<uint8_t> inst_lea_64bit_reg = { 0x4c, 0x8d, 0x44, 0x24, 0x40 };
	std::vector<uint8_t> inst_lea_32bit_reg = { 0x41, 0x8d, 0x51, 0x10 };
	std::vector<uint8_t> inst_call = { 0xe8, 0x8e, 0x30, 0x04, 0x00 };
	std::vector<uint8_t> inst_test = { 0x85, 0xc0 };
	std::vector<uint8_t> inst_js = { 0x78, 0x0a };
	std::vector<uint8_t> inst_cmp = { 0x80, 0x7c, 0x24, 0x40, 0x00 };
	std::vector<uint8_t> inst_jne = { 0x75, 0x03 };

	instructions[std::make_tuple(0x00007ffe771fd78e, inst_jmp)] = std::make_tuple("jmp", "0x7ffe771fd790");
	instructions[std::make_tuple(0x00007ffe771fd790, inst_add)] = std::make_tuple("add", "rsp, 0x38");
	instructions[std::make_tuple(0x00007ffe771fd794, inst_ret)] = std::make_tuple("ret", "");
	instructions[std::make_tuple(0x00007ffe771fd758, inst_sub)] = std::make_tuple("sub", "rsp, 0x38");
	instructions[std::make_tuple(0x00007ffe771fd75c, inst_mov_ptr)] = std::make_tuple("mov", "byte ptr [rsp + 0x40], 0");
	instructions[std::make_tuple(0x00007ffe771fd761, inst_and)] = std::make_tuple("and", "qword ptr [rsp + 0x20], 0");
	instructions[std::make_tuple(0x00007ffe771fd767, inst_mov_reg)] = std::make_tuple("mov", "r9d, 1");
	instructions[std::make_tuple(0x00007ffe771fd76d, inst_lea_64bit_reg)] = std::make_tuple("lea", "r8, [rsp + 0x40]");
	instructions[std::make_tuple(0x00007ffe771fd772, inst_lea_32bit_reg)] = std::make_tuple("lea", "edx, [r9 + 0x10]");
	instructions[std::make_tuple(0x00007ffe771fd77d, inst_call)] = std::make_tuple("call", "0x7ffe77240810");
	instructions[std::make_tuple(0x00007ffe771fd782, inst_test)] = std::make_tuple("test", "eax, eax");
	instructions[std::make_tuple(0x00007ffe771fd784, inst_js)] = std::make_tuple("js", "0x7ffe771fd790");
	instructions[std::make_tuple(0x00007ffe771fd786, inst_cmp)] = std::make_tuple("cmp", "byte ptr [rsp + 0x40], 0");
	instructions[std::make_tuple(0x00007ffe771fd78b, inst_jne)] = std::make_tuple("jne", "0x7ffe771fd790");


	for (int i = 0; i < 5; i++)
	{
		//More than 1 run to force cache usage
		for (const auto& [key, value] : instructions)
		{
			std::future<void> fut;

			RawThreadData dataMsgCopy;
			if (auto spQueue = queue.value().lock())
			{
				RawThreadData dataMsg;
				std::unique_ptr<DisasmJobData> job = std::make_unique<DisasmJobData>();
				dataMsg.m_u64RipAddress = std::get<0>(key);
				dataMsg.m_vecBytesMessageData = std::get<1>(key);

				dataMsg.m_u32BinaryId = 1111;
				dataMsg.m_u32ResultsId = 5678;
				dataMsg.m_u32ThreadNum = 1;
				dataMsg.m_u32ProcessId = 2222;
				dataMsg.m_u32ThreadId = 1234;
				dataMsg.m_u64ThreadTraps = 666;
				dataMsg.m_u64RipOffset = 0xbfa5bd78d;
				dataMsg.m_u64RipHitOrder = 500;
				dataMsg.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();

				dataMsgCopy = dataMsg;
				job->data = std::move(dataMsg);
				fut = job->done.get_future();
				spQueue->Push(std::move(job));
			}

			fut.get();

			auto opt = spDataBaseStubMessageQueue->Pop();
			if (opt.has_value())
			{
				std::unique_ptr<Job, std::default_delete<Job>> ptr = std::move(*opt);
				SchemaMapThreadsData payload = std::get< SchemaMapThreadsData>(ptr->schema);
				EXPECT_EQ(dataMsgCopy.m_u64RipOffset, payload.m_u64RipOffset);
				EXPECT_EQ(dataMsgCopy.m_u32BinaryId, payload.m_u32BinaryId);
				EXPECT_EQ(dataMsgCopy.m_u32ResultsId, payload.m_u32ResultsId);
				EXPECT_EQ(dataMsgCopy.m_u32ThreadNum, payload.m_u32ThreadNum);
				EXPECT_EQ(dataMsgCopy.m_u32ThreadId, payload.m_u32ThreadId);
				EXPECT_EQ(dataMsgCopy.m_u64ThreadTraps, payload.m_u64ThreadTraps);
				EXPECT_EQ(dataMsgCopy.m_u64RipHitOrder, payload.m_u64RipHitOrder);
				EXPECT_EQ(dataMsgCopy.m_strCreatedTimestamp, payload.m_strCreatedTimestamp);
				EXPECT_EQ(std::get<0>(value), payload.m_strMnemonic);
				EXPECT_EQ(std::get<1>(value), payload.m_strOpcode);
			}
		}
	}

	auto isUnregistered = MessageTransactionQueueRegistry::UnregisterQueue("DatabaseExecutive", 1);

	upDisasmExecutive.reset();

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