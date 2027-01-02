#ifndef MGR_MAP_FUNCTIONS
#define MGR_MAP_FUNCTIONS

#include "../Interfaces/IManager.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/Data/ExecutiveOperatorConfig.h"
#include "../Common/MessageQueues/MessageQueue.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <thread>
#include <functional>
#include <barrier>
#include <variant>
#include <future>

class MapFunctionsManager : public IManager
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------

	//Constants
	const std::string m_strMgrType = "MapFunctionsManager";

	//Basic types
	uint32_t m_u32MgrId = 0xFFFFFFFF;
	uint32_t m_u32ResultsId = 0xFFFFFFFF;

	//Standard types
	std::barrier<> m_syncPoint;
	std::function<void(std::string)> m_callbackShutdown;
	std::jthread m_jtMapFunctionsManagerThread;
	std::shared_ptr<spdlog::logger> m_spLogger;
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> m_spMessageQueue;
	std::string m_strTimeCreated;

	//Custom types
	ExecutiveOperatorConfig m_cfgOperations;

	//---------------------------------
	// Private Functions
	//---------------------------------
	void ProcessMessageData(std::unique_ptr<MessageData> data);
	void LocalManager(std::stop_token st);

public:
	//---------------------------------
	// Public Functions
	//---------------------------------
	explicit MapFunctionsManager(std::function<void(std::string)> shutdown, const ExecutiveOperatorConfig& cfg);
	virtual ~MapFunctionsManager();

	//Virtual overrides
	virtual std::string GetCreatedTime() override;
	virtual void Start() override;
	virtual void Stop() override;

};

#endif