#ifndef SCHEMA_SPINE_DATA
#define SCHEMA_SPINE_DATA

#include <cstdint>
#include <string>
#include "SchemaBaseData.h"

class SchemaSpineData : public SchemaBaseData
{
public:
	uint32_t m_u32RunId = 0;
	std::string m_strRunName = "";
	std::string m_strRunType = "";
	std::string m_strStartTime = "";
};

#endif // !SCHEMA_SPINE_DATA
