#ifndef EXEC_ERROR
#define EXEC_ERROR

#include "../Interfaces/IExecutive.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/MessageQueues/MessageQueue.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <thread>
#include <functional>
#include <barrier>
#include <format>

class ErrorExecutive : public IExecutive
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------
	uint32_t m_u32ExecId = ConstRootExecId;

	std::string m_strExecType = "ErrorExecutive";
	std::string m_strTimeCreated;

	std::barrier<> m_barSyncPoint;
	std::jthread m_jtErrHandlerManager;
	std::function<void(std::string)> m_fxnCallbackShutdown;

	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> m_spMessageQueue;
	std::shared_ptr<spdlog::logger> m_spLogger;

	//---------------------------------
	// Private Functions
	//---------------------------------
	void ProcessMessageData(std::unique_ptr<MessageData> data);
	void ErrorHandlerManager(std::stop_token st);

public:
	//---------------------------------
	// Special Functions
	//---------------------------------
	explicit ErrorExecutive(std::function<void(std::string)> shutdown);
	virtual ~ErrorExecutive();

	//---------------------------------
	// Public Functions
	//---------------------------------
	virtual std::string GetCreatedTime() override;
	virtual void Start() override;
	virtual void Stop() override;
};

#endif