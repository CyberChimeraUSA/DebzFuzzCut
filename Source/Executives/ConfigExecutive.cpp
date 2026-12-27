#include "../../Headers/Executives/ConfigExecutive.h"
#include "../../Headers/Common/Data/LogConfigData.h"
#include "../../Headers/Common/Data/DatabaseConfigData.h"
#include "../../Headers/Common/Data/ExecutiveOperatorConfig.h"
#include "../../Headers/DataStore/ConfigRegistry.h"

#include "nlohmann/json.hpp"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

using json = nlohmann::json;

//-------------------------------------------
/// <summary>
/// Constructor
/// - Parses config paths
/// </summary>
/// <param name="configPath"></param>
/// <param name="systemConfigPath"></param>
//-------------------------------------------
ConfigExecutive::ConfigExecutive(std::string& configPath, std::string& systemConfigPath)
{
	this->ParseSystemConfig(systemConfigPath);
	this->ParseConfig(configPath);
}

//-------------------------------------------
/// <summary>
/// - Configure log settings
/// </summary>
//-------------------------------------------
void ConfigExecutive::ConfigureLogs()
{
	std::vector<std::string> vTidyLogs;
	const auto& logSettings = ConfigRegistry::GetSystemLogSettings();

	auto cpyLogSettings = logSettings;

	if (cpyLogSettings.m_strPath == "")
	{
		cpyLogSettings.m_strPath = "./logs";
		vTidyLogs.push_back(std::format("Log config tidy: Blank path set to {}", cpyLogSettings.m_strPath));
	}

	//If size is 0, default to 5 (MB)
	if (cpyLogSettings.m_u32MaxSize == 0)
	{
		cpyLogSettings.m_u32MaxSize = 5;
		vTidyLogs.push_back(std::format("Log config tidy: Empty max size set to {}", cpyLogSettings.m_u32MaxSize));
	}

	//If file count is 0, default to 5 (files)
	if (cpyLogSettings.m_u32MaxFiles == 0)
	{
		cpyLogSettings.m_u32MaxFiles = 5;
		vTidyLogs.push_back(std::format("Log config tidy: Empty max files set to {}", cpyLogSettings.m_u32MaxFiles));
	}

	//If flush rate is 0, default to 1 (second)
	if (cpyLogSettings.m_u32FlushRate == 0)
	{
		cpyLogSettings.m_u32FlushRate = 1;
		vTidyLogs.push_back(std::format("Log config tidy: 0 flush rate set to {}", cpyLogSettings.m_u32FlushRate));
	}

	auto flushRate = cpyLogSettings.m_u32FlushRate;
	auto max_size = 1048576 * cpyLogSettings.m_u32MaxSize;
	auto max_files = cpyLogSettings.m_u32MaxFiles;
	auto path = std::filesystem::current_path();
	auto clearOldLogs = cpyLogSettings.m_bClearOldLogs;

	spdlog::level::level_enum logLevel;
	auto level = cpyLogSettings.LogLevelLookup(cpyLogSettings.m_strLogLevel);

	switch (level)
	{
	case LogConfigData::LOG_LEVELS::LEVEL_TRACE:
		logLevel = spdlog::level::level_enum::trace;
		break;
	case LogConfigData::LOG_LEVELS::LEVEL_DEBUG:
		logLevel = spdlog::level::level_enum::debug;
		break;
	case LogConfigData::LOG_LEVELS::LEVEL_INFO:
		logLevel = spdlog::level::level_enum::info;
		break;
	case LogConfigData::LOG_LEVELS::LEVEL_WARN:
		logLevel = spdlog::level::level_enum::warn;
		break;
	case LogConfigData::LOG_LEVELS::LEVEL_ERROR:
		logLevel = spdlog::level::level_enum::err;
		break;
	case LogConfigData::LOG_LEVELS::LEVEL_CRITICAL:
		logLevel = spdlog::level::level_enum::critical;
		break;
	case LogConfigData::LOG_LEVELS::LEVEL_OFF:
		logLevel = spdlog::level::level_enum::off;
		break;
	default:
		logLevel = spdlog::level::level_enum::info;
		break;
	}

	//Clear old logs
	if (clearOldLogs)
	{
		namespace fs = std::filesystem;

		fs::path logDir = cpyLogSettings.m_strPath;

		if (fs::exists(logDir) && fs::is_directory(logDir))
		{
			for (const auto& entry : fs::directory_iterator(logDir))
			{
				if (fs::is_regular_file(entry.status()))
				{
					fs::remove(entry);
				}
			}
		}
	}

	//auto logger = spdlog::rotating_logger_mt("EngineLog", "logs/EngineLogs.log", max_size, max_files);
	auto logger = spdlog::rotating_logger_mt("EngineLog", std::format("{}/EngineLogs.log", cpyLogSettings.m_strPath), max_size, max_files);
	logger->set_level(logLevel);
	spdlog::set_default_logger(logger);
	spdlog::flush_on(spdlog::level::level_enum::err);
	spdlog::flush_every(std::chrono::seconds(flushRate));
	spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");

	logger->info("Engine runtime directory at {}", path.string());
	logger->info("  Max File Size: " + std::to_string(max_size));
	logger->info("  Max Files: " + std::to_string(max_files));

	for (auto& tidyLog : vTidyLogs)
	{
		logger->info(tidyLog);
	}
}

//-------------------------------------------
/// <summary>
/// - Checks expected (no arg)
/// </summary>
/// <returns></returns>
//-------------------------------------------
std::string ConfigExecutive::ExpectedConfigOperationType()
{
	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();
	return ExpectedConfigOperationType(opSettings);
}

//-------------------------------------------
/// <summary>
/// - Checks expected (w/ arg)
/// </summary>
/// <param name="operatorSettings"></param>
/// <returns></returns>
//-------------------------------------------
std::string ConfigExecutive::ExpectedConfigOperationType(std::vector<ExecutiveOperatorConfig>& operatorSettings)
{
	std::string expectedOperationType;

	static const std::vector<std::string> priorityOrder = { "ATTACK", "RECON", "EXPLORE" };

	auto it = std::find_if(priorityOrder.begin(), priorityOrder.end(),
		[&](const std::string& type)
		{
			return std::any_of(operatorSettings.begin(), operatorSettings.end(),
				[&](const ExecutiveOperatorConfig& s) { return s.m_strOperationype == type; });
		});

	if (it == priorityOrder.end())
		throw std::runtime_error("Settings validation failed, invalid or empty operation type");

	expectedOperationType = *it;

	return expectedOperationType;
}

//-------------------------------------------
/// <summary>
/// - Parse application config file
/// </summary>
/// <param name="configPath"></param>
//-------------------------------------------
void ConfigExecutive::ParseConfig(std::string& configPath)
{
	std::ifstream stream = std::ifstream(configPath, std::ios::binary);
	if (!stream)
	{
		throw std::runtime_error(std::format("Failed to open file: {}", configPath));
	}

	json jObject;
	stream >> jObject;

	//Close strean
	stream.close();

	std::string operationType;

	if (jObject.contains("operations"))
	{
		auto& operationsBlock = jObject["operations"];

		if (operationsBlock.contains("type"))
		{
			operationType = operationsBlock["type"].get<std::string>();
		}
	}

	if (jObject.contains("executives"))
	{
		//"executives" array
		auto& executives = jObject["executives"];

		if (executives.is_array())
		{
			//Iterate over each "executive"
			for (const auto& executive : executives)
			{
				ExecutiveOperatorConfig cfg;

				if (!executive.contains("executive"))
					throw std::runtime_error(std::format("Invalid Settings: executive settings not found: {}", configPath));


				//"executive" block
				auto& execBlock = executive["executive"];

				//ExecutablePath
				if (execBlock.contains("executablePath"))
				{
					auto path = execBlock["executablePath"].get<std::string>();

					if (!std::filesystem::exists(path))
						throw std::runtime_error(std::format("Invalid Settings: path to executable not found: {}", configPath));
					else
						cfg.m_strExecutablePath = path;
				}
				else
				{
					throw std::runtime_error(std::format("Invalid Settings: missing executable path field: {}", configPath));
				}

				//ExecutableCliArgs
				if (execBlock.contains("executableCliArgs"))
				{
					auto cliArgs = execBlock["executableCliArgs"].get<std::string>();
					cfg.m_strExecutableArgs = cliArgs;
				}

				//ExecutiveName
				if (execBlock.contains("executiveName"))
				{
					auto niceName = execBlock["executiveName"].get<std::string>();
					cfg.m_strExecutiveNiceName = niceName;
				}

				//OperationType
				cfg.m_strOperationype = operationType;

				//StartOptions
				if (execBlock.contains("startOptions"))
				{
					//"startOptions" block
					auto& startOptionsBlock = execBlock["startOptions"];

					if (startOptionsBlock.contains("startParamaters"))
					{
						cfg.m_dataStartOptions.m_strParamaters = startOptionsBlock["startParamaters"].get<std::string>();;
					}

					if (startOptionsBlock.contains("clearDbgFlag"))
					{
						cfg.m_dataStartOptions.m_bClearDbgFlag = startOptionsBlock["clearDbgFlag"].get<bool>();
					}

					if (startOptionsBlock.contains("storePeb"))
					{
						cfg.m_dataStartOptions.m_bStorePeb = startOptionsBlock["storePeb"].get<bool>();
					}
				}

				if (execBlock.contains("managers"))
				{
					//"managers" block
					auto& managersBlock = execBlock["managers"];

					if (managersBlock.is_array())
					{
						for (const auto& manager : managersBlock)
						{
							if (manager.contains("profile"))
							{
								auto& profileBlock = manager["profile"];

								ExecutiveOperatorConfig::ProfileOptions profileOptions;

								if (profileBlock.contains("timespan"))
								{
									profileOptions.m_i64Timespan = profileBlock["timespan"].get<int64_t>();
								}

								if (profileBlock.contains("type"))
								{
									profileOptions.m_strProfileType = profileBlock["type"].get<std::string>();;
								}

								if (profileBlock.contains("threadValues"))
								{
									auto& threadValuesBlock = profileBlock["threadValues"];

									for (const auto& [key, value] : threadValuesBlock.items())
									{
										profileOptions.m_mapProfileOptions[key] = value;
									}
								}

								if (profileBlock.contains("fuzzValues"))
								{
									auto& fuzzValuesValuesBlock = profileBlock["fuzzValues"];

									for (const auto& [key, value] : fuzzValuesValuesBlock.items())
									{
										profileOptions.m_mapProfileOptions[key] = value;
									}
								}

								cfg.m_dataManagerOptions.m_dataProfiles.push_back(profileOptions);
							}

						}
					}
				}

				ConfigRegistry::RegisterExecutiveOperatorSettings(cfg);
			}
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Parse system config file
/// </summary>
/// <param name="systemConfigPath"></param>
//-------------------------------------------
void ConfigExecutive::ParseSystemConfig(std::string& systemConfigPath)
{
	//Checks path
	std::ifstream stream = std::ifstream(systemConfigPath, std::ios::binary);
	if (!stream)
	{
		throw std::runtime_error(std::format("Failed to open file: {}", systemConfigPath));
	}

	//Reads in stream
	json jObject;
	stream >> jObject;

	//Close strean
	stream.close();

	//Parse logs
	{
		//Allocate defaults
		auto logConfigData = LogConfigData();

		//Read Logs section
		if (jObject.contains("logs"))
		{
			auto& logBlock = jObject["logs"];

			if (logBlock.contains("logDirectory"))
				logConfigData.m_strPath = logBlock["logDirectory"];

			if (logBlock.contains("maxFiles"))
				logConfigData.m_u32MaxFiles = logBlock["maxFiles"];

			if (logBlock.contains("maxFileSizeMB"))
				logConfigData.m_u32MaxSize = logBlock["maxFileSizeMB"];

			if (logBlock.contains("clearOldLogs"))
				logConfigData.m_bClearOldLogs = logBlock["clearOldLogs"].get<bool>();

			if (logBlock.contains("flushRate"))
				logConfigData.m_u32FlushRate = logBlock["flushRate"];

			if (logBlock.contains("logLevel"))
				logConfigData.m_strLogLevel = logBlock["logLevel"];
		}

		ConfigRegistry::RegisterSystemLogSettings(logConfigData);
	}

	//Parse database
	{
		//Allocate defaults
		auto databaseConfigData = DatabaseConfigData();

		//Read Database section
		if (jObject.contains("database"))
		{
			auto& databaseBlock = jObject["database"];

			if (databaseBlock.contains("databasePath"))
				databaseConfigData.m_strDatabasePath = databaseBlock["databasePath"];

			if (databaseBlock.contains("dropOnRestart"))
				databaseConfigData.m_bDropOnRestart = databaseBlock["dropOnRestart"].get<bool>();

			if (databaseBlock.contains("runId"))
				databaseConfigData.m_u32RunId = databaseBlock["runId"];
		}

		ConfigRegistry::RegisterSystemDatabaseSettings(databaseConfigData);
	}
}

//-------------------------------------------
/// <summary>
/// - Validata all settings
/// </summary>
//-------------------------------------------
void ConfigExecutive::ValidateAllSettings()
{
	ValidateSystemSettings();
	ValidateConfigSettings();
}

//-------------------------------------------
/// <summary>
/// - Validate config settings (no arg)
/// </summary>
//-------------------------------------------
void ConfigExecutive::ValidateConfigSettings()
{
	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();
	ValidateConfigSettings(opSettings);
}

//-------------------------------------------
/// <summary>
/// - Validate config settings (w/ arg)
/// </summary>
/// <param name="operatorSettings"></param>
//-------------------------------------------
void ConfigExecutive::ValidateConfigSettings(std::vector<ExecutiveOperatorConfig>& operatorSettings)
{
	std::string expectedOperationType = ExpectedConfigOperationType(operatorSettings);

	//Check profiles
	for (auto& operatorSetting : operatorSettings)
	{
		for (auto& profile : operatorSetting.m_dataManagerOptions.m_dataProfiles)
		{
			if (profile.m_strProfileType.find(expectedOperationType) == std::string::npos)
			{
				throw std::runtime_error(std::format("Settings validation failed, profile {} does not match operation {}", profile.m_strProfileType, expectedOperationType));
			}
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Validate system settings
/// </summary>
//-------------------------------------------
void ConfigExecutive::ValidateSystemSettings()
{
	auto& dbSettings = ConfigRegistry::GetSystemDatabaseSettings();
	auto& logSettings = ConfigRegistry::GetSystemLogSettings();
}
