#ifndef BASE_WINDOWS_ENGINE
#define BASE_WINDOWS_ENGINE

#include "BaseEngine.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <thread>
#include <functional>
#include <barrier>
#include <variant>
#include <future>
#include <map>
#include <array>
#include <string>

#include "WindowsEngineProfile.h"
#include "../DataStore/DataStoreContainers.h"
#include "../Common/Helpers/PortableExecutable.h"

class BaseWindowsEngine : public BaseEngine
{
#if defined (_WIN32) || defined(_WIN64)
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------
	uint32_t m_u32EngineId = 0;
	std::string m_strExecType = "";

	std::function<void(std::string)> m_fxnCallbackShutdown; //Triggers shutdown
	std::weak_ptr<IOperatingSystem> m_wpIOperatingSystem;

protected:
	//---------------------------------
	// Protected Data Structures
	//---------------------------------
	DataStoreContainerVectors<uint32_t, uint32_t> m_dsProcIdToThreadIds; //Maps threadIds to a processId
	DataStoreContainerTuples<uint32_t, uint32_t, uint32_t> m_dsWinIdstoNum;  //Maps (processId,threadId) to a threadId
	DataStoreContainerScalars<uint32_t, WindowsEngineProfile> m_dsProcIdtoLocalProfile; //Maps processId to profile
	DataStoreContainerScalars<uint32_t, HANDLE> m_dsProcIdtoProcHandle; //Maps processId to processHandle
	DataStoreContainerTuples<uint32_t, uint32_t, HANDLE> m_dsProcIdtoThreadHandle; //Maps (processId,threadId) to a threadHandle
	DataStoreContainerScalars<uint32_t, uint32_t> m_dsProcIdOpenThreadHandlesCount; //Maps processId to open threadHandle count
	DataStoreContainerScalars<uint32_t, uint32_t> m_dsProcIdCloseThreadHandlesCount; //Maps processId to closed threadHandle count
	DataStoreContainerScalars < uint32_t, std::shared_ptr<PortableExecutable>> m_dsProcToPeData; //Maps processId to a PE object
	DataStoreContainerTuples<uint32_t, void*, uint8_t> m_dsProcIdAndAddrToBpValue; //Maps processId to breakpoint addr and value
	DataStoreContainerScalars<uint32_t, bool> m_dsProcIdtoInitialBreakPointHit; //Maps processId to initial breakpoint hit
	DataStoreContainerScalars<uint32_t, bool> m_dsProcIdtoProcessShutdownTriggered; //Maps processId to a shutdown trigger

	//---------------------------------
	// Protected Functions
	//---------------------------------
	void CheckAndEnumerateUnresolvedModules(DEBUG_EVENT& event, std::string metadata = "", bool writeToDb = true);
	void ClearDebugFlag(HANDLE pHandle, uint32_t pid, uint32_t tId);
	std::tuple<uint32_t, uint32_t> CreateEngineProcess(std::string& path, std::string& args, std::string& cmdLine, unsigned long flags);
	void CreateLocalProfile(std::string& path, std::string& args, std::string& cmdLine, unsigned long flags,
		std::tuple<uint32_t, uint32_t>& ids, std::unordered_map<std::string, std::string>& msgData);
	std::tuple<uint64_t, WindowsEngineProfile::ModuleLoadInfo> FindModuleOffsetAndName(uint32_t procId, uint64_t address);
	std::vector<std::string> GetSupportedX64Registers();
	uint32_t HandlerDllLoad(DEBUG_EVENT& event);
	uint32_t HandlerDllUnload(DEBUG_EVENT& event);
	uint32_t HandlerProcessCreation(DEBUG_EVENT& event);
	void HandlerProcessCreationUpdateProfile(DEBUG_EVENT& event);
	void HandlerProcessCreationValidateParams(DEBUG_EVENT& event);
	uint32_t HandlerProcessExit(DEBUG_EVENT& event);
	void HandlerProcessExitCleanup(DEBUG_EVENT& event);
	void HandlerProcessExitCleanupStaleThreads(DEBUG_EVENT& event);
	void HandlerProcessExitVerifyCleanup(DEBUG_EVENT& event);
	uint32_t HandlerThreadCreation(DEBUG_EVENT& event);
	uint32_t HandlerThreadExit(DEBUG_EVENT& event);
	std::string ReadAnsiString(HANDLE hProcess, void* lpStringAddress);
	std::string ReadModuleName(HANDLE handle, void* lpImageName, bool isUnicode);
	std::wstring ReadUnicodeString(HANDLE hProcess, void* lpStringAddress);
	CONTEXT ReadCurrentInstruction(uint32_t pId, uint32_t tId, void* addr, uint32_t ctxFlags, std::vector<uint8_t>& data);
	uint64_t ReadImportedFunctionOffest(uint32_t pId, uint32_t rva, uint64_t exectuableBase);
	std::tuple<PEB, void*> ReadPeb(HANDLE pHandle, uint32_t pId, uint32_t tId, bool atEntry);
	void ReadThreadContext(uint32_t pId, uint32_t tId, CONTEXT& context);
	void SetRip(uint32_t pId, uint32_t tId, uint32_t ctxFlags, uint64_t rip);
	void SetReg64bitValueFlag(uint32_t pId, uint32_t tId, uint32_t ctxFlags, std::string reg, uint64_t value);
	void SetTrapFlag(uint32_t pId, uint32_t tId, uint32_t ctxFlags);
	void UnsetTrapFlag(uint32_t pId, uint32_t tId, uint32_t ctxFlags);
	void SetBreakPoint(uint32_t pId, void* addr);
	void UnsetBreakPoint(uint32_t pId, void* addr, uint8_t data);
	void SetStartingBreakpoint(DEBUG_EVENT& event, WindowsEngineProfile& profile);
	bool ShouldProcessThreadEvent(DEBUG_EVENT& event, WindowsEngineProfile& profile);
	std::vector<uint8_t> TransformRegisters(CONTEXT& context);
	void UpdateProfileIds(uint32_t oldProcId, std::tuple<uint32_t, uint32_t> newIds);
	void UpdateProfile(WindowsEngineProfile profile, std::tuple<uint32_t, uint32_t> newIds);

public:
	//---------------------------------
	// Special Functions
	//---------------------------------
	explicit BaseWindowsEngine(std::weak_ptr<IOperatingSystem> iOSApi, std::function<void(std::string)> shutdown, uint32_t id, std::string type);
	explicit BaseWindowsEngine();
	virtual ~BaseWindowsEngine();

	//---------------------------------
	// Public Functions
	//---------------------------------
	void TimerKillProcess(uint32_t procId, int64_t ttl);

#endif

};

#endif // !BASE_WINDOWS_ENGINE


