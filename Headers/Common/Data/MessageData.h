#ifndef MESSAGE_DATA
#define MESSAGE_DATA

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include <unordered_map>


class MessageData
{
public:
	enum class MESSAGE_TYPE { NONE, DATA, CMD, ERR };
	MESSAGE_TYPE m_enumMessageType = MESSAGE_TYPE::NONE;

	enum class MESSAGE_TYPE_DATA { NONE, U32, U64, BYTES, STR, MAP };
	MESSAGE_TYPE_DATA m_enumMessageTypeData = MESSAGE_TYPE_DATA::NONE;

	enum class MESSAGE_TYPE_ERR { NONE, MINOR, SEVERE, CRITICAL };
	MESSAGE_TYPE_ERR m_enumMessageTypeErr = MESSAGE_TYPE_ERR::NONE;

	std::string m_strMessageCmd = "";

	uint32_t m_u32MessageData = 0;
	uint64_t m_u64MessageData = 0;
	std::vector<uint8_t> m_vecBytesMessageData;
	std::string m_strMessageData = "";
	std::unordered_map<std::string, std::string> m_mapMessageData;

	std::string m_strOptionalMessage = "";
};

#endif