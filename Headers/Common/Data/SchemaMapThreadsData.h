#ifndef SCHEMA_MAP_THREADS_DATA
#define SCHEMA_MAP_THREADS_DATA

#include <cstdint>
#include <string>
#include "SchemaBaseData.h"
class SchemaMapThreadsData : public SchemaBaseData
{
public:
public:
	uint64_t m_u64Id = 0;        //0
	uint32_t m_u32ResultsId = 0; //1
	uint32_t m_u32BinaryId = 0;  //2

	uint32_t m_u32ThreadId = 0;    //3
	uint32_t m_u32ThreadNum = 0;   //4
	uint64_t m_u64ThreadTraps = 0; //5

	uint64_t m_u64RipOffset = 0;   //6
	uint64_t m_u64RipHitOrder = 0; //7
	uint64_t m_u64RipTimesHit = 1; //8

	std::string m_strMnemonic; //9
	std::string m_strOpcode;  //10

	std::string m_strCreatedTimestamp; //11
	std::string m_strUpdatedTimestamp; //12
	std::string m_strMetadata; //13

	bool operator==(const SchemaMapThreadsData& other) const
	{
		return (m_u64Id == other.m_u64Id) &&
			(m_u32ResultsId == other.m_u32ResultsId) &&
			(m_u32BinaryId == other.m_u32BinaryId) &&
			(m_u32ThreadId == other.m_u32ThreadId) &&
			(m_u32ThreadNum == other.m_u32ThreadNum) &&
			(m_u64ThreadTraps == other.m_u64ThreadTraps) &&
			(m_u64RipOffset == other.m_u64RipOffset) &&
			(m_u64RipHitOrder == other.m_u64RipHitOrder) &&
			(m_u64RipTimesHit == other.m_u64RipTimesHit) &&
			(m_strOpcode == other.m_strOpcode) &&
			(m_strMnemonic == other.m_strMnemonic);
	}
};

#endif // !SCHEMA_MAP_THREADS_DATA
