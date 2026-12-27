#include "../../Headers/Engine/FuzzWindowsEngine.h"
#include "../../Headers/Common/Helpers/RandomValueHelper.h"
#include "../../Headers/Common/Helpers/StringHelper.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../Headers/DataStore/MessageDisasmQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../Headers/Common/Data/RawThreadData.h"
#include "../../Headers/DataStore/MetricsRegistry.h"

#if defined (_WIN32) || defined(_WIN64)

//-------------------------------------------
/// <summary>
/// Constructor
/// </summary>
//-------------------------------------------
FuzzWindowsEngine::FuzzWindowsEngine(std::weak_ptr<IOperatingSystem> iOSApi, std::function<void(std::string)> shutdown)
	:m_fxnCallbackShutdown(std::move(shutdown))
	,m_barSyncPoint(2)
	,m_wpIOperatingSystem(iOSApi)
	,BaseWindowsEngine(iOSApi, shutdown, m_u32EngineId, "FuzzWindowsEngine")
{
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();

	m_spMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(ConstMaxErrorQueueSize);
	MessageDataQueueRegistry::RegisterQueue(m_strExecType, m_u32EngineId, m_spMessageQueue);

	m_spLogger->info(std::format("{} was created at {} | ExecId {}", m_strExecType, m_strTimeCreated, m_u32EngineId));
	OperationsRegistry::ExecsCreated.AddValue(m_u32EngineId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Destructor
/// </summary>
//-------------------------------------------
FuzzWindowsEngine::~FuzzWindowsEngine()
{
	Stop();
	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue(m_strExecType, m_u32EngineId);
	m_spMessageQueue.reset();

	m_spLogger->info(std::format("{} was destroyed at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32EngineId));
	OperationsRegistry::ExecsCreated.EraseValueOfType_string(m_u32EngineId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Core thread for ReconWindowsEngine
/// - Main loop
///		- Process Message (No Wait)
///		- Easy way to start a process
///		- Process Debug Event (No Wait)
/// </summary>
/// <param name="st"></param>
//-------------------------------------------
void FuzzWindowsEngine::EngineManagerThread(std::stop_token st)
{
	//Sync point
	m_barSyncPoint.arrive_and_wait();

	//Core execution loop
	while (!st.stop_requested())
	{
		//Pop message, no-wait
		auto opt = m_spMessageQueue->PopWait(0);
		if (opt)
		{
			//Process message
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
			ProcessMessageData(std::move(ptr));
		}

		//Execute engine
		auto engineExecuted = ExecuteEngineCycle();

		//If no events and no messages, throttle 
		if (!opt && !engineExecuted)
		{
			//TODO 10-12-2026: Do we want a delay if nothing is happening?

			//std::this_thread::sleep_for(std::chrono::milliseconds(500));
			//std::cout << "No Event or Message, Sleeping" << std::endl;
		}
	}
}
uint32_t cntr = 0;
//-------------------------------------------
/// <summary>
/// Execute engine cycle
/// - HandlerExceptionEvent defined in this class
/// - Other handlers defined in base class
/// </summary>
/// <returns></returns>
//-------------------------------------------
bool FuzzWindowsEngine::ExecuteEngineCycle()
{
	try
	{
		DEBUG_EVENT event;

		//Get OS API wrapper
		if (auto locked = m_wpIOperatingSystem.lock())
		{
			//Get Debug event
			auto hasEvent = locked->WaitForDebugEventWrapper(event, 0);

			//Process envent
			if (std::get<0>(hasEvent))
			{
				uint32_t continueStatus = DBG_CONTINUE;

				switch (event.dwDebugEventCode)
				{
				case EXCEPTION_DEBUG_EVENT:
				{
					try
					{
						continueStatus = HandlerExceptionEvent(event);
					}
					catch (std::exception& ex)
					{
						std::cout << "(Diag) Is the exception here?: " << ex.what();
					}

					break;
				}
				case CREATE_THREAD_DEBUG_EVENT:
				{
					//TODO 10-12-2026: Do I want to continue on if HandlerThreadCreation fails?
					continueStatus = HandlerThreadCreation(event);
					continueStatus = HandlerThreadCreationLocal(event);
					break;
				}
				case CREATE_PROCESS_DEBUG_EVENT:
				{
					std::cout << "(Diag) CREATE_PROCESS_DEBUG_EVENT: " << ++cntr << std::endl;;

					continueStatus = HandlerProcessCreation(event);
					break;
				}
				case EXIT_THREAD_DEBUG_EVENT:
				{
					continueStatus = HandlerThreadExit(event);
					break;
				}
				case EXIT_PROCESS_DEBUG_EVENT:
				{
					continueStatus = HandlerProcessExitLocal(event);
					continueStatus = HandlerProcessExit(event);

					std::cout << "(Diag) EXIT_PROCESS_DEBUG_EVENT: " << cntr << std::endl;;
					break;
				}
				case LOAD_DLL_DEBUG_EVENT:
				{
					continueStatus = HandlerDllLoad(event);
					break;
				}
				case UNLOAD_DLL_DEBUG_EVENT:
				{
					continueStatus = HandlerDllUnload(event);
					break;
				}
				case OUTPUT_DEBUG_STRING_EVENT:
				{
					break;
				}
				case RIP_EVENT:
				{
					break;
				}
				default:
				{
					break;
				}
				}

				try
				{
					if (std::get<0>(locked->ContinueDebugEventWrapper(event.dwProcessId, event.dwThreadId, continueStatus)))
					{
						//Close CreateProcess hFile handle
						if (CREATE_PROCESS_DEBUG_EVENT == event.dwDebugEventCode)
						{
							//Per Microsoft documentation, we only need to close this
							auto isClosed = locked->CloseHandleWrapper(event.u.CreateProcessInfo.hFile);
							if (!std::get<0>(isClosed))
								throw std::runtime_error("Failed to close CreateProcessInfo.hFile");
						}
						//Close LoadDll hFile handle
						else if (LOAD_DLL_DEBUG_EVENT == event.dwDebugEventCode)
						{
							//Per Microsoft documentation, we only need to close this
							auto isClosed = locked->CloseHandleWrapper(event.u.LoadDll.hFile);
							if (!std::get<0>(isClosed))
								throw std::runtime_error("Failed to close LoadDll.hFile");
						}
					}
				}
				catch (std::exception& ex)
				{
					//TODO 10-12-2026: Remove if stable?

					std::cout << "(Diag) Exception Inner: " << ex.what();
				}

				return true;
			}
		}

		return false;
	}
	catch (std::runtime_error& ex)
	{
		//TODO 10-12-2026: Remove if stable?
		std::cout << "(Diag) Exception Outer: " << ex.what();

		m_spLogger->info(std::format("{} caught exception {} during ExecuteEngineCycle | ExecId {}", m_strExecType, ex.what(), m_u32EngineId));
	}
	catch (std::exception& ex)
	{
		//TODO 10-12-2026: Remove if stable?
		std::cout << "(Diag) Exception Outer: " << ex.what();

		m_spLogger->info(std::format("{} caught exception {} during ExecuteEngineCycle | ExecId {}", m_strExecType, ex.what(), m_u32EngineId));
	}

	return false;
}

//-------------------------------------------
/// <summary>
/// Handler for exception event
/// - Scenarios handled
///		- Break at INIT, infinite trap
///			- Main thread
///			- Aux threads (Set trap in thread create handler)
///		- Break at FXN, finite trap
/// </summary>
/// <param name="event"></param>
/// <returns></returns>
//-------------------------------------------
uint32_t FuzzWindowsEngine::HandlerExceptionEvent(DEBUG_EVENT& event)
{
	//std::cout << "Address: " << std::format("0x:{:X}", reinterpret_cast<uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress)) << std::endl;;
	//Enumerate unresolved modules
	if (cntr == 1)
		CheckAndEnumerateUnresolvedModules(event, std::format("FuzzEngineRun: {}", cntr),true); //TODO: Maybe only resolve on initial run, otherwise we may run out of keys
	else
		CheckAndEnumerateUnresolvedModules(event, std::format("FuzzEngineRun: {}", cntr), false); //TODO: Maybe only resolve on initial run, otherwise we may run out of keys

	//Get profile
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerExceptionEvent failed to find local profile for process");

	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;
	std::vector<uint8_t> bytes(32);

	//GetDisasmData(event, bytes, profile.value());

	EXCEPTION_DEBUG_INFO& exceptionEvent = event.u.Exception;
	void* pExceptionAddr = exceptionEvent.ExceptionRecord.ExceptionAddress;
	uint64_t u64ExceptionAddr = reinterpret_cast<uint64_t>(exceptionEvent.ExceptionRecord.ExceptionAddress);

	//Get module info
	auto moduleInfo = FindModuleOffsetAndName(event.dwProcessId, u64ExceptionAddr);

	//Breakpoint path
	if (EXCEPTION_BREAKPOINT == exceptionEvent.ExceptionRecord.ExceptionCode)
	{
		ProcessBreakpointException(event, profile.value());
	}
	//Trap path
	else if (STATUS_SINGLE_STEP == exceptionEvent.ExceptionRecord.ExceptionCode)
	{
		ProcessTrapException(event, profile.value());
	}
	else if (STATUS_ACCESS_VIOLATION == exceptionEvent.ExceptionRecord.ExceptionCode)
	{
		std::cout << "STATUS_ACCESS_VIOLATION" << std::endl;
		m_spLogger->info(std::format("{} recieved STATUS_ACCESS_VIOLATION exception code {} during HandlerExceptionEvent | ExecId {}", m_strExecType, exceptionEvent.ExceptionRecord.ExceptionCode, m_u32EngineId));
	}
	else if (STATUS_HEAP_CORRUPTION == exceptionEvent.ExceptionRecord.ExceptionCode)
	{
		std::cout << "STATUS_HEAP_CORRUPTION" << std::endl;
		m_spLogger->info(std::format("{} recieved STATUS_HEAP_CORRUPTION exception code {} during HandlerExceptionEvent | ExecId {}", m_strExecType, exceptionEvent.ExceptionRecord.ExceptionCode, m_u32EngineId));

	}
	else
	{
		std::cout << "UNKNOWN_ERROR" << std::endl;
		m_spLogger->info(std::format("{} recieved unknown exception code {} during HandlerExceptionEvent | ExecId {}", m_strExecType, exceptionEvent.ExceptionRecord.ExceptionCode, m_u32EngineId));
	}



	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());

	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Handler for thread create event
/// - Tailored for ReconWindowsEngine class
/// </summary>
/// <param name="event"></param>
/// <returns></returns>
//-------------------------------------------
uint32_t FuzzWindowsEngine::HandlerThreadCreationLocal(DEBUG_EVENT& event)
{
	CREATE_THREAD_DEBUG_INFO& procExitEvent = event.u.CreateThread;

	//Get profile
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerThreadCreationLocal failed to find local profile for process");

	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;

	if (ShouldProcessThreadEvent(event, profile.value()))
	{
		//If Start is INIT
		if (ConstInitStartingPoint == profile.value().strStartLocation)
		{
			//If Steps are infinite
			if (ConstInfiniteSteps == profile.value().i64StepsToTake)
			{
				SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
				++profile.value().u64StepsTakenTotal;
				++profile.value().mapStepsTakenPerThread[event.dwThreadId];

				std::vector<uint8_t> bytes(32);
				//Fuzz

				++profile.value().u64StepsTakenTotal;
				++profile.value().mapStepsTakenPerThread[event.dwThreadId];
			}
			//If we have steps to take, set trap
			else if (ConstStepsFinished < profile.value().i64StepsToTake)
			{
				std::this_thread::sleep_for(std::chrono::seconds(1));
				//Reduce count
				--profile.value().i64StepsToTake;

				SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
				++profile.value().u64StepsTakenTotal;
				++profile.value().mapStepsTakenPerThread[event.dwThreadId];

				std::vector<uint8_t> bytes(32);
				//Fuzz

				//I don't like this but bumping steps again so exception handler get's correct count
				++profile.value().u64StepsTakenTotal;
				++profile.value().mapStepsTakenPerThread[event.dwThreadId];
			}
		}
	}

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());

	return DBG_CONTINUE;
}

uint32_t FuzzWindowsEngine::HandlerProcessExitLocal(DEBUG_EVENT& event)
{
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerThreadCreationLocal failed to find local profile for process");


	auto ids = CreateEngineProcess(profile.value().strPath, profile.value().strArgs, profile.value().strCmdLine, profile.value().ulFlags);

	auto orgProfile = m_dsProcIdtoLocalProfileOriginal.GetValue(event.dwProcessId);
	//TODO: 11-9 - Dynamic counts need to be reset
	//UpdateProfileIds(event.dwProcessId, ids);
	UpdateProfile(orgProfile.value(), ids);

	m_dsProcIdtoLocalProfileOriginal.EraseValue(event.dwProcessId);
	m_dsProcIdtoLocalProfileOriginal.AddValue(std::get<0>(ids), orgProfile.value());


	return DBG_CONTINUE;
}

void FuzzWindowsEngine::ProcessBreakpointException(DEBUG_EVENT& event, WindowsEngineProfile& profile)
{
	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;
	std::vector<uint8_t> bytes(32);

	EXCEPTION_DEBUG_INFO& exceptionEvent = event.u.Exception;
	void* pExceptionAddr = exceptionEvent.ExceptionRecord.ExceptionAddress;
	uint64_t u64ExceptionAddr = reinterpret_cast<uint64_t>(exceptionEvent.ExceptionRecord.ExceptionAddress);

	//Get module info
	auto moduleInfo = FindModuleOffsetAndName(event.dwProcessId, u64ExceptionAddr);

	//Check if initial bp was hit
	if (!m_dsProcIdtoInitialBreakPointHit.GetValue(event.dwProcessId))
	{
		std::cout << "(Diag) InitialBreakPointHit " << std::endl;;

		//Set initial bp being hit
		m_dsProcIdtoInitialBreakPointHit.AddValue(event.dwProcessId, true);

		//Set starting bp, if there is one
		SetStartingBreakpoint(event, profile);

		//"INIT" = startLocation
		if (ConstInitStartingPoint == profile.strStartLocation)
		{
			if (ShouldProcessThreadEvent(event, profile))
			{
				//Set trap if infinite steps
				if (ConstInfiniteSteps == profile.i64StepsToTake)
				{
					SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
					++profile.u64StepsTakenTotal;
					++profile.mapStepsTakenPerThread[event.dwThreadId];

					//Fuzz

				}
				//If we have steps to take, set trap
				else if (ConstStepsFinished < profile.i64StepsToTake)
				{
					//Reduce count
					--profile.i64StepsToTake;

					SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
					++profile.u64StepsTakenTotal;
					++profile.mapStepsTakenPerThread[event.dwThreadId];

					//Fuzz

				}
			}
		}
	}
	//Path after initial bp was hit
	else
	{
		++profile.u64StepsTakenTotal;
		++profile.mapStepsTakenPerThread[event.dwThreadId];

		//GetDisasmData(event, bytes, profile.value());

		//Get original bp data
		auto value = m_dsProcIdAndAddrToBpValue.GetValue(event.dwProcessId, exceptionEvent.ExceptionRecord.ExceptionAddress);
		if (!value)
		{
			std::cout << "(Diag) ProcessBreakpointException: pre-7 " << std::endl;;
		}

		std::cout << "(Diag) ProcessBreakpointException: 7 " << std::endl;;

		//Unset/clear breakpoint, restore original data
		UnsetBreakPoint(event.dwProcessId, exceptionEvent.ExceptionRecord.ExceptionAddress, value.value());

		std::cout << "(Diag) ProcessBreakpointException: 8 " << std::endl;;

		//Set RIP
		SetRip(event.dwProcessId, event.dwThreadId, contextFlags, u64ExceptionAddr);

		std::cout << "(Diag) ProcessBreakpointException: 9 " << std::endl;;

		if (ConstInfiniteTimespan != profile.i64Timespan)
		{

			std::jthread t1(&BaseWindowsEngine::TimerKillProcess, this, event.dwProcessId, profile.i64Timespan);
			t1.detach();
		}

		//Check type of profile
		if (ConstInitStartingPoint == profile.strStartLocation)
		{
			if (ShouldProcessThreadEvent(event, profile))
			{
				//Set trap if infinite steps
				if (ConstInfiniteSteps == profile.i64StepsToTake)
				{
					SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);

					//Bump to keep next trap exception count in-sync (otherwise we get a duplicate)
					++profile.u64StepsTakenTotal;
					++profile.mapStepsTakenPerThread[event.dwThreadId];

					//Fuzz
				}
				else
				{
					//Fuzz
				}
			}
		}
		//If we have steps to take, set trap
		else if (ConstStepsFinished < profile.i64StepsToTake)
		{
			SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);

			//Reduce count
			--profile.i64StepsToTake;

			//Bump to keep next trap exception count in-sync (otherwise we get a duplicate)
			++profile.u64StepsTakenTotal;
			++profile.mapStepsTakenPerThread[event.dwThreadId];

			ProcessFuzzingEvent(event, profile);

		}
		else if (ConstInfiniteSteps == profile.i64StepsToTake)
		{
			std::cout << "(Diag) ProcessBreakpointException: 10 " << std::endl;;

			//TODO: Swap this out with other profile, track fuzzing threads seperate. Use configWindows_SingleExec_Attack_FuzzThreads from ConfigExecutiveTests
			if (ShouldProcessThreadEvent(event, profile))
			{
				std::cout << "(Diag) ProcessBreakpointException: 11 " << std::endl;;

				SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);

				std::cout << "(Diag) ProcessBreakpointException: 12 " << std::endl;;

				//Bump to keep next trap exception count in-sync (otherwise we get a duplicate)
				++profile.u64StepsTakenTotal;
				++profile.mapStepsTakenPerThread[event.dwThreadId];

				if (profile.u32MutationsPerProcess > 0)
				{
					--profile.u32MutationsPerProcess;

					for (int i = 0; i < profile.u32MutationsPerCycle; i++)
					{
						ProcessFuzzingEvent(event, profile);
					}
				}

			}
		}
	}
}

void FuzzWindowsEngine::ProcessFuzzingEvent(DEBUG_EVENT& event, WindowsEngineProfile& fuzzProfile)
{
	if (cntr == 1)
		return;

	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;

	if (fuzzProfile.strAttackType == "ATTACK_FUZZ_REGISTERS")
	{
		//To
		auto regValsTuple = LookupRegFuzzData(fuzzProfile.u32OwnerId);
		std::cout << "[DEBUG] Writing " + std::to_string(std::get<1>(regValsTuple)) << " to " << std::get<0>(regValsTuple) << " at " << std::format("0x:{:X}", reinterpret_cast<uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress)) << std::endl;

		SetReg64bitValueFlag(event.dwProcessId, event.dwThreadId, contextFlags, std::get<0>(regValsTuple), std::get<1>(regValsTuple));

	}
}

void FuzzWindowsEngine::ProcessTrapException(DEBUG_EVENT& event, WindowsEngineProfile& profile)
{
	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;

	++profile.u64StepsTakenTotal;
	++profile.mapStepsTakenPerThread[event.dwThreadId];

	if (ShouldProcessThreadEvent(event, profile))
	{
		//Set trap if infinite steps
		if (ConstInfiniteSteps == profile.i64StepsToTake)
		{
			SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);

			if (profile.u32MutationsPerProcess > 0)
			{
				--profile.u32MutationsPerProcess;

				for (int i = 0; i < profile.u32MutationsPerCycle; i++)
				{
					ProcessFuzzingEvent(event, profile);
				}

				//DEBUG
				if (profile.u32MutationsPerProcess == 0)
				{
					std::cout << "Store this address once: " << std::format("0x:{:X}", reinterpret_cast<uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress)) << std::endl;

				}
			}
	
		}
		//Check and set trap for finite steps
		else
		{
			--profile.i64StepsToTake;
			if (ConstStepsFinished < profile.i64StepsToTake)
			{
				SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);

				//Fuzz
			}
		}
	}
}

std::tuple<std::string, uint64_t> FuzzWindowsEngine::LookupRegFuzzData(uint32_t ownerId)
{
	if (!m_qRegFuzzingQueue[ownerId].empty())
	{
		return std::make_tuple("RIP", 0);
	}
	else
	{
		std::vector<std::string> regs = GetSupportedX64Registers();

		std::random_device rd;                       // non-deterministic seed
		std::mt19937 gen(rd());                      // Mersenne Twister engine
		std::uniform_int_distribution<std::size_t> dist(0, regs.size() - 1);

		auto randVal = RandomValueHelper::GetRandom64bitNumber();
		return std::make_tuple(regs[dist(gen)], randVal);
	}

}

//-------------------------------------------
/// <summary>
/// Process message data
/// - Common Flags
///		CREATE_NEW_CONSOLE = 0x00000010;
///		DEBUG_PROCESS = 0x00000001;
///		DEBUG_ONLY_THIS_PROCESS = 0x00000002;
///		CREATE_SUSPENDED = 0x00000004;
///		CREATE_NO_WINDOW = 0x08000000;
///		CREATE_NO_WINDOW | DEBUG_PROCESS | DEBUG_ONLY_THIS_PROCESS = 0x08000003;
///		CREATE_NEW_CONSOLE | DEBUG_PROCESS | DEBUG_ONLY_THIS_PROCESS = 0x00000013;
/// </summary>
/// <param name="data"></param>
//-------------------------------------------
void FuzzWindowsEngine::ProcessMessageData(std::unique_ptr<MessageData> data)
{
	//Command Message
	if (MessageData::MESSAGE_TYPE::CMD == data->m_enumMessageType)
	{
		if (data->m_strMessageCmd == "CreateProcess" && data->m_enumMessageTypeData == MessageData::MESSAGE_TYPE_DATA::MAP)
		{

			//CREATE_NEW_CONSOLE | DEBUG_PROCESS | DEBUG_ONLY_THIS_PROCESS
			unsigned long flagsVal = 0x00000013;

			//Get path, shutdown if no path present
			std::string path;
			if (data->m_mapMessageData.find("Path") != data->m_mapMessageData.end())
				path = data->m_mapMessageData["Path"];
			else
				m_fxnCallbackShutdown("ReconWindowsEngine did not recieve a path");

			//Get args
			std::string args;
			std::string cmdLine;
			if (data->m_mapMessageData.find("Args") != data->m_mapMessageData.end())
			{
				args = data->m_mapMessageData["Args"];
				cmdLine = path + " " + args;
			}
			else
				cmdLine = path;

			//Get flags
			std::string flags;
			if (data->m_mapMessageData.find("Flags") != data->m_mapMessageData.end())
			{
				flags = data->m_mapMessageData["Flags"];
				flagsVal = std::stoul(flags);
			}

			auto ids = CreateEngineProcess(path, args, cmdLine, flagsVal);

			//Create profiles

			//We keep recon since it is used by other class member to track states
			CreateLocalProfile(path, args, cmdLine, flagsVal, ids, data->m_mapMessageData);

			auto profile = m_dsProcIdtoLocalProfile.GetValue(std::get<0>(ids));
			if (!profile)
				throw std::runtime_error("ProcessMessageData failed to find local profile for process");

			m_dsProcIdtoLocalProfileOriginal.AddValue(std::get<0>(ids), profile.value());

		}
	}

	data.reset();
}


//-------------------------------------------
/// <summary>
/// Start FuzzWindowsEngine
/// </summary>
//-------------------------------------------
void FuzzWindowsEngine::Start()
{
	m_spLogger->info(std::format("{} was started at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32EngineId));

	this->m_jtEngineManager = std::jthread([&](std::stop_token st) { EngineManagerThread(st); });

	m_barSyncPoint.arrive_and_wait();
	OperationsRegistry::ExecsRunning.AddValue(m_u32EngineId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Stop FuzzWindowsEngine
/// </summary>
//-------------------------------------------
void FuzzWindowsEngine::Stop()
{
	if (this->m_jtEngineManager.joinable())
	{
		m_spLogger->info(std::format("{} triggered stop at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32EngineId));
		this->m_jtEngineManager.request_stop();
		this->m_spMessageQueue->Shutdown();
		this->m_jtEngineManager.join();
		m_spLogger->info(std::format("{} was stopped at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32EngineId));
		OperationsRegistry::ExecsRunning.EraseValueOfType_string(m_u32EngineId, m_strExecType);
	}
}
#endif