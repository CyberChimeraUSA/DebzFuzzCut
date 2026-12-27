#ifndef SHARED_MEMORY_TESTS
#define SHARED_MEMORY_TESTS

#include <cstdint>
#include <string>

class SharedMemory
{
public:
	SharedMemory();
	~SharedMemory();
	uint32_t SharedFileMapReadWriteSlaveA_1KB(std::string mappedfilepath, std::string namedSem, std::string expectedValues, std::string calllersExpectedValues);
	uint32_t SharedFileMapReadWriteSlaveW_1KB(std::wstring mappedfilepath, std::wstring namedSem, std::wstring expectedValues, std::wstring calllersExpectedValues);
	uint32_t SharedFileMapReadWriteMasterA_1KB(std::string mappedfilepath, std::string namedMasterSem, std::string namedSlaveSem,
		std::string expectedValues, std::string calllersExpectedValues);
	uint32_t SharedFileMapReadWriteMasterW_1KB(std::wstring mappedfilepath, std::wstring namedMasterSem, std::wstring namedSlaveSem,
		std::wstring expectedValues, std::wstring calllersExpectedValues);
private:
	const size_t m_bufferSize1KB = 1024;

};
#endif // !SHARED_MEMORY_TESTS



