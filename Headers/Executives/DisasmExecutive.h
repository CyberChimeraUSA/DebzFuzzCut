#ifndef EXEC_DISASM
#define EXEC_DISASM

#include "../Interfaces/IExecutive.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/Data/DisasmJobData.h"
#include "../Common/MessageQueues/MessageQueue.h"
#include "../Common/Helpers/BytesHelper.h"
#include "../Common/Caches/LeastRecentlyUsedCache.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <capstone/capstone.h>

#include <thread>
#include <functional>
#include <barrier>
#include <variant>
#include <future>
#include <format>


class DisasmExecutive : public IExecutive
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------

	//Constants
	const uint32_t m_u32ExecId = ConstRootExecId;
	const std::string m_strExecType = "DisasmExecutive";

	//Standard types
	std::barrier<> m_barSyncPoint;
	std::function<void(std::string)> m_fxnCallbackShutdown;
	std::jthread m_jtDisasmManager;
	std::shared_ptr<MessageQueue<std::unique_ptr<DisasmJobData>>> m_spMessageQueue;
	std::shared_ptr<spdlog::logger> m_spLogger;
	std::string m_strTimeCreated;

	//Capstone types
	csh m_cshHandle;

	//Caches
	std::unique_ptr<LeastRecentlyUsedCache<std::tuple<uint32_t, uint64_t>, cs_insn>> m_cache; 

	//---------------------------------
	// Private Functions
	//---------------------------------
	void ProcessMessageData(std::unique_ptr<DisasmJobData> data);
	void HandlePayload(RawThreadData schema);
	void DisasmManager(std::stop_token st);


public:

	//---------------------------------
	// Special Functions
	//---------------------------------
	
	//Constructors/Destructors
	explicit DisasmExecutive(std::function<void(std::string)> shutdown);
	virtual ~DisasmExecutive();

	//---------------------------------
	// Public Functions
	//---------------------------------
	
	//Virtual overrides
	virtual std::string GetCreatedTime() override;
	virtual void Start() override;
	virtual void Stop() override;
};

#endif