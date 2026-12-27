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

#include "../../../Headers/DataStore/DataStoreContainers.h"

class DataStoreContainerTests : public ::testing::Test
{
public:
	static inline std::string logName = "DataStoreContainerTests.log";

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
			auto logger = spdlog::rotating_logger_mt("MainTestLog", "logs/DataStoreContainerTests.log", max_size, max_files);
			logger->set_level(spdlog::level::level_enum::debug);
			spdlog::set_default_logger(logger);
			spdlog::flush_every(std::chrono::seconds(flushRate));

			logger->info("Engine runtime directory at {}", path.string());
			logger->info("  Max File Size: " + std::to_string(max_size));
			logger->info("  Max Files: " + std::to_string(max_files));
		}
	}
};

TEST_F(DataStoreContainerTests, DataStoreContainerTupleTests)
{
	{
		DataStoreContainerTuples<uint32_t, void*, std::string> dsTuples;
		dsTuples.AddValue(1, reinterpret_cast<void*>((uint64_t)0xDEADBEEF), "ONE");
		dsTuples.AddValue(2, reinterpret_cast<void*>((uint64_t)0xDEADFEED), "TWO");

		{
			auto value1 = dsTuples.GetValue(1, reinterpret_cast<void*>((uint64_t)0xDEADBEEF));
			EXPECT_NE(value1, std::nullopt);
			EXPECT_TRUE(value1.has_value());
			EXPECT_EQ(value1.value(), "ONE");

			auto value2 = dsTuples.GetValue(2, reinterpret_cast<void*>((uint64_t)0xDEADFEED));
			EXPECT_NE(value2, std::nullopt);
			EXPECT_TRUE(value2.has_value());
			EXPECT_EQ(value2.value(), "TWO");

			auto values = dsTuples.GetValues();
			EXPECT_EQ(values.size(), 2);
		}

		{
			auto isvalue1Erased = dsTuples.EraseValue(1, reinterpret_cast<void*>((uint64_t)0xDEADBEEF));
			EXPECT_TRUE(isvalue1Erased);

			auto isvalue2Erased = dsTuples.EraseValue(2, reinterpret_cast<void*>((uint64_t)0xDEADFEED));
			EXPECT_TRUE(isvalue2Erased);

			auto value1 = dsTuples.GetValue(1, reinterpret_cast<void*>((uint64_t)0xDEADBEEF));
			EXPECT_EQ(value1, std::nullopt);

			auto value2 = dsTuples.GetValue(2, reinterpret_cast<void*>((uint64_t)0xDEADFEED));
			EXPECT_EQ(value2, std::nullopt);

			auto values = dsTuples.GetValues();
			EXPECT_EQ(values.size(), 0);
		}
	}
}

TEST_F(DataStoreContainerTests, DataStoreContainerVectorTests)
{
	{
		DataStoreContainerVectors<uint32_t, std::string> dsVectors;
		dsVectors.AddValue(1, "ONE-1");
		dsVectors.AddValue(1, "ONE-2");
		dsVectors.AddValue(1, "ONE-3");
		dsVectors.AddValue(2, "TWO-1");
		dsVectors.AddValue(2, "TWO-2");
		dsVectors.AddValue(2, "TWO-3");

		{
			auto values = dsVectors.GetValue(1);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<std::string> strs = values.value();
			EXPECT_EQ(3, strs.size());
		}

		{
			auto values = dsVectors.GetValue(2);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<std::string> strs = values.value();
			EXPECT_EQ(3, strs.size());
		}

		//Insert bulk data
		{
			std::vector<std::string> data = { "THREE-1" ,"THREE-2" ,"THREE-3" };
			dsVectors.AddValues(3, data);
			auto values = dsVectors.GetValue(3);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<std::string> strs = values.value();
			EXPECT_EQ(3, strs.size());
		}

		//Get all values
		{
			auto data = dsVectors.GetValues();
			EXPECT_EQ(3, data.size());

			for (const auto& [key, value] : data)
			{
				EXPECT_EQ(3, value.size());
			}
		}

		//Erase based on values
		{
			auto isErased1 = dsVectors.EraseValueOfType_string(3, "THREE-1");
			EXPECT_TRUE(isErased1);
			auto isErased2 = dsVectors.EraseValueOfType_string(3, "THREE-2");
			EXPECT_TRUE(isErased2);
			auto isErased3 = dsVectors.EraseValueOfType_string(3, "THREE-3");
			EXPECT_TRUE(isErased3);

			auto values = dsVectors.GetValue(3);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<std::string> strs = values.value();
			EXPECT_EQ(0, strs.size());
		}

		//Erase based on keys
		{
			auto isErased1 = dsVectors.EraseValues(1);
			EXPECT_TRUE(isErased1);
			auto isErases2 = dsVectors.EraseValues(2);
			EXPECT_TRUE(isErases2);
			auto isErases3 = dsVectors.EraseValues(3);
			EXPECT_TRUE(isErases3);
		}

		//Key 1
		{
			auto values = dsVectors.GetValue(1);
			EXPECT_EQ(values, std::nullopt);
			EXPECT_FALSE(values.has_value());
		}

		//Key 2
		{
			auto values = dsVectors.GetValue(2);
			EXPECT_EQ(values, std::nullopt);
			EXPECT_FALSE(values.has_value());
		}

		//Key 3
		{
			auto values = dsVectors.GetValue(3);
			EXPECT_EQ(values, std::nullopt);
			EXPECT_FALSE(values.has_value());
		}
	}

	{
		DataStoreContainerVectors<uint32_t, uint32_t> dsVectors;
		dsVectors.AddValue(1, 1);
		dsVectors.AddValue(1, 2);
		dsVectors.AddValue(1, 3);
		dsVectors.AddValue(2, 1);
		dsVectors.AddValue(2, 2);
		dsVectors.AddValue(2, 3);

		{
			auto values = dsVectors.GetValue(1);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<uint32_t> strs = values.value();
			EXPECT_EQ(3, strs.size());
		}

		{
			auto values = dsVectors.GetValue(2);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<uint32_t> strs = values.value();
			EXPECT_EQ(3, strs.size());
		}

		//Insert bulk data
		{
			std::vector<uint32_t> data = { 1,2,3 };
			dsVectors.AddValues(3, data);
			auto values = dsVectors.GetValue(3);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<uint32_t> strs = values.value();
			EXPECT_EQ(3, strs.size());
		}

		//Get all values
		{
			auto data = dsVectors.GetValues();
			EXPECT_EQ(3, data.size());

			for (const auto& [key, value] : data)
			{
				EXPECT_EQ(3, value.size());
			}
		}

		//Erase based on values
		{
			auto isErased1 = dsVectors.EraseValueOfType_uint32_t(3, 1);
			EXPECT_TRUE(isErased1);
			auto isErased2 = dsVectors.EraseValueOfType_uint32_t(3, 2);
			EXPECT_TRUE(isErased2);
			auto isErased3 = dsVectors.EraseValueOfType_uint32_t(3, 3);
			EXPECT_TRUE(isErased3);

			auto values = dsVectors.GetValue(3);
			EXPECT_NE(values, std::nullopt);
			EXPECT_TRUE(values.has_value());
			std::vector<uint32_t> strs = values.value();
			EXPECT_EQ(0, strs.size());
		}

		//Erase based on keys
		{
			auto isErased1 = dsVectors.EraseValues(1);
			EXPECT_TRUE(isErased1);
			auto isErases2 = dsVectors.EraseValues(2);
			EXPECT_TRUE(isErases2);
			auto isErases3 = dsVectors.EraseValues(3);
			EXPECT_TRUE(isErases3);
		}

		//Key 1
		{
			auto values = dsVectors.GetValue(1);
			EXPECT_EQ(values, std::nullopt);
			EXPECT_FALSE(values.has_value());
		}

		//Key 2
		{
			auto values = dsVectors.GetValue(2);
			EXPECT_EQ(values, std::nullopt);
			EXPECT_FALSE(values.has_value());
		}

		//Key 3
		{
			auto values = dsVectors.GetValue(3);
			EXPECT_EQ(values, std::nullopt);
			EXPECT_FALSE(values.has_value());
		}
	}
}

TEST_F(DataStoreContainerTests, DataStoreContainerScalarAddGetValueTests)
{
	{
		DataStoreContainerScalars<uint32_t, std::string> dsScalars;
		dsScalars.AddValue(1, "ONE");
		dsScalars.AddValue(2, "TWO");
		dsScalars.AddValue(3, "THREE");

		{
			auto val = dsScalars.GetValue(1);
			EXPECT_NE(val, std::nullopt);
			EXPECT_EQ(val, "ONE");
		}

		{
			auto val = dsScalars.GetValue(2);
			EXPECT_NE(val, std::nullopt);
			EXPECT_EQ(val, "TWO");
		}

		{
			auto val = dsScalars.GetValue(3);
			EXPECT_NE(val, std::nullopt);
			EXPECT_EQ(val, "THREE");
		}
	}
}

TEST_F(DataStoreContainerTests, DataStoreContainerScalarAddGetValuesTests)
{
	{
		DataStoreContainerScalars<uint32_t, std::string> dsScalars;
		dsScalars.AddValue(1, "ONE");
		dsScalars.AddValue(2, "TWO");
		dsScalars.AddValue(3, "THREE");

		auto values = dsScalars.GetValues();
		{
			auto isFound = values.find(1);
			EXPECT_NE(isFound, values.end());
			EXPECT_EQ(isFound->first, 1);
			EXPECT_EQ(isFound->second, "ONE");
		}
		{
			auto isFound = values.find(2);
			EXPECT_NE(isFound, values.end());
			EXPECT_EQ(isFound->first, 2);
			EXPECT_EQ(isFound->second, "TWO");
		}
		{
			auto isFound = values.find(3);
			EXPECT_NE(isFound, values.end());
			EXPECT_EQ(isFound->first, 3);
			EXPECT_EQ(isFound->second, "THREE");
		}
	}

	{
		DataStoreContainerScalars<uint32_t, uint32_t> dsScalars;
		dsScalars.AddValue(1, 1);
		dsScalars.AddValue(2, 1);
		dsScalars.AddValue(3, 1);

		auto values = dsScalars.GetValues();
		{
			auto isFound = values.find(1);
			EXPECT_NE(isFound, values.end());
			EXPECT_EQ(isFound->first, 1);
			EXPECT_EQ(isFound->second, 1);
		}
		{
			auto isFound = values.find(2);
			EXPECT_NE(isFound, values.end());
			EXPECT_EQ(isFound->first, 2);
			EXPECT_EQ(isFound->second, 1);
		}
		{
			auto isFound = values.find(3);
			EXPECT_NE(isFound, values.end());
			EXPECT_EQ(isFound->first, 3);
			EXPECT_EQ(isFound->second, 1);
		}
	}
}

TEST_F(DataStoreContainerTests, DataStoreContainerScalarDeleteValueTests)
{
	{
		DataStoreContainerScalars<uint32_t, std::string> dsScalars;
		dsScalars.AddValue(1, "ONE");
		dsScalars.AddValue(2, "TWO");
		dsScalars.AddValue(3, "THREE");

		{
			auto size = dsScalars.GetSize();
			EXPECT_EQ(3, size);
		}

		{
			auto isErased = dsScalars.EraseValue(1);
			EXPECT_TRUE(isErased);
		}

		{
			auto isErased = dsScalars.EraseValue(2);
			EXPECT_TRUE(isErased);
		}

		{
			auto isErased = dsScalars.EraseValue(3);
			EXPECT_TRUE(isErased);
		}

		{
			auto size = dsScalars.GetSize();
			EXPECT_EQ(0, size);
		}

	}
}