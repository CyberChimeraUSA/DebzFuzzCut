#ifndef SCHEMA_BINARIES_DATA
#define SCHEMA_BINARIES_DATA

#include <cstdint>
#include <string>
#include "SchemaBaseData.h"
class SchemaBinariesData : public SchemaBaseData
{
public:
	uint32_t m_u32BinaryId = 0;   //0
	uint32_t m_u32ResultsId = 0;  //1
	std::string m_strBinaryPath;  //2
	uint32_t m_u32BinarySize = 0; //3
	uint64_t m_u64BinaryBase = 0; //4
	uint64_t m_u64BinaryEntryPoint = 0; //5
	std::string m_strMetadata;  //6

	bool operator==(const SchemaBinariesData& other) const
	{
		return (m_u32BinaryId == other.m_u32BinaryId) &&
			(m_u32ResultsId == other.m_u32ResultsId) &&
			(m_strBinaryPath == other.m_strBinaryPath) &&
			(m_u32BinarySize == other.m_u32BinarySize) &&
			(m_u64BinaryBase == other.m_u64BinaryBase) &&
			(m_strMetadata == other.m_strMetadata) &&
			(m_u64BinaryEntryPoint == other.m_u64BinaryEntryPoint);
	}
};

#endif // !SCHEMA_BINARIES_DATA
