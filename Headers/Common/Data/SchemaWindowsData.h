#ifndef SCHEMA_WINDOWS_DATA
#define SCHEMA_WINDOWS_DATA

#include <cstdint>
#include <string>
#include <vector>
#include "SchemaBaseData.h"

class SchemaWindowsData : public SchemaBaseData
{
public:
	uint64_t m_u64Id = 0;        //0
	uint32_t m_u32ResultsId = 0; //1
	std::vector<uint8_t> m_vecData;
	uint64_t m_u64Address;
	std::string m_strDataStructName;
	std::string m_strCreatedTimestamp; //9

	bool operator==(const SchemaWindowsData& other) const
	{
		return (m_u64Id == other.m_u64Id) &&
			(m_u32ResultsId == other.m_u32ResultsId) &&
			(m_vecData.data() == other.m_vecData.data()) &&
			(m_u64Address == m_u64Address) &&
			(m_strDataStructName == other.m_strDataStructName);
	}
};

#endif // !SCHEMA_WINDOWS_DATA
