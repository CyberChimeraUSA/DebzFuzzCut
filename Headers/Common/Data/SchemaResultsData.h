#ifndef SCHEMA_RESULTS_DATA
#define SCHEMA_RESULTS_DATA

#include <cstdint>
#include <string>
#include "SchemaBaseData.h"
class SchemaResultsData : public SchemaBaseData
{
public:
	uint32_t m_u32ResultsId = 0;
	uint32_t m_u32RunId = 0;
	uint32_t m_u32ExecutiveId = 0;
	std::string m_strExecutiveType = "";
	std::string m_strExecutable = "";
	std::string m_strExecutableArgs = "";
};

#endif // !SCHEMA_RESULTS_DATA
