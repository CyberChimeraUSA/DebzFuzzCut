#include "../../../Headers/Common/Apis/WindowsApi.h"
#include <stdexcept>

#if defined (_WIN32) || defined(_WIN64)

#pragma comment(lib, "ntdll.lib")

std::string WindowsApi::GetOperatingSystem() {
	return "Windows";
}

std::tuple<bool, uint32_t> WindowsApi::ContinueDebugEventWrapper(uint32_t pid, uint32_t tid, uint32_t status)
{
	auto isContinued = ContinueDebugEvent(pid, tid, status);
	if (!isContinued)
	{
		return std::make_tuple(isContinued, GetLastError());
	}
	return std::make_tuple(isContinued, 0);
}

std::tuple<bool, uint32_t> WindowsApi::CloseHandleWrapper(HANDLE handle)
{
	auto isClosed = CloseHandle(handle);
	if (!isClosed)
	{
		return std::make_tuple(isClosed, GetLastError());
	}
	return std::make_tuple(isClosed, 0);
}

std::tuple<bool, uint32_t> WindowsApi::CreateProcessWrapper(
	std::string& path,
	std::string& args,
	std::string& cmdLine,
	unsigned long& flags,
	SECURITY_ATTRIBUTES& winSecAttr,
	STARTUPINFOA& startupInfoA,
	PROCESS_INFORMATION& winCreateProcInfo)
{
	auto wasCreated = CreateProcessA(
		path.c_str(),
		const_cast<char*>(cmdLine.c_str()),
		&winSecAttr,
		&winSecAttr,
		true,
		flags,
		nullptr,
		nullptr,
		&startupInfoA,
		&winCreateProcInfo);

	if (!wasCreated)
	{
		return std::make_tuple(wasCreated, GetLastError());
	}

	if (!std::get<0>(CloseHandleWrapper(winCreateProcInfo.hProcess)))
	{
		throw std::runtime_error("Failed to close process handle");
	}

	if (!std::get<0>(CloseHandleWrapper(winCreateProcInfo.hThread)))
	{
		throw std::runtime_error("Failed to close thread handle");
	}
	winCreateProcInfo.hProcess = nullptr;
	winCreateProcInfo.hThread = nullptr;

	return std::make_tuple(wasCreated, 0);
}

std::tuple<bool, uint32_t> WindowsApi::EnumProcessModulesWrapper(HANDLE hProcess, HMODULE* lphModule, DWORD cb, LPDWORD lpcbNeeded)
{
	bool isEnumerated = EnumProcessModules(hProcess, lphModule, cb, lpcbNeeded);
	if (!isEnumerated)
	{
		return std::make_tuple(isEnumerated, GetLastError());
	}

	return std::make_tuple(isEnumerated, 0);
}

std::tuple<uint32_t, uint32_t> WindowsApi::GetModuleFileNameWrapper(HANDLE hProcess, HMODULE hModule, LPSTR lpFilename, DWORD nSize)
{
	auto gotFileName = GetModuleFileNameExA(hProcess, hModule, lpFilename, nSize);
	if (!gotFileName)
	{
		return std::make_tuple(gotFileName, GetLastError());
	}

	return std::make_tuple(gotFileName, 0);
}

std::tuple<bool, uint32_t> WindowsApi::GetModuleInformationWrapper(HANDLE hProcess, HMODULE hModule, LPMODULEINFO lpmodinfo, DWORD cb)
{
	auto gotModuleInformation = GetModuleInformation(hProcess, hModule, lpmodinfo, cb);
	if (!gotModuleInformation)
	{
		return std::make_tuple(gotModuleInformation, GetLastError());
	}

	return std::make_tuple(gotModuleInformation, 0);
}

std::tuple<bool, uint32_t> WindowsApi::GetThreadContextWrapper(HANDLE handle, CONTEXT& ctx)
{
	auto hasContext = GetThreadContext(handle, &ctx);
	if (!hasContext)
	{
		return std::make_tuple(hasContext, GetLastError());
	}

	return std::make_tuple(hasContext, 0);
}

std::tuple<HANDLE, uint32_t> WindowsApi::OpenProcessHandleWrapper(uint32_t access, bool inherit, uint32_t procId)
{
	auto handle = OpenProcess(access, inherit, procId);
	if (!handle)
	{
		return std::make_tuple(handle, GetLastError());
	}

	return std::make_tuple(handle, 0);
}

std::tuple<HANDLE, uint32_t> WindowsApi::OpenThreadHandleWrapper(uint32_t access, bool inherit, uint32_t threadId)
{
	auto handle = OpenThread(access, inherit, threadId);
	if (!handle)
	{
		return std::make_tuple(handle, GetLastError());
	}

	return std::make_tuple(handle, 0);
}

std::tuple<PEB, void*, uint32_t> WindowsApi::ReadPebViaNtQueryWrapper(HANDLE hProcess)
{
	typedef NTSTATUS(NTAPI* NtQueryInformationProcess_t)(
		HANDLE tHandle,
		PROCESSINFOCLASS threadInformationClass,
		PVOID threadInformation,
		ULONG threadInformationLength,
		PULONG returnLength
		);

	PROCESS_BASIC_INFORMATION pbi = { 0 };

	NtQueryInformationProcess_t NtQueryInformationProcess =
		(NtQueryInformationProcess_t)GetProcAddress(
			GetModuleHandleA("ntdll.dll"),
			"NtQueryInformationProcess"
		);

	PEB peb{ 0 };

	if (!NtQueryInformationProcess) {
		return std::make_tuple(peb, nullptr, GetLastError());
	}

	NTSTATUS statusProcess = NtQueryInformationProcess(
		hProcess,
		ProcessBasicInformation,
		&pbi,
		sizeof(pbi),
		NULL
	);

	if (statusProcess != 0) {
		return std::make_tuple(peb, nullptr, statusProcess);
	}
	else
	{

		auto wasRead = ReadProcessMemoryWrapper(hProcess, pbi.PebBaseAddress, &peb, sizeof(PEB), nullptr);
		if (std::get<0>(wasRead))
			return std::make_tuple(peb, pbi.PebBaseAddress, 0);
		else
			return std::make_tuple(peb, pbi.PebBaseAddress, std::get<1>(wasRead));
	}
}

std::tuple<PEB, void*, uint32_t> WindowsApi::ReadPebViaRdiRegister(HANDLE hProcess, CONTEXT ctx)
{
	PEB peb{ 0 };
	void* pAddr = reinterpret_cast<void*>(ctx.Rdi);
	auto wasRead = ReadProcessMemoryWrapper(hProcess, pAddr, &peb, sizeof(PEB), nullptr);
	if (std::get<0>(wasRead))
		return std::make_tuple(peb, pAddr, 0);
	else
		return std::make_tuple(peb, pAddr, std::get<1>(wasRead));

}

std::tuple<bool, uint32_t> WindowsApi::ReadProcessMemoryWrapper(HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesRead)
{
	auto wasRead = ReadProcessMemory(hProcess, lpBaseAddress, lpBuffer, nSize, lpNumberOfBytesRead);
	if (!wasRead)
	{
		return std::make_tuple(wasRead, GetLastError());
	}

	return std::make_tuple(wasRead, 0);
}

std::tuple<bool, uint32_t> WindowsApi::SetThreadContextWrapper(HANDLE handle, CONTEXT& ctx)
{
	auto hasContext = SetThreadContext(handle, &ctx);
	if (!hasContext)
	{
		return std::make_tuple(hasContext, GetLastError());
	}

	return std::make_tuple(hasContext, 0);
}

std::tuple<bool, uint32_t> WindowsApi::WaitForDebugEventWrapper(DEBUG_EVENT& event, uint32_t flags)
{
	auto hasEvent = WaitForDebugEvent(&event, flags);
	if (!hasEvent)
	{
		return std::make_tuple(hasEvent, GetLastError());
	}

	return std::make_tuple(hasEvent, 0);
}

std::tuple<bool, uint32_t> WindowsApi::WriteProcessMemoryWrapper(HANDLE hProcess, LPVOID lpBaseAddress, LPCVOID lpBuffer, SIZE_T nSize, SIZE_T* lpNumberOfBytesWritten)
{
	auto wasWritten = WriteProcessMemory(hProcess, lpBaseAddress, lpBuffer, nSize, lpNumberOfBytesWritten);
	if (!wasWritten)
	{
		return std::make_tuple(wasWritten, GetLastError());
	}

	return std::make_tuple(wasWritten, 0);
}

std::tuple<bool, uint32_t> WindowsApi::TerminateProcessWrapper(HANDLE handle, uint32_t code)
{
	auto wasTerminated = TerminateProcess(handle, code);
	if (!wasTerminated)
	{
		return std::make_tuple(wasTerminated, GetLastError());
	}

	return std::make_tuple(wasTerminated, 0);
}

#endif