#ifndef LOG_CONFIG_DATA
#define LOG_CONFIG_DATA

#include <cstdint>
#include <string>

class LogConfigData
{
public:
	std::string m_strPath = "";
	std::string m_strLogLevel = "info";
	uint32_t m_u32MaxFiles = 5;
	uint32_t m_u32MaxSize = 5;
	uint32_t m_u32FlushRate = 1;

	bool m_bClearOldLogs = false;

	enum class LOG_LEVELS
	{
		LEVEL_TRACE,
		LEVEL_DEBUG,
		LEVEL_INFO,
		LEVEL_WARN,
		LEVEL_ERROR,
		LEVEL_CRITICAL,
		LEVEL_OFF
	};

	static LOG_LEVELS LogLevelLookup(std::string& level)
	{
		if (level == "info" || level == "Info")
			return LOG_LEVELS::LEVEL_INFO;
		else if (level == "trace" || level == "Trace")
			return LOG_LEVELS::LEVEL_TRACE;
		else if (level == "debug" || level == "Debug")
			return LOG_LEVELS::LEVEL_DEBUG;
		else if (level == "warn" || level == "Warn")
			return LOG_LEVELS::LEVEL_WARN;
		else if (level == "err" || level == "Err")
			return LOG_LEVELS::LEVEL_ERROR;
		else if (level == "critical" || level == "Critical")
			return LOG_LEVELS::LEVEL_CRITICAL;
		else if (level == "off" || level == "Off")
			return LOG_LEVELS::LEVEL_OFF;
		else
			return LOG_LEVELS::LEVEL_INFO;
	}
};

#endif // !LOG_CONFIG_DATA
