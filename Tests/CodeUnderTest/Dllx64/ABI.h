#ifndef ABI
#define ABI

#define API __declspec(dllexport)

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

	API bool __cdecl PathManipulationSimpleEvenOddPathChangeExternal(const char* namedPipe, uint32_t num);

	API uint32_t __cdecl SayHelloWorldExternal();
	API uint32_t __cdecl EchoStringExternal(const char* echo);
	API uint32_t __cdecl MappedFileReadWriteExternalSlaveA_1KB(const char* mappedfilepath, const char* namedSemaphore, const char* expectedValues, const char* callersExpectedValues);
	API uint32_t __cdecl MappedFileReadWriteExternalSlaveW_1KB(const wchar_t* mappedfilepath, const wchar_t* namedSemaphore, const wchar_t* expectedValues, const wchar_t* callersExpectedValues);
	API uint32_t __cdecl MappedFileReadWriteExternalMasterA_1KB(const char* mappedfilepath, const char* namedMasterSemaphore, const char* namedSlaveSemaphore,
		const char* expectedValues, const char* callersExpectedValues);
	API uint32_t __cdecl MappedFileReadWriteExternalMasterW_1KB(const wchar_t* mappedfilepath, const wchar_t* namedMasterSemaphore, const wchar_t* namedSlaveSemaphore,
		const wchar_t* expectedValues, const wchar_t* callersExpectedValues);
#ifdef __cplusplus
}
#endif

#endif 
