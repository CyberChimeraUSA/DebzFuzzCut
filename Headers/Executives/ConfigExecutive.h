#ifndef EXEC_CONFIG
#define EXEC_CONFIG

#include <string>
#include <fstream>
#include <format>
#include <filesystem>
#include <mutex>

#include "../Common/Data/ExecutiveOperatorConfig.h"

class ConfigExecutive
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------
	std::string m_strSystemConfigPath;
	std::string m_strConfigPath;
	
	//---------------------------------
	// Private Functions
	//---------------------------------
	void ParseSystemConfig(std::string& systemConfigPath);
	void ParseConfig(std::string& configPath);

public:

	//---------------------------------
	// Special Functions
	//---------------------------------
	ConfigExecutive(std::string& configPath, std::string& systemConfigPath);

	//---------------------------------
	// Public Functions
	//---------------------------------
	void ValidateAllSettings();
	void ValidateConfigSettings();
	void ValidateConfigSettings(std::vector<ExecutiveOperatorConfig>& operatorSettings);
	void ValidateSystemSettings();

	void ConfigureLogs();

	std::string ExpectedConfigOperationType();
	std::string ExpectedConfigOperationType(std::vector<ExecutiveOperatorConfig>& operatorSettings);
};

#endif