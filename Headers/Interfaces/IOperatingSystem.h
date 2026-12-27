#ifndef IOPERATINGSYSTEM
#define IOPERATINGSYSTEM


#include <stop_token>
#include <thread>
#include <unordered_map>
#include <map>
#include <string>

#if defined (_WIN32) || defined(_WIN64)
#include "Windows.h"
#include "Psapi.h"
#include "tlhelp32.h"
#include "processthreadsapi.h"
#include "winternl.h"

#elif defined(__linux__)

#endif

class IOperatingSystem
{
public:
	virtual ~IOperatingSystem() = default;
	virtual std::string GetOperatingSystem() = 0;

#if defined (_WIN32) || defined(_WIN64)

	virtual std::tuple<bool, uint32_t> ContinueDebugEventWrapper(uint32_t pid, uint32_t tid, uint32_t status) = 0;

	virtual std::tuple<bool, uint32_t> CloseHandleWrapper(HANDLE handle) = 0;

	virtual std::tuple<bool,uint32_t> CreateProcessWrapper(std::string& path,
		std::string& args,
		std::string& cmdLine,
		unsigned long& flags,
		SECURITY_ATTRIBUTES& winSecAttr,
		STARTUPINFOA& startupInfoA,
		PROCESS_INFORMATION& winCreateProcInfo) = 0;

	virtual std::tuple<bool, uint32_t> EnumProcessModulesWrapper(HANDLE hProcess, HMODULE* lphModule, DWORD cb, LPDWORD lpcbNeeded) = 0;

	virtual std::tuple<uint32_t, uint32_t> GetModuleFileNameWrapper(HANDLE hProcess, HMODULE hModule, LPSTR lpFilename, DWORD nSize) = 0;

	virtual std::tuple<bool, uint32_t> GetModuleInformationWrapper(HANDLE hProcess, HMODULE hModule, LPMODULEINFO lpmodinfo, DWORD cb) = 0;

	virtual std::tuple<bool, uint32_t> GetThreadContextWrapper(HANDLE handle, CONTEXT& ctx) = 0;

	virtual std::tuple<HANDLE, uint32_t> OpenProcessHandleWrapper(uint32_t access, bool inherit, uint32_t procId) = 0;

	virtual std::tuple<HANDLE, uint32_t> OpenThreadHandleWrapper(uint32_t access, bool inherit, uint32_t threadId) = 0;

	virtual std::tuple<PEB,void*, uint32_t> ReadPebViaNtQueryWrapper(HANDLE hProcess) = 0;

	virtual std::tuple<PEB,void*, uint32_t> ReadPebViaRdiRegister(HANDLE hProcess, CONTEXT ctx) = 0;

	virtual std::tuple<bool, uint32_t> ReadProcessMemoryWrapper(HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesRead) = 0;

	virtual std::tuple<bool, uint32_t> SetThreadContextWrapper(HANDLE handle, CONTEXT& ctx) = 0;

	virtual std::tuple<bool, uint32_t> WaitForDebugEventWrapper(DEBUG_EVENT& event, uint32_t flags) = 0;

	virtual std::tuple<bool, uint32_t> WriteProcessMemoryWrapper(HANDLE hProcess, LPVOID lpBaseAddress, LPCVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesWritten) = 0;

	virtual std::tuple<bool, uint32_t> TerminateProcessWrapper(HANDLE handle, uint32_t code) = 0;

#elif defined(__linux__)

#endif
};

#endif // !IOPERATINGSYSTEM


