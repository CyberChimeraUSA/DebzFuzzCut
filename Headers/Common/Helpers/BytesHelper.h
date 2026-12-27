#ifndef BYTES_HELPERS
#define BYTES_HELPERS

#include <unordered_map>
#include <string>
#include <vector>
#include <cstring>
#include <stdexcept>

//-------------------------------------------
/// <summary>
/// Header-Only bytes helper
/// </summary>
//-------------------------------------------
class BytesHelper
{

private:
	template<typename T>
	static void Write(std::vector<uint8_t>& buf, const T& val)
	{
		const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&val);
		buf.insert(buf.end(), bytes, bytes + sizeof(T));
	}

	template<typename T>
	static T Read(const uint8_t* data, size_t& offset)
	{
		T val;
		std::memcpy(&val, data + offset, sizeof(T));
		offset += sizeof(T);
		return val;
	}

    static void WriteString(std::vector<uint8_t>& buf, const std::string& str)
    {
        Write<uint32_t>(buf, static_cast<uint32_t>(str.size()));
        buf.insert(buf.end(), str.begin(), str.end());
    }

    static std::string ReadString(const uint8_t* data, size_t& offset)
    {
        uint32_t len = Read<uint32_t>(data, offset);
        std::string str(reinterpret_cast<const char*>(data + offset), len);
        offset += len;
        return str;
    }
public:

    //-------------------------------------------
    /// <summary>
    /// Bytes-to-BigEndian
    /// </summary>
    /// <param name="bytes"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::tuple<uint64_t, bool> BytesToUInt64BE(const std::vector<uint8_t>& bytes)
    {
        if (bytes.size() < 8)
        {
            return std::make_tuple(0, false);
        }
        else
        {
            uint64_t val = (static_cast<uint64_t>(bytes[0]) << 56) |
                (static_cast<uint64_t>(bytes[1]) << 48) |
                (static_cast<uint64_t>(bytes[2]) << 40) |
                (static_cast<uint64_t>(bytes[3]) << 32) |
                (static_cast<uint64_t>(bytes[4]) << 24) |
                (static_cast<uint64_t>(bytes[5]) << 16) |
                (static_cast<uint64_t>(bytes[6]) << 8) |
                static_cast<uint64_t>(bytes[7]);

            return std::make_tuple(val, true);
        }
    }

    //-------------------------------------------
    /// <summary>
    /// Bytes-to-LittleEndian
    /// </summary>
    /// <param name="bytes"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::tuple<uint64_t, bool> BytesToUInt64LE(const std::vector<uint8_t>& bytes)
    {
        if (bytes.size() < 8)
        {
            return std::make_tuple(0, false);
        }
        else
        {
            uint64_t val = (static_cast<uint64_t>(bytes[7]) << 56) |
                (static_cast<uint64_t>(bytes[6]) << 48) |
                (static_cast<uint64_t>(bytes[5]) << 40) |
                (static_cast<uint64_t>(bytes[4]) << 32) |
                (static_cast<uint64_t>(bytes[3]) << 24) |
                (static_cast<uint64_t>(bytes[2]) << 16) |
                (static_cast<uint64_t>(bytes[1]) << 8) |
                static_cast<uint64_t>(bytes[0]);

            return std::make_tuple(val, true);
        }

    }

    //-------------------------------------------
    /// <summary>
    /// Bytes-to-BigEndian
    /// </summary>
    /// <param name="bytes"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::tuple<uint32_t, bool> BytesToUInt32BE(const std::vector<uint8_t>& bytes)
    {
        if (bytes.size() < 4)
        {
            return std::make_tuple(0, false);
        }
        else
        {
            uint32_t val = (static_cast<uint32_t>(bytes[0]) << 24) |
                (static_cast<uint32_t>(bytes[1]) << 16) |
                (static_cast<uint32_t>(bytes[2]) << 8) |
                static_cast<uint32_t>(bytes[3]);

            return std::make_tuple(val, true);
        }
    }

    //-------------------------------------------
    /// <summary>
    /// Bytes-to-LittleEndian
    /// </summary>
    /// <param name="bytes"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::tuple<uint32_t, bool> BytesToUInt32LE(const std::vector<uint8_t>& bytes)
    {
        if (bytes.size() < 4)
        {
            return std::make_tuple(0, false);
        }
        else
        {
            uint32_t val = (static_cast<uint32_t>(bytes[3]) << 24) |
                (static_cast<uint32_t>(bytes[2]) << 16) |
                (static_cast<uint32_t>(bytes[1]) << 8) |
                static_cast<uint32_t>(bytes[0]);

            return std::make_tuple(val, true);
        }
    }

    //-------------------------------------------
    /// <summary>
    /// Bytes-to-BigEndian
    /// </summary>
    /// <param name="bytes"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::tuple<uint16_t, bool> BytesToUInt16BE(const std::vector<uint8_t>& bytes)
    {
        if (bytes.size() < 2)
        {
            return std::make_tuple(0, false);
        }
        else
        {
            uint16_t val = (static_cast<uint16_t>(bytes[0]) << 8) |
                static_cast<uint16_t>(bytes[1]);

            return std::make_tuple(val, true);
        }
    }

    //-------------------------------------------
    /// <summary>
    /// Bytes-to-LittleEndian
    /// </summary>
    /// <param name="bytes"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::tuple<uint16_t, bool> BytesToUInt16LE(const std::vector<uint8_t>& bytes)
    {
        if (bytes.size() < 2)
        {
            return std::make_tuple(0, false);
        }
        else
        {
            uint16_t val = (static_cast<uint16_t>(bytes[1]) << 8) |
                static_cast<uint16_t>(bytes[0]);

            return std::make_tuple(val, true);
        }
    }

    //-------------------------------------------
    /// <summary>
    /// Checks if 'n' bit is set
    /// </summary>
    /// <param name="value"></param>
    /// <param name="n"></param>
    /// <returns></returns>
    //-------------------------------------------
    static bool IsBitSet(uint32_t value, unsigned n) 
    {
        return (value >> n) & 1u;
    }

//Example Usage
#if 0
	//Sending Side
	std::unordered_map<std::string, std::string> createProcessArgs;
	createProcessArgs["ExecutablePath"] = this->m_strExecutablePath;
	createProcessArgs["ExecutableArgs"] = this->m_strExecutableArgs;
	auto bytes = BytesHelper::Serialize(createProcessArgs);
	const uint8_t* data = reinterpret_cast<const uint8_t*>(bytes.data());
	std::unordered_map<std::string, std::string> txfBytes = BytesHelper::Deserialize(data, bytes.size());

	//Reviecing Side
	const uint8_t* raw = reinterpret_cast<const uint8_t*>(data->m_vecMsgData.data());
	std::unordered_map<std::string, std::string> txfBytes = BytesHelper::Deserialize(raw, data->m_vecMsgData.size());
	std::string path = "";
	std::string args = "";
	auto pathFound = txfBytes.find("ExecutablePath");
	if (txfBytes.end() != pathFound)
	{
		path = txfBytes["ExecutablePath"];
	}

	auto argsFound = txfBytes.find("ExecutableArgs");
	if (txfBytes.end() != argsFound)
	{
		args = txfBytes["ExecutableArgs"];
	}

#endif

    //-------------------------------------------
    /// <summary>
    /// Serializes a unordered_map to a byte vector
    /// </summary>
    /// <param name="map"></param>
    /// <returns></returns>
    //-------------------------------------------
    static std::vector<uint8_t> Serialize(const std::unordered_map<std::string, std::string>& map)
	{
		std::vector<uint8_t> buf;

		// Write entry count
		Write<uint32_t>(buf, static_cast<uint32_t>(map.size()));

		for (const auto& [key, value] : map)
		{
			WriteString(buf, key);
			WriteString(buf, value);
		}

		return buf;
	}

    //-------------------------------------------
	/// <summary>
	/// Deserializes a byte vector into an unordered_map
	/// </summary>
	/// <param name="data"></param>
	/// <param name="dataSize"></param>
	/// <returns></returns>
    //-------------------------------------------
	static std::unordered_map<std::string, std::string> Deserialize(const uint8_t* data, size_t dataSize)
	{
		std::unordered_map<std::string, std::string> map;
		size_t offset = 0;

		uint32_t count = Read<uint32_t>(data, offset);

		for (uint32_t i = 0; i < count; ++i)
		{
			if (offset >= dataSize)
				throw std::runtime_error("Deserialize: buffer underrun");

			std::string key = ReadString(data, offset);
			std::string value = ReadString(data, offset);
			map[key] = std::move(value);
		}

		return map;
	}

    template <typename T>
    static std::vector<uint8_t> ToBytes(const T& obj) {
        static_assert(std::is_trivially_copyable_v<T>,
            "T must be trivially copyable");
        std::vector<uint8_t> buf(sizeof(T));
        std::memcpy(buf.data(), &obj, sizeof(T));
        return buf;
    }

    template <typename T>
    static bool FromBytes(const std::vector<uint8_t>& buf, T& out) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (buf.size() != sizeof(T)) return false;
        std::memcpy(&out, buf.data(), sizeof(T));
        return true;
    }
};

#endif