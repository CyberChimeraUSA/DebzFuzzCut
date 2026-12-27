
#include "../../Headers/Managers/FuzzThreadsManager.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/Common/Helpers/RandomValueHelper.h"
#include "../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../Headers/DataStore/MessageTransactionQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../Headers/DataStore/ConfigRegistry.h"

#include <format>


//-------------------------------------------
/// <summary>
/// Constructor
///		- Stores/Reports start time
///		- Allocates/Registers a message queue
/// </summary>
//-------------------------------------------
FuzzThreadsManager::FuzzThreadsManager(std::function<void(std::string)> shutdown,const ExecutiveOperatorConfig& cfg)
	:m_callbackShutdown(std::move(shutdown)),
	m_syncPoint(2),
	m_cfgOperations(cfg)
{
	m_u32MgrId = RandomValueHelper::GetRandom32bitNumber();
	m_u32ResultsId = RandomValueHelper::GetRandom32bitNumber();
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");

	m_spMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(ConstMaxErrorQueueSize);
	MessageDataQueueRegistry::RegisterQueue(m_strMgrType, m_u32MgrId, m_spMessageQueue);

	m_spLogger->info(std::format("{} was created at {} | MgrId {}", m_strMgrType, m_strTimeCreated, m_u32MgrId));
	OperationsRegistry::MgrsCreated.AddValue(m_u32MgrId, m_strMgrType);
}

//-------------------------------------------
/// <summary>
/// Destructor
///		- Stops manager thread (if needed)
///		- Unregisters queue
///		- Reports exit time
/// </summary>
//-------------------------------------------
FuzzThreadsManager::~FuzzThreadsManager()
{
	Stop();
	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue(m_strMgrType, m_u32MgrId);
	m_spMessageQueue.reset();

	m_spLogger->info(std::format("{} was destroyed at {} | MgrId {}", m_strMgrType, TimeHelper::GetCurrentTimestamp(), m_u32MgrId));
	m_spLogger.reset();
	OperationsRegistry::MgrsCreated.EraseValueOfType_string(m_u32MgrId, m_strMgrType);
}

//-------------------------------------------
/// <summary>
/// Get created time
/// </summary>
/// <returns></returns>
//-------------------------------------------
std::string FuzzThreadsManager::GetCreatedTime()
{
	return m_strTimeCreated;
}

//-------------------------------------------
/// <summary>
/// Process message data
/// </summary>
/// <param name="data"></param>
//-------------------------------------------
void FuzzThreadsManager::ProcessMessageData(std::unique_ptr<MessageData> data)
{
	data.reset();
}

//-------------------------------------------
/// <summary>
/// Local manager
/// </summary>
/// <param name="st"></param>
//-------------------------------------------
void FuzzThreadsManager::LocalManager(std::stop_token st)
{
	m_syncPoint.arrive_and_wait();

	auto databaseQueue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	if (auto locked = databaseQueue.value().lock())
	{
		SchemaResultsData resultsData;
		{
			resultsData.m_u32ResultsId = m_u32ResultsId;
			resultsData.m_u32RunId = ConfigRegistry::GetSystemDatabaseSettings().m_u32RunId;
			resultsData.m_u32ExecutiveId = m_u32MgrId;
			resultsData.m_strExecutiveType = m_strMgrType;
			resultsData.m_strExecutable = m_cfgOperations.m_strExecutablePath;
			resultsData.m_strExecutableArgs = m_cfgOperations.m_strExecutableArgs;
			resultsData.m_bFlushTxn = true;
		}

		//ResultsData
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			job->schema = std::move(resultsData);
			locked->Push(std::move(job));
		}
	}


#if defined(_WIN32) || defined(_WIN64)
	auto engineQueue = MessageDataQueueRegistry::GetQueue("FuzzWindowsEngine", ConstRootExecId);
	if (auto locked = engineQueue.value().lock())
	{
		std::unique_ptr<MessageData, std::default_delete<MessageData>> createProcMsg = std::make_unique<MessageData>();
		createProcMsg->m_enumMessageType = MessageData::MESSAGE_TYPE::CMD;
		createProcMsg->m_enumMessageTypeData = MessageData::MESSAGE_TYPE_DATA::MAP;
		createProcMsg->m_strMessageCmd = "CreateProcess";
		createProcMsg->m_u32MessageData = m_u32MgrId;
		createProcMsg->m_strMessageData = m_strMgrType;
		createProcMsg->m_mapMessageData["Path"] = m_cfgOperations.m_strExecutablePath;
		createProcMsg->m_mapMessageData["Args"] = m_cfgOperations.m_strExecutableArgs;
		createProcMsg->m_mapMessageData["Flags"] = m_cfgOperations.m_dataStartOptions.m_strParamaters;
		createProcMsg->m_mapMessageData["StorePeb"] = m_cfgOperations.m_dataStartOptions.m_bStorePeb ? "true" : "false";
		createProcMsg->m_mapMessageData["ClearDbgFlag"] = m_cfgOperations.m_dataStartOptions.m_bClearDbgFlag ? "true" : "false";
		createProcMsg->m_mapMessageData["MgrId"] = std::to_string(m_u32MgrId);
		createProcMsg->m_mapMessageData["ResId"] = std::to_string(m_u32ResultsId);
		createProcMsg->m_mapMessageData["MgrType"] = m_strMgrType;

		for (auto& profile : m_cfgOperations.m_dataManagerOptions.m_dataProfiles)
		{
			if ("ATTACK_FUZZ_REGISTERS" == profile.m_strProfileType)
			{
				createProcMsg->m_mapMessageData["Timespan"] = std::to_string(profile.m_i64Timespan);
				createProcMsg->m_mapMessageData["AttackType"] = "ATTACK_FUZZ_REGISTERS";

				auto startLocationFound = profile.m_mapProfileOptions.find("startLocation");
				if (startLocationFound != profile.m_mapProfileOptions.end())
					createProcMsg->m_mapMessageData["StartLocation"] = profile.m_mapProfileOptions["startLocation"];

				auto stepsToTakeFound = profile.m_mapProfileOptions.find("stepsToTake");
				if (stepsToTakeFound != profile.m_mapProfileOptions.end())
					createProcMsg->m_mapMessageData["StepsToTake"] = profile.m_mapProfileOptions["stepsToTake"];

				auto fuzzThreadsFound = profile.m_mapProfileOptions.find("threadsToProcess");
				if (fuzzThreadsFound != profile.m_mapProfileOptions.end())
					createProcMsg->m_mapMessageData["ThreadsToProcess"] = profile.m_mapProfileOptions["threadsToProcess"];

				auto registerToFuzz = profile.m_mapProfileOptions.find("registers");
				if (registerToFuzz != profile.m_mapProfileOptions.end())
					createProcMsg->m_mapMessageData["Registers"] = profile.m_mapProfileOptions["registers"];

				auto mutationsPerCycle = profile.m_mapProfileOptions.find("mutationsPerCycle");
				if (mutationsPerCycle != profile.m_mapProfileOptions.end())
					createProcMsg->m_mapMessageData["MutationsPerCycle"] = profile.m_mapProfileOptions["mutationsPerCycle"];

				auto mutationsPerProcess = profile.m_mapProfileOptions.find("mutationsPerProcess");
				if (mutationsPerProcess != profile.m_mapProfileOptions.end())
					createProcMsg->m_mapMessageData["MutationsPerProcess"] = profile.m_mapProfileOptions["mutationsPerProcess"];
			}
		}

		locked->Push(std::move(createProcMsg));
	}
#elif defined(__linux__)

#endif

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
/// Start FuzzThreadsManager manager
/// </summary>
//-------------------------------------------
void FuzzThreadsManager::Start()
{
	m_spLogger->info(std::format("{} was started at {} | MgrId {}", m_strMgrType, TimeHelper::GetCurrentTimestamp(), m_u32MgrId));

	this->m_jtFuzzThreadsManagerThread = std::jthread([&](std::stop_token st) { LocalManager(st); });

	m_syncPoint.arrive_and_wait();
	OperationsRegistry::MgrsRunning.AddValue(m_u32MgrId, m_strMgrType);
}

//-------------------------------------------
/// <summary>
/// Stop error FuzzThreadsManager manager
/// </summary>
//-------------------------------------------
void FuzzThreadsManager::Stop()
{
	if (this->m_jtFuzzThreadsManagerThread.joinable())
	{
		m_spLogger->info(std::format("{} triggered stop at {} | MgrId {}", m_strMgrType, TimeHelper::GetCurrentTimestamp(), m_u32MgrId));
		this->m_jtFuzzThreadsManagerThread.request_stop();
		this->m_spMessageQueue->Shutdown();
		this->m_jtFuzzThreadsManagerThread.join();
		m_spLogger->info(std::format("{} was stopped at {} | MgrId {}", m_strMgrType, TimeHelper::GetCurrentTimestamp(), m_u32MgrId));
		OperationsRegistry::MgrsRunning.EraseValueOfType_string(m_u32MgrId, m_strMgrType);
	}
}