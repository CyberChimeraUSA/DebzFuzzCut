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

#include "../../Mocks/IOperatingSystemMock.h"
#include "../../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../../Headers/Engine/BaseWindowsEngine.h"
#include "../../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../../Headers/DataStore/ConfigRegistry.h"
#include "../../../Headers/EntryPoint.h"

class WindowsEngineBaseClassTests : public ::testing::Test
{
public:
	static inline std::string logName = "WindowsEngineBaseClassTests.log";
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
							else if (entry.path().filename() == "EngineLogsWindowsEngineBaseClassTests" + log)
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

			auto logger = spdlog::rotating_logger_mt("EngineLog", "logs/EngineLogsWindowsEngineBaseClassTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_on(spdlog::level::level_enum::err);
			spdlog::flush_every(std::chrono::seconds(flushRate));
			spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
			});

		//Initialize Logger
		{
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/WindowsEngineBaseClassTests.log", max_size, max_files);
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

#if defined (_WIN32) || defined(_WIN64)

	class ReconWindowsEngineMocked : BaseWindowsEngine
	{
	public:
		explicit ReconWindowsEngineMocked(std::weak_ptr<IOperatingSystem> iOSApi, std::function<void(std::string)> shutdown, uint32_t id, std::string type) :
			BaseWindowsEngine(iOSApi, shutdown, id, type)
		{

		}

		void SetBreakPointWrapper(uint32_t pId, void* addr) { SetBreakPoint(pId, addr); }
		void SetProcIdtoThreadHandleWrapper(uint32_t pId, uint32_t tId, HANDLE handle) { m_dsProcIdtoThreadHandle.AddValue(pId, tId, handle); }
		void SetProcIdHandleWrapper(uint32_t pId, HANDLE handle) { m_dsProcIdtoProcHandle.AddValue(pId, handle); }
		void ReadThreadContextWrapper(uint32_t pId, uint32_t tId, CONTEXT& context) { ReadThreadContext(pId, tId, context); }
	};
#endif
private:

};


//Examples: 

//Basic
//EXPECT_CALL(*mockDebugHelper.get(), GetThreadContextWrapper(testing::_, testing::_))
//	.WillRepeatedly(testing::Return(retObj));

//Reference
//EXPECT_CALL(*mockDebugHelper.get(), GetThreadContextWrapper(testing::_, testing::_))
//.WillOnce(::testing::DoAll(
//	::testing::SetArgReferee<1>(contextDummy),
//	::testing::Return(retObj)
//));

#if defined (_WIN32) || defined(_WIN64)

TEST_F(WindowsEngineBaseClassTests, ReadThreadContext_Nominal)
{
	LogTestStartInEngineLogs();

	std::shared_ptr<IOperatingSystemMock> mockDebugHelper = std::make_shared<IOperatingSystemMock>();

	{
		std::tuple<bool, uint32_t> retObj = { true, 0 };
		CONTEXT contextDummy;
		std::memset(&contextDummy, 0, sizeof(CONTEXT));
		contextDummy.Rax = 0xDEADBEEF;

		EXPECT_CALL(*mockDebugHelper.get(), GetThreadContextWrapper(testing::_, testing::_))
			.WillOnce(::testing::DoAll(
				::testing::SetArgReferee<1>(contextDummy),
				::testing::Return(retObj)
			));
	}


	CONTEXT context;
	std::unique_ptr<ReconWindowsEngineMocked> engine = std::make_unique<ReconWindowsEngineMocked>(mockDebugHelper, [this](std::string reason) { ShutdownCallback(std::move(reason)); }, 1, "ReconWindowsEngineMocked");

	engine->SetProcIdtoThreadHandleWrapper(1234, 5678, nullptr);
	engine->ReadThreadContextWrapper(1234, 5678, context);

	EXPECT_EQ(context.Rax, 0xDEADBEEF);

}

TEST_F(WindowsEngineBaseClassTests, ReadThreadContext_Fail_NoThreadHandleSet)
{
	LogTestStartInEngineLogs();

	std::shared_ptr<IOperatingSystemMock> mockDebugHelper = std::make_shared<IOperatingSystemMock>();

	CONTEXT context;
	std::unique_ptr<ReconWindowsEngineMocked> engine = std::make_unique<ReconWindowsEngineMocked>(mockDebugHelper, [this](std::string reason) { ShutdownCallback(std::move(reason)); }, 1, "ReconWindowsEngineMocked");

	try
	{
		engine->ReadThreadContextWrapper(1234, 5678, context);
		FAIL();
	}
	catch (std::exception& ex)
	{
		SUCCEED();
	}
}


TEST_F(WindowsEngineBaseClassTests, SetBreakpoint_Nominal)
{
	LogTestStartInEngineLogs();

	std::shared_ptr<IOperatingSystemMock> mockDebugHelper = std::make_shared<IOperatingSystemMock>();

	{
		std::tuple<bool, uint32_t> retObj = { true, 0 };
		std::array<uint8_t, 1> byteStorageDataDummy;
		std::memset(&byteStorageDataDummy, 0, 1);
		byteStorageDataDummy[0] = 0xAA;

		std::array<uint8_t, 1> byteStorageBpDummy;
		std::memset(&byteStorageBpDummy, 0, 1);
		byteStorageBpDummy[0] = 0xCC;

		uint8_t breakPoint = 0xCC;

		SIZE_T bytesReadDummy = 1;
		SIZE_T bytesWrittenDummy = 1;

		HANDLE expectedHandle = reinterpret_cast<HANDLE>(0x1234);
		LPVOID expectedWriteAddr = reinterpret_cast<LPVOID>(0x7ffff1234);
		LPVOID expectedReadAddr = reinterpret_cast<LPVOID>(0x7ffff1234);
		SIZE_T expectedSizeToWrite = 1;
		SIZE_T expectedSizeToRead = 1;
		SIZE_T expectedSizeWritten = 0;

		EXPECT_CALL(*mockDebugHelper, WriteProcessMemoryWrapper(
			expectedHandle,
			expectedWriteAddr,
			::testing::NotNull(),
			expectedSizeToWrite,
			::testing::NotNull()))
			.WillOnce(::testing::DoAll(
				::testing::Invoke([&](HANDLE, LPVOID, LPCVOID lpBuffer, SIZE_T, PSIZE_T lpNumberOfBytesWritten)
					{
						// Validate the contents being written
						//EXPECT_EQ(std::memcmp(lpBuffer, testBuffer, expectedSizeToWrite), 0);
						*lpNumberOfBytesWritten = expectedSizeToWrite;
					}),
				::testing::Return(retObj)));

		EXPECT_CALL(*mockDebugHelper, ReadProcessMemoryWrapper(
			expectedHandle,
			expectedReadAddr,
			::testing::NotNull(),
			expectedSizeToWrite,
			::testing::NotNull()))
			.WillOnce(::testing::DoAll(
				::testing::Invoke([&](HANDLE, LPCVOID, LPVOID lpBuffer, SIZE_T, PSIZE_T lpNumberOfBytesRead)
					{
						// Validate the contents being written
						//EXPECT_EQ(std::memcmp(lpBuffer, testBuffer, expectedSizeToWrite), 0);
						std::memcpy(lpBuffer, &byteStorageDataDummy[0], 1);
						*lpNumberOfBytesRead = expectedSizeToRead;
					}),
				::testing::Return(retObj)))
			.WillOnce(::testing::DoAll(
					::testing::Invoke([&](HANDLE, LPCVOID, LPVOID lpBuffer, SIZE_T, PSIZE_T lpNumberOfBytesRead)
						{
							// Validate the contents being written
							//EXPECT_EQ(std::memcmp(lpBuffer, testBuffer, expectedSizeToWrite), 0);
							std::memcpy(lpBuffer, &byteStorageBpDummy[0], 1);
							*lpNumberOfBytesRead = expectedSizeToRead;
						}),
					::testing::Return(retObj)));

		//EXPECT_CALL(*mockDebugHelper.get(), ReadProcessMemoryWrapper(testing::_, testing::_, testing::_, testing::_, testing::_))
		//	.WillOnce(::testing::DoAll(
		//		::testing::SetArgReferee<2>(byteStorageDataDummy),
		//		::testing::SetArgReferee<4>(bytesReadDummy),
		//		::testing::Return(retObj)
		//	)).WillOnce(::testing::DoAll(
		//		::testing::SetArgReferee<2>(byteStorageBpDummy),
		//		::testing::SetArgReferee<4>(bytesReadDummy),
		//		::testing::Return(retObj))
		//	);

		//EXPECT_CALL(*mockDebugHelper.get(), WriteProcessMemoryWrapper(testing::_, testing::_, testing::_, testing::_, testing::_))
		//	.WillOnce(::testing::DoAll(
		//		::testing::SetArgReferee<2>(breakPoint),
		//		::testing::SetArgReferee<4>(bytesWrittenDummy),
		//		::testing::Return(retObj)
		//	));
	}

	std::unique_ptr<ReconWindowsEngineMocked> engine = std::make_unique<ReconWindowsEngineMocked>(mockDebugHelper, [this](std::string reason) { ShutdownCallback(std::move(reason)); }, 1, "ReconWindowsEngineMocked");
	engine->SetProcIdHandleWrapper(1234, reinterpret_cast<HANDLE>(0x1234));
	engine->SetBreakPointWrapper(1234,reinterpret_cast<void*>(0x7FFFF1234));
}
#endif