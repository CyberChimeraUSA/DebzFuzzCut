#ifndef FUZZ_WINDOWS_ENGINE
#define FUZZ_WINDOWS_ENGINE
#if defined (_WIN32) || defined(_WIN64)

#include "BaseWindowsEngine.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/MessageQueues/MessageQueue.h"
#include "../Common/Caches/LeastRecentlyUsedCache.h"
#include "../DataStore/DataStoreContainers.h"
#include "WindowsEngineProfile.h"

class FuzzWindowsEngine : public BaseWindowsEngine
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------

	//Constants
	static constexpr uint32_t m_u32EngineId = ConstRootExecId;
	const std::string m_strExecType = "FuzzWindowsEngine";

	//Standard types
	std::barrier<> m_barSyncPoint; //Syncs Start() and DbWriteManagerThread ()
	std::function<void(std::string)> m_fxnCallbackShutdown; //Triggers shutdown
	std::weak_ptr<IOperatingSystem> m_wpIOperatingSystem;
	std::map<uint32_t, std::queue<std::tuple<std::string, uint64_t>>> m_qRegFuzzingQueue;
	DataStoreContainerScalars<uint32_t, WindowsEngineProfile> m_dsProcIdtoLocalProfileOriginal;

	//---------------------------------
	// Private Functions
	//---------------------------------
	void EngineManagerThread(std::stop_token st); //TBD/TODO, move private?
	bool ExecuteEngineCycle();
	uint32_t HandlerExceptionEvent(DEBUG_EVENT& event);
	uint32_t HandlerThreadCreationLocal(DEBUG_EVENT& event);
	uint32_t HandlerProcessExitLocal(DEBUG_EVENT& event);

	std::tuple<std::string, uint64_t>  LookupRegFuzzData(uint32_t ownerId);
	void ProcessMessageData(std::unique_ptr<MessageData> data);
	void ProcessBreakpointException(DEBUG_EVENT& event, WindowsEngineProfile& profile);
	void ProcessFuzzingEvent(DEBUG_EVENT& event, WindowsEngineProfile& profile);
	void ProcessTrapException(DEBUG_EVENT& event, WindowsEngineProfile& profile);
public:

	//---------------------------------
	// Public Functions
	//---------------------------------
	explicit FuzzWindowsEngine(std::weak_ptr<IOperatingSystem> iOSApi, std::function<void(std::string)> shutdown);
	virtual ~FuzzWindowsEngine();

	//Core
	void Start();
	void Stop();
};

#endif // !BASE_WINDOWS_ENGINE

#endif

