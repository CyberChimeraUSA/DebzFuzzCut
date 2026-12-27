#ifndef SCHEMA_THREAD_METADATA_DATA
#define SCHEMA_THREAD_METADATA_DATA

#include <cstdint>
#include <string>
#include "SchemaBaseData.h"
class SchemaThreadMetadataData : public SchemaBaseData
{
public:

	uint64_t m_u64Id = 0;          //0
	uint32_t m_u32ResultsId = 0;   //1
	uint32_t m_u32ThreadId = 0;    //2
	uint32_t m_u32ThreadNum = 0;   //3
	uint64_t m_u64ThreadBase = 0;		 //4
	uint64_t m_u64ThreadBaseOffset = 0;  //5
	uint64_t m_u64ThreadAddr = 0;		 //6
	uint64_t m_u64ThreadAddrOffset = 0;  //7
	uint32_t m_u32BinaryId = 0;  //8
	std::vector<uint8_t> m_vecTeb; //9/10
	std::string m_strCreatedTimestamp; //11

	bool operator==(const SchemaThreadMetadataData& other) const
	{
		return (m_u64Id == other.m_u64Id) &&
			(m_u32ResultsId == other.m_u32ResultsId) &&
			(m_u32BinaryId == other.m_u32BinaryId) &&
			(m_u32ThreadId == other.m_u32ThreadId) &&
			(m_u32ThreadNum == other.m_u32ThreadNum) &&
			(m_u64ThreadBase == other.m_u64ThreadBase) &&
			(m_u64ThreadBaseOffset == other.m_u64ThreadBaseOffset) &&
			(m_u64ThreadAddr == other.m_u64ThreadAddr) &&
			(m_u64ThreadAddrOffset == other.m_u64ThreadAddrOffset) &&
			(m_vecTeb.data() == other.m_vecTeb.data());
	}
};

#endif // !SCHEMA_THREAD_METADATA_DATA
