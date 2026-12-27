#ifndef INPUT_FILE_HELPERS
#define INPUT_FILE_HELPERS

#include <fstream>
#include <vector>

//-------------------------------------------
/// <summary>
/// Header-Only input file helper
/// </summary>
//-------------------------------------------
class InputFileHelper
{
public:

    //-------------------------------------------
    /// <summary>
    /// Opens stream as binary
    /// </summary>
    /// <param name="filePath"></param>
    /// <returns></returns>
    //-------------------------------------------
    std::ifstream OpenStreamAsBinary(std::string filePath)
    {
        return std::ifstream(filePath, std::ios::binary);
    }

    //-------------------------------------------
    /// <summary>
    /// Closes stream
    /// </summary>
    /// <param name="stream"></param>
    /// <returns></returns>
    //-------------------------------------------
    bool CloseStream(std::ifstream& stream)
    {
        if (stream.is_open())
        {
            stream.close();
        }
        else
        {
            return false;
        }

        if (stream.is_open())
        {
            return false;
        }
        else
        {
            return true;
        }
    }

    //-------------------------------------------
    /// <summary>
    /// Reads 'n' bytes from offset
    /// </summary>
    /// <typeparam name="T"></typeparam>
    /// <param name="stream"></param>
    /// <param name="offset"></param>
    /// <param name="count"></param>
    /// <returns></returns>
    //-------------------------------------------
    template <typename T>
    std::vector<T> ReadBytes(std::ifstream& stream, size_t offset, size_t count) 
    {
        std::vector<T> buffer(count);
        stream.seekg(offset);
        stream.read(reinterpret_cast<char*>(buffer.data()), count * sizeof(T));
        if (!stream) {
            buffer.resize(stream.gcount() / sizeof(T));
        }
        return buffer;
    }

    //-------------------------------------------
    /// <summary>
    /// Reads sizeof(T) from offset
    /// </summary>
    /// <typeparam name="T"></typeparam>
    /// <param name="stream"></param>
    /// <param name="offset"></param>
    /// <returns></returns>
    //-------------------------------------------
    template <typename T>
    T ReadStruct(std::ifstream& stream, size_t offset) 
    {
        T value{};
        stream.seekg(offset);
        stream.read(reinterpret_cast<char*>(&value), sizeof(T));
        return value;
    }

    //-------------------------------------------
    /// <summary>
    /// Reads sizeof(T) * count from offset
    /// </summary>
    /// <typeparam name="T"></typeparam>
    /// <param name="stream"></param>
    /// <param name="offset"></param>
    /// <param name="count"></param>
    /// <returns></returns>
    //-------------------------------------------
    template <typename T>
    std::vector<T> ReadArray(std::ifstream& stream, size_t offset, size_t count) 
    {
        std::vector<T> buffer(count);
        stream.seekg(offset);
        stream.read(reinterpret_cast<char*>(buffer.data()), count * sizeof(T));
        return buffer;
    }

    //-------------------------------------------
    /// <summary>
    /// Reads fixed size offset
    /// </summary>
    /// <typeparam name="T"></typeparam>
    /// <param name="stream"></param>
    /// <param name="offset"></param>
    /// <param name="count"></param>
    /// <returns></returns>
    //-------------------------------------------
    template <typename T>
    T ReadDynamicStruct(std::ifstream& stream, size_t offset, size_t count)
    {
        T value{};
        stream.seekg(offset);
        stream.read(reinterpret_cast<char*>(&value), count);
        return value;
    }

protected:

private:
};

#endif