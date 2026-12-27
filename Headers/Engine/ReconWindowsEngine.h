#ifndef RECON_WINDOWS_ENGINE
#define RECON_WINDOWS_ENGINE
#if defined (_WIN32) || defined(_WIN64)


#include "BaseWindowsEngine.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/MessageQueues/MessageQueue.h"
#include "../Common/Caches/LeastRecentlyUsedCache.h"
#include "../DataStore/DataStoreContainers.h"
#include "../Common/Data/RawThreadData.h"


class ReconWindowsEngine : public BaseWindowsEngine
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------

	//Constants
	static constexpr uint32_t m_u32EngineId = ConstRootExecId;
	const std::string m_strExecType = "ReconWindowsEngine";

	//Standard types
	std::barrier<> m_barSyncPoint; //Syncs Start() and DbWriteManagerThread ()
	std::function<void(std::string)> m_fxnCallbackShutdown; //Triggers shutdown
	std::weak_ptr<IOperatingSystem> m_wpIOperatingSystem;

	//Basic types
	bool m_bKillTimerSet = false;

	//ProcessId/ExceptionAddr->Bytes
	std::unique_ptr<LeastRecentlyUsedCache<std::tuple<uint32_t, void*>, std::vector<uint8_t>>> m_cacheInstructions;

	std::vector<RawThreadData> rawDataQueue;

	//---------------------------------
	// Private Functions
	//---------------------------------
	void EngineManagerThread(std::stop_token st);
	bool ExecuteEngineCycle();
	void GetDisasmData(DEBUG_EVENT& event, std::vector<uint8_t>& bytes, WindowsEngineProfile& profile);
	uint32_t HandlerExceptionEvent(DEBUG_EVENT& event);
	uint32_t HandlerThreadCreationLocal(DEBUG_EVENT& event);
	void ProcessMessageData(std::unique_ptr<MessageData> data);
	void ProcessBreakpointException(DEBUG_EVENT& event, WindowsEngineProfile& profile);
	void ProcessTrapException(DEBUG_EVENT& event, WindowsEngineProfile& profile);
	void ProcessUnresolvedQueue();
	void SendThreadDataToDisasmExec(
		DEBUG_EVENT& event,
		WindowsEngineProfile::ModuleLoadInfo& modInfo,
		WindowsEngineProfile& profile,
		std::vector<uint8_t>& bytes,
		uint64_t addr,
		std::vector<uint8_t>& regs);

public:

	//---------------------------------
	// Public Functions
	//---------------------------------
	explicit ReconWindowsEngine(std::weak_ptr<IOperatingSystem> iOSApi, std::function<void(std::string)> shutdown);
	virtual ~ReconWindowsEngine();

	//Core
	void Start();
	void Stop();
};

#endif // !BASE_WINDOWS_ENGINE

#endif

