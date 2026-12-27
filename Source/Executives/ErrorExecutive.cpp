#include "../../Headers/Executives/ErrorExecutive.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"

//-------------------------------------------
/// <summary>
/// Constructor
///		- Stores/Reports start time
///		- Allocates/Registers a message queue
/// </summary>
//-------------------------------------------
ErrorExecutive::ErrorExecutive(std::function<void(std::string)> shutdown)
	:m_fxnCallbackShutdown(std::move(shutdown)),
	m_barSyncPoint(2)
{
	//Created time
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");

	//Message queue allocation and registration
	m_spMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(ConstMaxErrorQueueSize);
	MessageDataQueueRegistry::RegisterQueue(m_strExecType,m_u32ExecId, m_spMessageQueue);

	m_spLogger->info(std::format("{} was created at {} | ExecId {}", m_strExecType, m_strTimeCreated, m_u32ExecId));

	//Add metrics
	OperationsRegistry::ExecsCreated.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Destructor
///	- Stops manager thread (if needed)
///	- Unregisters queue
///	- Reports exit time
/// </summary>
//-------------------------------------------
ErrorExecutive::~ErrorExecutive()
{
	//Stop management thread
	Stop();

	//Unregister queue
	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue(m_strExecType, m_u32ExecId);
	m_spMessageQueue.reset();

	//Log and free logger
	m_spLogger->info(std::format("{} was destroyed at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
	m_spLogger.reset();

	//Add metrics
	OperationsRegistry::ExecsCreated.EraseValueOfType_string(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Error handler manager
/// </summary>
/// <param name="st"></param>
//-------------------------------------------
void ErrorExecutive::ErrorHandlerManager(std::stop_token st)
{
	m_barSyncPoint.arrive_and_wait();

	while (!st.stop_requested())
	{
		auto opt = m_spMessageQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
			ProcessMessageData(std::move(ptr));
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Get created time
/// </summary>
/// <returns></returns>
//-------------------------------------------
std::string ErrorExecutive::GetCreatedTime()
{
	return m_strTimeCreated;
}

//-------------------------------------------
/// <summary>
/// - Process message data
/// </summary>
/// <param name="data"></param>
//-------------------------------------------
void ErrorExecutive::ProcessMessageData(std::unique_ptr<MessageData> data)
{
	if (MessageData::MESSAGE_TYPE_ERR::CRITICAL == data->m_enumMessageTypeErr)
	{
		m_spLogger->critical(std::format("{} recieved critical error: {} | ExecId {}", m_strExecType, data->m_strOptionalMessage, m_u32ExecId));
		m_fxnCallbackShutdown(data->m_strOptionalMessage);
	}
	else if (MessageData::MESSAGE_TYPE_ERR::MINOR == data->m_enumMessageTypeErr)
	{
		m_spLogger->error(std::format("{} recieved error: {} | ExecId {}", m_strExecType, data->m_strOptionalMessage, m_u32ExecId));
	}
}

//-------------------------------------------
/// <summary>
/// - Start error handler manager
/// </summary>
//-------------------------------------------
void ErrorExecutive::Start()
{
	m_spLogger->info(std::format("{} was started at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

	this->m_jtErrHandlerManager = std::jthread([&](std::stop_token st) { ErrorHandlerManager(st); });

	//Wait until threads allocated
	m_barSyncPoint.arrive_and_wait();

	//Add metrics
	OperationsRegistry::ExecsRunning.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Stop error handler manager
/// </summary>
//-------------------------------------------
void ErrorExecutive::Stop()
{
	//Stop thread
	if (m_jtErrHandlerManager.joinable())
	{
		m_spLogger->info(std::format("{} triggered stop at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
		m_jtErrHandlerManager.request_stop();
		m_spMessageQueue->Shutdown();
		m_jtErrHandlerManager.join();
		m_spLogger->info(std::format("{} was stopped at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

		//Add metrics
		OperationsRegistry::ExecsRunning.EraseValueOfType_string(m_u32ExecId, m_strExecType);
	}
}