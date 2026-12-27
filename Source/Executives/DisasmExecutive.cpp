#include "../../Headers/Executives/DisasmExecutive.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/DataStore/MessageDisasmQueueRegistry.h"
#include "../../Headers/DataStore/MessageTransactionQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"

#include "../../Headers/Common/Data/SchemaMapThreadsData.h"
#include "../../Headers/Common/Data/SchemaRegSnapshotData.h"



//-------------------------------------------
/// <summary>
/// Constructor
///	- Stores/Reports start time
///	- Allocates/Registers a message queue
/// - Opens/Creates capstone connection
/// - Allocate instruction cache (fixed at 1000 for now)
/// </summary>
//-------------------------------------------
DisasmExecutive::DisasmExecutive(std::function<void(std::string)> shutdown)
	:m_fxnCallbackShutdown(std::move(shutdown)),
	m_barSyncPoint(2),
	m_cshHandle(0)
{
	//Created time
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");

	//Message queue allocation and registration
	m_spMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<DisasmJobData>>>(ConstMaxErrorQueueSize);
	MessageDisasmQueueRegistry::RegisterQueue(m_strExecType, m_u32ExecId, m_spMessageQueue);

	//Open capstone connection
	if (cs_open(CS_ARCH_X86, CS_MODE_64, &this->m_cshHandle) != CS_ERR_OK)
		throw std::runtime_error("Failed for open capstone handle");

	//if (cs_option(this->m_cshHandle, CS_OPT_DETAIL, CS_OPT_ON) != CS_ERR_OK)
	//	throw std::runtime_error("Failed to set options");

	//Cache allocation
	m_cache = std::make_unique<LeastRecentlyUsedCache<std::tuple<uint32_t, uint64_t>, cs_insn>>(1000);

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
DisasmExecutive::~DisasmExecutive()
{
	//Stop management thread
	Stop();

	//Unregister queue
	auto isUnregistered = MessageDisasmQueueRegistry::UnregisterQueue(m_strExecType, m_u32ExecId);
	m_spMessageQueue.reset();

	//Close/Free capstone connection
	if (cs_close(&this->m_cshHandle) != CS_ERR_OK)
		m_spLogger->error("Failed for close capstone handle");
	//throw std::runtime_error("Failed for close capstone handle");

	//Log and free logger
	m_spLogger->info(std::format("{} was destroyed at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
	m_spLogger.reset();

	//Add metrics
	OperationsRegistry::ExecsCreated.EraseValueOfType_string(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Disasm manager
/// </summary>
/// <param name="st"></param>
//-------------------------------------------
void DisasmExecutive::DisasmManager(std::stop_token st)
{
	m_barSyncPoint.arrive_and_wait();

	while (!st.stop_requested())
	{
		auto opt = m_spMessageQueue->Pop();
		if (opt.has_value())
		{
			std::unique_ptr<DisasmJobData, std::default_delete<DisasmJobData>> ptr = std::move(*opt);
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
std::string DisasmExecutive::GetCreatedTime()
{
	return m_strTimeCreated;
}

//-------------------------------------------
/// <summary>
/// - Handler for RawMapThreadsData
/// </summary>
/// <param name="schema"></param>
//-------------------------------------------
void DisasmExecutive::HandlePayload(RawThreadData data)
{
	SchemaMapThreadsData threadData;
	SchemaRegSnapshotData regData;

	cs_insn insn = { 0 };

	//Check cache
	if (m_cache->Get(std::make_tuple(data.m_u32ProcessId, data.m_u64RipAddress), insn))
	{
		threadData.m_strOpcode = insn.op_str;
		threadData.m_strMnemonic = insn.mnemonic;
		regData.m_strOpcode = insn.op_str;
		regData.m_strMnemonic = insn.mnemonic;
	}
	else
	{
		const uint8_t* bytes = data.m_vecBytesMessageData.data();
		auto bytesSize = data.m_vecBytesMessageData.size();

		const auto rip = data.m_u64RipAddress;

		// Action_Disassemble one instruction
		auto wasSuccess = cs_disasm_iter(this->m_cshHandle, &bytes, &bytesSize, &data.m_u64RipAddress, &insn); //RIP increments (assuming due to itr)
		std::string bpMnemonic = "int3";
		std::string currentMnemoniic = insn.mnemonic;
		
		//Don't cache breakpoint instructions
		if (bpMnemonic != currentMnemoniic)
			this->m_cache->Put(std::make_tuple(data.m_u32ProcessId, rip), insn);

		threadData.m_strOpcode = insn.op_str;
		threadData.m_strMnemonic = insn.mnemonic;
		regData.m_strOpcode = insn.op_str;
		regData.m_strMnemonic = insn.mnemonic;
	}

	//TODO: Feels dirty doing this copy here
	threadData.m_u32BinaryId = data.m_u32BinaryId;
	threadData.m_u32ResultsId = data.m_u32ResultsId;
	threadData.m_u32ThreadId = data.m_u32ThreadId;
	threadData.m_u32ThreadNum = data.m_u32ThreadNum;
	threadData.m_u64ThreadTraps = data.m_u64ThreadTraps;
	threadData.m_u64RipOffset = data.m_u64RipOffset;
	threadData.m_u64RipHitOrder = data.m_u64RipHitOrder;
	threadData.m_strCreatedTimestamp = data.m_strCreatedTimestamp;
	threadData.m_strUpdatedTimestamp = data.m_strCreatedTimestamp;
	threadData.m_strMetadata = data.m_strMetadata;
	regData.m_u32BinaryId = data.m_u32BinaryId;
	regData.m_u32ResultsId = data.m_u32ResultsId;
	regData.m_u32ThreadNum = data.m_u32ThreadNum;
	regData.m_u64RipOffset = data.m_u64RipOffset;
	regData.m_vecRegisters = data.m_vecRegisters;
	regData.m_strCreatedTimestamp = data.m_strCreatedTimestamp;
	//std::cout << std::format("DisasmExec Trace: Addr: 0x{:X},Mnemonic: {}, Opcode: {}, Order: {}, Steps: {}", data.m_u64RipAddress, threadData.m_strMnemonic, threadData.m_strOpcode, threadData.m_u64RipHitOrder, threadData.m_u64ThreadTraps) << std::endl;

	//Write to database queue
	auto queue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	if (auto locked = queue.value().lock())
	{
		//ThreadData
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			job->schema = std::move(threadData);
			locked->Push(std::move(job));
		}

		//RegData
		if (regData.m_vecRegisters.size() != 0)
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			job->schema = std::move(regData);
			locked->Push(std::move(job));
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Process message data
/// </summary>
/// <param name="data"></param>
//-------------------------------------------
void DisasmExecutive::ProcessMessageData(std::unique_ptr<DisasmJobData> data)
{
	std::visit([&](auto&& payload) { HandlePayload(payload); }, data->data);
	data->done.set_value();
	data.reset();
}

//-------------------------------------------
/// <summary>
/// - Start disasm manager
/// </summary>
//-------------------------------------------
void DisasmExecutive::Start()
{
	m_spLogger->info(std::format("{} was started at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

	//Start manager
	m_jtDisasmManager = std::jthread([&](std::stop_token st) { DisasmManager(st); });

	//Wait until threads allocated
	m_barSyncPoint.arrive_and_wait();

	//Add metrics
	OperationsRegistry::ExecsRunning.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Stop disasm manager
/// </summary>
//-------------------------------------------
void DisasmExecutive::Stop()
{
	//Stop thread
	if (m_jtDisasmManager.joinable())
	{
		m_spLogger->info(std::format("{} triggered stop at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
		m_jtDisasmManager.request_stop();
		m_spMessageQueue->Shutdown();
		m_jtDisasmManager.join();
		m_spLogger->info(std::format("{} was stopped at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

		//Add metrics
		OperationsRegistry::ExecsRunning.EraseValueOfType_string(m_u32ExecId, m_strExecType);
	}
}