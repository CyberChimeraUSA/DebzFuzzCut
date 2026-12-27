#ifndef EXEC_OPERATOR_CONFIG_DATA
#define EXEC_OPERATOR_CONFIG_DATA

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class ExecutiveOperatorConfig
{
public:

	class StartOptions
	{
	public:
		bool m_bClearDbgFlag = false; //Maybe Windows-Only
		bool m_bStorePeb = false; //Windows-Only
		std::string m_strParamaters = "";
	};

	class ProfileOptions
	{
	public:
		std::unordered_map<std::string, std::string> m_mapProfileOptions;
		int64_t m_i64Timespan = -1;
		std::string m_strProfileType = "";

	};

	class ManagerOptions
	{
	public:
		std::vector< ProfileOptions> m_dataProfiles;
	};

	std::string m_strExecutablePath;
	std::string m_strExecutableArgs;
	std::string m_strExecutiveNiceName;
	std::string m_strOperationype;


	StartOptions m_dataStartOptions;
	ManagerOptions m_dataManagerOptions;

};

#endif // !EXEC_OPERATOR_CONFIG_DATA
