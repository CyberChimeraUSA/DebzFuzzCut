#ifndef RAW_MAP_THREADS_DATA
#define RAW_MAP_THREADS_DATA

#include <cstdint>
#include <string>
#include <vector>

class RawThreadData
{
public:
	uint32_t m_u32ResultsId = 0; //1
	uint32_t m_u32BinaryId = 0;  //2

	uint32_t m_u32ProcessId = 0;
	uint32_t m_u32ThreadId = 0;    //3
	uint32_t m_u32ThreadNum = 0;   //4
	uint64_t m_u64ThreadTraps = 0; //5

	uint64_t m_u64RipOffset = 0;   //6
	uint64_t m_u64RipAddress = 0;   //
	uint64_t m_u64RipHitOrder = 0; //7
	uint64_t m_u64RipTimesHit = 1; //8

	std::vector<uint8_t> m_vecBytesMessageData;
	std::vector<uint8_t> m_vecRegisters;

	std::string m_strCreatedTimestamp; //9
	std::string m_strMetadata;

	bool operator==(const RawThreadData& other) const
	{
		return (m_u32ResultsId == other.m_u32ResultsId) &&
			(m_u32BinaryId == other.m_u32BinaryId) &&
			(m_u32ProcessId == other.m_u32ProcessId) &&
			(m_u32ThreadId == other.m_u32ThreadId) &&
			(m_u32ThreadNum == other.m_u32ThreadNum) &&
			(m_u64ThreadTraps == other.m_u64ThreadTraps) &&
			(m_u64RipOffset == other.m_u64RipOffset) &&
			(m_u64RipHitOrder == other.m_u64RipHitOrder) &&
			(m_u64RipTimesHit == other.m_u64RipTimesHit);
	}
};

#endif // !RAW_MAP_THREADS_DATA
