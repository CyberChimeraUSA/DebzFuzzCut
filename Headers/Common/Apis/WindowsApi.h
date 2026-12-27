#include "../../Interfaces/IOperatingSystem.h"

#if defined (_WIN32) || defined(_WIN64)

class WindowsApi: public IOperatingSystem {
public:
	~WindowsApi() = default;
	std::string GetOperatingSystem() override;

	virtual std::tuple<bool, uint32_t> ContinueDebugEventWrapper(uint32_t pid, uint32_t tid, uint32_t status) override;
	virtual std::tuple<bool, uint32_t> CloseHandleWrapper(HANDLE handle) override;

	virtual std::tuple<bool, uint32_t> CreateProcessWrapper(std::string& path,
		std::string& args,
		std::string& cmdLine,
		unsigned long& flags,
		SECURITY_ATTRIBUTES& winSecAttr,
		STARTUPINFOA& startupInfoA,
		PROCESS_INFORMATION& winCreateProcInfo) override;

	virtual std::tuple<bool, uint32_t> EnumProcessModulesWrapper(HANDLE hProcess, HMODULE* lphModule, DWORD cb, LPDWORD lpcbNeeded) override;
	
	virtual std::tuple<uint32_t, uint32_t> GetModuleFileNameWrapper(HANDLE hProcess, HMODULE hModule, LPSTR lpFilename, DWORD nSize) override;

	virtual std::tuple<bool, uint32_t> GetModuleInformationWrapper(HANDLE hProcess, HMODULE hModule, LPMODULEINFO lpmodinfo, DWORD cb) override;

	virtual std::tuple<bool, uint32_t> GetThreadContextWrapper(HANDLE handle, CONTEXT& ctx) override;

	virtual std::tuple<HANDLE, uint32_t> OpenProcessHandleWrapper(uint32_t access, bool inherit, uint32_t procId) override;
	
	virtual std::tuple<HANDLE, uint32_t> OpenThreadHandleWrapper(uint32_t access, bool inherit, uint32_t threadId) override;

	virtual std::tuple<PEB, void*, uint32_t> ReadPebViaNtQueryWrapper(HANDLE hProcess) override;

	virtual std::tuple<PEB, void*, uint32_t> ReadPebViaRdiRegister(HANDLE hProcess, CONTEXT ctx) override;

	virtual std::tuple<bool, uint32_t> ReadProcessMemoryWrapper(HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesRead) override;

	virtual std::tuple<bool, uint32_t> SetThreadContextWrapper(HANDLE handle, CONTEXT& ctx) override;

	virtual std::tuple<bool, uint32_t> WaitForDebugEventWrapper(DEBUG_EVENT& event, uint32_t flags) override;

	virtual std::tuple<bool, uint32_t> WriteProcessMemoryWrapper(HANDLE hProcess, LPVOID lpBaseAddress, LPCVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesWritten) override;

	virtual std::tuple<bool, uint32_t> TerminateProcessWrapper(HANDLE handle, uint32_t code) override;

};
#endif