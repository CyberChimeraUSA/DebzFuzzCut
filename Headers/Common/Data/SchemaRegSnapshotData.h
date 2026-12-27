#ifndef SCHEMA_REG_SNAPSHOT_DATA
#define SCHEMA_REG_SNAPSHOT_DATA

#include <cstdint>
#include <string>
#include "SchemaBaseData.h"

class SchemaRegSnapshotData : public SchemaBaseData
{
public:
public:
	uint64_t m_u64Id = 0;        //0
	uint32_t m_u32ResultsId = 0; //1
	uint32_t m_u32BinaryId = 0;  //2

	uint32_t m_u32ThreadNum = 0;   //3
	uint64_t m_u64RipOffset = 0;   //4

	std::vector<uint8_t> m_vecRegisters; //5/6

	std::string m_strMnemonic; //7
	std::string m_strOpcode;  //8

	std::string m_strCreatedTimestamp; //9

	bool operator==(const SchemaRegSnapshotData& other) const
	{
		return (m_u64Id == other.m_u64Id) &&
			(m_u32ResultsId == other.m_u32ResultsId) &&
			(m_u32BinaryId == other.m_u32BinaryId) &&
			(m_u32ThreadNum == other.m_u32ThreadNum) &&
			(m_u64RipOffset == other.m_u64RipOffset) &&
			(m_vecRegisters.data() == other.m_vecRegisters.data()) &&
			(m_strOpcode == other.m_strOpcode) &&
			(m_strMnemonic == other.m_strMnemonic);
	}
};

#endif // !SCHEMA_REG_SNAPSHOT_DATA
