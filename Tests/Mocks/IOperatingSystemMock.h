#ifndef OPERATING_SYSTEM_MOCK
#define OPERATING_SYSTEM_MOCK


#include "../../Headers/Interfaces/IOperatingSystem.h"
#include "gtest/gtest.h"
#include "gmock/gmock.h"
#if defined (_WIN32) || defined(_WIN64)

class IOperatingSystemMock : public IOperatingSystem {
public:
	MOCK_METHOD((std::string), GetOperatingSystem, (), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), ContinueDebugEventWrapper, (uint32_t pid, uint32_t tid, uint32_t status), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), CloseHandleWrapper, (HANDLE handle), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), CreateProcessWrapper, (std::string& path,
		std::string& args,
		std::string& cmdLine,
		unsigned long& flags,
		SECURITY_ATTRIBUTES& winSecAttr,
		STARTUPINFOA& startupInfoA,
		PROCESS_INFORMATION& winCreateProcInfo), (override));

	MOCK_METHOD((std::tuple<bool, uint32_t>), EnumProcessModulesWrapper, (HANDLE hProcess, HMODULE* lphModule, DWORD cb, LPDWORD lpcbNeeded), (override));
	MOCK_METHOD((std::tuple<uint32_t, uint32_t>), GetModuleFileNameWrapper, (HANDLE hProcess, HMODULE hModule, LPSTR lpFilename, DWORD nSize), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), GetModuleInformationWrapper, (HANDLE hProcess, HMODULE hModule, LPMODULEINFO lpmodinfo, DWORD cb), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), GetThreadContextWrapper, (HANDLE handle, CONTEXT& ctx), (override));
	MOCK_METHOD((std::tuple<HANDLE, uint32_t>), OpenProcessHandleWrapper, (uint32_t access, bool inherit, uint32_t procId), (override));
	MOCK_METHOD((std::tuple<HANDLE, uint32_t>), OpenThreadHandleWrapper, (uint32_t access, bool inherit, uint32_t procId), (override));
	MOCK_METHOD((std::tuple<PEB, void*, uint32_t>), ReadPebViaNtQueryWrapper, (HANDLE hProcess), (override));
	MOCK_METHOD((std::tuple<PEB, void*, uint32_t>), ReadPebViaRdiRegister, (HANDLE hProcess, CONTEXT context), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), ReadProcessMemoryWrapper, (HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesRead), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), SetThreadContextWrapper, (HANDLE handle, CONTEXT& ctx), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), WaitForDebugEventWrapper, (DEBUG_EVENT& event, uint32_t flags), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), WriteProcessMemoryWrapper, (HANDLE hProcess, LPVOID lpBaseAddress, LPCVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesWritten), (override));
	MOCK_METHOD((std::tuple<bool, uint32_t>), TerminateProcessWrapper, (HANDLE hProcess, uint32_t code), (override));

};
#endif


#endif // !OPERATING_SYSTEM_MOCK


