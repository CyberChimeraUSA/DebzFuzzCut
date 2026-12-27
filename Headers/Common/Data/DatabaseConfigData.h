#ifndef DATABASE_CONFIG_DATA
#define DATABASE_CONFIG_DATA

#include <cstdint>
#include <string>

class DatabaseConfigData
{
public:
	bool m_bDropOnRestart = false;
	std::string m_strDatabasePath = "EngineDatabase.db";
	uint32_t m_u32RunId = 0;
	uint32_t m_u32MaxTxns = 100; //TODO: Parse in cfg
	uint32_t m_u32MaxTxnQueueWait = 2000; //TODO: Parse in cfg
	uint32_t m_u32MaxMsgQueueWait = 100; //TODO: Parse in cfg
};

#endif // !DATABASE_CONFIG_DATA
