#include "ABI.h"
#include "HelloWorld.h"
#include "SharedMemory.h"
#include "PathManipulation.h"

uint32_t __cdecl SayHelloWorldInternal()
{
	HelloWorld helloworld;
	return helloworld.SayHelloWorld();
}

uint32_t __cdecl EchoStringInternal(std::string echo)
{
	HelloWorld helloworld;
	return helloworld.EchoString(echo);
}

uint32_t __cdecl MappedFileReadWriteInternalSlaveA_1KB(std::string mappedfilepath, std::string namedSem, std::string expectedValues, std::string callersExpectedResp)
{
	SharedMemory sharedMem;
	return sharedMem.SharedFileMapReadWriteSlaveA_1KB(mappedfilepath, namedSem, expectedValues, callersExpectedResp);
}

uint32_t __cdecl MappedFileReadWriteInternalSlaveW_1KB(std::wstring mappedfilepath, std::wstring namedSem, std::wstring expectedValues, std::wstring callersExpectedResp)
{
	SharedMemory sharedMem;
	return sharedMem.SharedFileMapReadWriteSlaveW_1KB(mappedfilepath, namedSem, expectedValues, callersExpectedResp);
}

uint32_t __cdecl MappedFileReadWriteInternalMasterA_1KB(std::string mappedfilepath, std::string namedMasterSem, std::string namedSlaveSem,
	std::string expectedValues, std::string callersExpectedResp)
{
	SharedMemory sharedMem;
	return sharedMem.SharedFileMapReadWriteMasterA_1KB(mappedfilepath, namedMasterSem, namedSlaveSem, expectedValues, callersExpectedResp);
}

uint32_t __cdecl MappedFileReadWriteInternalMasterW_1KB(std::wstring mappedfilepath, std::wstring namedMasterSem, std::wstring namedSlaveSem,
	std::wstring expectedValues, std::wstring callersExpectedResp)
{
	SharedMemory sharedMem;
	return sharedMem.SharedFileMapReadWriteMasterW_1KB(mappedfilepath, namedMasterSem, namedSlaveSem, expectedValues, callersExpectedResp);
}

bool __cdecl PathManipulationSimpleEvenOddPathChangeInternal(std::string namedPipe, uint32_t num)
{
	PathManipulation pathManipulation;
	return pathManipulation.SimpleEvenOddPathChange(namedPipe, num);
}

extern "C" {

	uint32_t __cdecl SayHelloWorldExternal()
	{
		return SayHelloWorldInternal();
	}

	uint32_t __cdecl EchoStringExternal(const char* echo)
	{
		return EchoStringInternal(echo);
	}

	uint32_t __cdecl MappedFileReadWriteExternalSlaveA_1KB(const char* mappedfilepath, const char* namedSemaphore, const char* expectedValues, const char* callersExpectedResp)
	{
		return MappedFileReadWriteInternalSlaveA_1KB(mappedfilepath, namedSemaphore, expectedValues, callersExpectedResp);
	}

	uint32_t __cdecl MappedFileReadWriteExternalSlaveW_1KB(const wchar_t* mappedfilepath, const wchar_t* namedSemaphore, const wchar_t* expectedValues, const wchar_t* callersExpectedResp)
	{
		return MappedFileReadWriteInternalSlaveW_1KB(mappedfilepath, namedSemaphore, expectedValues, callersExpectedResp);
	}

	uint32_t __cdecl MappedFileReadWriteExternalMasterA_1KB(const char* mappedfilepath, const char* namedMasterSemaphore, const char* namedSlaveSemaphore,
		const char* expectedValues, const char* callersExpectedResp)
	{
		return MappedFileReadWriteInternalMasterA_1KB(mappedfilepath, namedMasterSemaphore, namedSlaveSemaphore, expectedValues, callersExpectedResp);
	}

	uint32_t __cdecl MappedFileReadWriteExternalMasterW_1KB(const wchar_t* mappedfilepath, const wchar_t* namedMasterSemaphore, const wchar_t* namedSlaveSemaphore,
		const wchar_t* expectedValues, const wchar_t* callersExpectedResp)
	{
		return MappedFileReadWriteInternalMasterW_1KB(mappedfilepath, namedMasterSemaphore, namedSlaveSemaphore, expectedValues, callersExpectedResp);
	}

	bool __cdecl PathManipulationSimpleEvenOddPathChangeExternal(const char* namedPipe, uint32_t num)
	{
		return PathManipulationSimpleEvenOddPathChangeInternal(namedPipe, num);
	}

}