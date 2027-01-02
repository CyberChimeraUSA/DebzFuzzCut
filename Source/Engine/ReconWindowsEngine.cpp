#include "../../Headers/Engine/ReconWindowsEngine.h"

#include "../../Headers/Common/Data/RawThreadData.h"
#include "../../Headers/Common/Data/SchemaWindowsData.h"
#include "../../Headers/Common/Helpers/RandomValueHelper.h"
#include "../../Headers/Common/Helpers/StringHelper.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/Common/Helpers/BytesHelper.h"

#include "../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../Headers/DataStore/MessageDisasmQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../Headers/DataStore/MetricsRegistry.h"

#include "../../Headers/DataStore/MessageTransactionQueueRegistry.h"

#if defined (_WIN32) || defined(_WIN64)
//#include "Psapi.h"

//-------------------------------------------
/// <summary>
/// Constructor
///	- Stores/Reports start time
///	- Allocates/Registers a message queue
/// - Create cache (skipped when reg snapshotting is on)
/// </summary>
//-------------------------------------------
ReconWindowsEngine::ReconWindowsEngine(std::weak_ptr<IOperatingSystem> iOSApi, std::function<void(std::string)> shutdown)
	:m_fxnCallbackShutdown(std::move(shutdown)),
	m_barSyncPoint(2),
	m_wpIOperatingSystem(iOSApi),
	BaseWindowsEngine(iOSApi, shutdown, m_u32EngineId, "ReconWindowsEngine")
{
	//Created time
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();

	//Message queue allocation and registration
	m_spMessageQueue = std::make_shared<MessageQueue<std::unique_ptr<MessageData>>>(ConstMaxErrorQueueSize);
	MessageDataQueueRegistry::RegisterQueue(m_strExecType, m_u32EngineId, m_spMessageQueue);

	//Create cache (processId,address) used as key
	m_cacheInstructions = std::make_unique<LeastRecentlyUsedCache<std::tuple<uint32_t, void*>, std::vector<uint8_t>>>(10000);

	m_spLogger->info(std::format("{} was created at {} | ExecId {}", m_strExecType, m_strTimeCreated, m_u32EngineId));
	OperationsRegistry::ExecsCreated.AddValue(m_u32EngineId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Destructor
/// </summary>
//-------------------------------------------
ReconWindowsEngine::~ReconWindowsEngine()
{
	//Stop management thread
	Stop();

	//Unregister queue
	auto isUnregistered = MessageDataQueueRegistry::UnregisterQueue(m_strExecType, m_u32EngineId);
	m_spMessageQueue.reset();

	//Free cache
	m_cacheInstructions.reset();

	//Log and free logger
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
void ReconWindowsEngine::EngineManagerThread(std::stop_token st)
{
	//Sync point
	m_barSyncPoint.arrive_and_wait();

	//Core execution loop
	while (!st.stop_requested())
	{
		//Pop message, no-wait
		auto opt = m_spMessageQueue->PopWait(0);
		if (opt.has_value())
		{
			//Process message
			std::unique_ptr<MessageData, std::default_delete<MessageData>> ptr = std::move(*opt);
			ProcessMessageData(std::move(ptr));
		}

		//Execute engine
		auto engineExecuted = ExecuteEngineCycle();

		//If no events and no messages, throttle 
		if (!opt.has_value() && !engineExecuted)
		{
			//TODO 10-12-2026: Do we want a delay if nothing is happening?
			//std::this_thread::sleep_for(std::chrono::milliseconds(500));
			//std::cout << "No Event or Message, Sleeping" << std::endl;
		}
	}
}

//-------------------------------------------
/// <summary>
/// Execute engine cycle
/// - HandlerExceptionEvent defined in this class
/// - Other handlers defined in base class
/// </summary>
/// <returns></returns>
//-------------------------------------------
bool ReconWindowsEngine::ExecuteEngineCycle()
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
					continueStatus = HandlerExceptionEvent(event);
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
					continueStatus = HandlerProcessExit(event);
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
		//std::cout << "(Diag) Exception Outer: " << ex.what();

		m_spLogger->info(std::format("{} caught exception {} during ExecuteEngineCycle | ExecId {}", m_strExecType, ex.what(), m_u32EngineId));
	}
	catch (std::exception& ex)
	{
		//TODO 10-12-2026: Remove if stable?
		//std::cout << "(Diag) Exception Outer: " << ex.what();

		m_spLogger->info(std::format("{} caught exception {} during ExecuteEngineCycle | ExecId {}", m_strExecType, ex.what(), m_u32EngineId));
	}

	return false;
}

//-------------------------------------------
/// <summary>
/// Gets raw data from debugged process
/// </summary>
/// <param name="event"></param>
/// <param name="bytes"></param>
/// <param name="profile"></param>
//-------------------------------------------
void ReconWindowsEngine::GetDisasmData(
	DEBUG_EVENT& event,
	std::vector<uint8_t>& bytes,
	WindowsEngineProfile& profile)
{
	//Check if we should process event
	if (!ShouldProcessThreadEvent(event, profile))
	{
		return;
	}

	if (CREATE_THREAD_DEBUG_EVENT == event.dwDebugEventCode)
	{
		uint64_t rip = 0;
		uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;

		//TODO: Tighten up
		{
			CONTEXT context = {};
			context.ContextFlags = contextFlags;
			ReadThreadContext(event.dwProcessId, event.dwThreadId, context);
			rip = context.Rip;
		}

		auto pRip = reinterpret_cast<void*>(rip);

		CONTEXT context = {};

		//Check if instruction is cached
		if (!m_cacheInstructions->Get(std::make_tuple(event.dwProcessId, pRip), bytes) || profile.bTakeRegSnapshot)
		{
			context = ReadCurrentInstruction(event.dwProcessId, event.dwThreadId, pRip, contextFlags, bytes);
			m_cacheInstructions->Put(std::make_tuple(event.dwProcessId, pRip), bytes);
		}

		//Get module info
		auto moduleInfo = FindModuleOffsetAndName(event.dwProcessId, rip);

		std::vector<uint8_t> regs;
		if (profile.bTakeRegSnapshot)
		{
			regs = TransformRegisters(context);
		}

		//Check 

		//Send data
		SendThreadDataToDisasmExec(event, std::get<1>(moduleInfo), profile, bytes, rip, regs);
	}
	else
	{
		if (ConstInitStartingPoint == profile.strStartLocation && profile.bTrackOnlyMainThread)
		{
			if (!m_dsProcIdtoInitialBreakPointHit.GetValue(event.dwProcessId))
			{
				++profile.u64StepsTakenTotal;
				++profile.mapStepsTakenPerThread[event.dwThreadId];
			}
		}

		//Don't disasm unless we are supposed too
		if (!ShouldProcessThreadEvent(event, profile))
		{
			return;
		}

		uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;

		EXCEPTION_DEBUG_INFO& exceptionEvent = event.u.Exception;
		void* pExceptionAddr = exceptionEvent.ExceptionRecord.ExceptionAddress;
		uint64_t u64ExceptionAddr = reinterpret_cast<uint64_t>(exceptionEvent.ExceptionRecord.ExceptionAddress);

		CONTEXT context = {};

		//Check if instruction is cached
		if (!m_cacheInstructions->Get(std::make_tuple(event.dwProcessId, pExceptionAddr), bytes) || profile.bTakeRegSnapshot)
		{
			context = ReadCurrentInstruction(event.dwProcessId, event.dwThreadId, pExceptionAddr, contextFlags, bytes);
			m_cacheInstructions->Put(std::make_tuple(event.dwProcessId, pExceptionAddr), bytes);
		}

		//Get module info
		auto moduleInfo = FindModuleOffsetAndName(event.dwProcessId, u64ExceptionAddr);

		std::vector<uint8_t> regs;
		if (profile.bTakeRegSnapshot)
		{
			regs = TransformRegisters(context);
		}

		//Send data
		SendThreadDataToDisasmExec(event, std::get<1>(moduleInfo), profile, bytes, u64ExceptionAddr, regs);
	}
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
uint32_t ReconWindowsEngine::HandlerExceptionEvent(DEBUG_EVENT& event)
{
	//std::cout << "Address: " << std::format("0x:{:X}",reinterpret_cast<uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress)) << std::endl;;
	//Enumerate unresolved modules
	CheckAndEnumerateUnresolvedModules(event);

	//Get profile
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile.has_value())
		throw std::runtime_error("HandlerExceptionEvent failed to find local profile for process");

	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;
	std::vector<uint8_t> bytes(32);

	//TODO: Is this correct?
	if (ConstInfiniteSteps == profile.value().i64StepsToTake ||
		ConstStepsFinished < profile.value().i64StepsToTake)
	{
		GetDisasmData(event, bytes, profile.value());
	}
	else if (!rawDataQueue.empty())
	{
		ProcessUnresolvedQueue();
	}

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
	else
	{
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
uint32_t ReconWindowsEngine::HandlerThreadCreationLocal(DEBUG_EVENT& event)
{
	CREATE_THREAD_DEBUG_INFO& procExitEvent = event.u.CreateThread;

	//Get profile
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile.has_value())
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
				GetDisasmData(event, bytes, profile.value());

				++profile.value().u64StepsTakenTotal;
				++profile.value().mapStepsTakenPerThread[event.dwThreadId];
			}
			//If we have steps to take, set trap
			else if (ConstStepsFinished < profile.value().i64StepsToTake)
			{
				//std::this_thread::sleep_for(std::chrono::seconds(1));
				//Reduce count
				--profile.value().i64StepsToTake;
				++profile.value().u64StepsTakenTotal;
				++profile.value().mapStepsTakenPerThread[event.dwThreadId];
				if (profile.value().i64StepsToTake > 0)
				{
					SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
				}


				std::vector<uint8_t> bytes(32);
				GetDisasmData(event, bytes, profile.value());

				if (profile.value().i64StepsToTake > 0)
				{
					//I don't like this but bumping steps again so exception handler get's correct count
					++profile.value().mapStepsTakenPerThread[event.dwThreadId];
				}
			}

			//Set kill timer, if one exists
			if (ConstInfiniteTimespan != profile.value().i64Timespan && !m_bKillTimerSet)
			{
				std::jthread t1(&BaseWindowsEngine::TimerKillProcess, this, event.dwProcessId, profile.value().i64Timespan);
				t1.detach();
				m_bKillTimerSet = true;
			}
		}
	}

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());

	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// - Process breakpoint exception
/// </summary>
/// <param name="event"></param>
/// <param name="profile"></param>
//-------------------------------------------
void ReconWindowsEngine::ProcessBreakpointException(DEBUG_EVENT& event, WindowsEngineProfile& profile)
{
	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;
	std::vector<uint8_t> bytes(32);

	EXCEPTION_DEBUG_INFO& exceptionEvent = event.u.Exception;
	void* pExceptionAddr = exceptionEvent.ExceptionRecord.ExceptionAddress;
	uint64_t u64ExceptionAddr = reinterpret_cast<uint64_t>(exceptionEvent.ExceptionRecord.ExceptionAddress);

	//Get module info
	auto moduleInfo = FindModuleOffsetAndName(event.dwProcessId, u64ExceptionAddr);

	//PATH: Initial/System bp was not hit
	if (!m_dsProcIdtoInitialBreakPointHit.GetValue(event.dwProcessId))
	{
		//Clear debug flag
		if (profile.bClearDbgFlag)
		{
			ClearDebugFlag(m_dsProcIdtoProcHandle.GetValue(event.dwProcessId).value(), event.dwProcessId, event.dwThreadId);
		}

		//Read in PEB
		if (profile.bStorePeb)
		{
			auto pebBundle = ReadPeb(m_dsProcIdtoProcHandle.GetValue(event.dwProcessId).value(), event.dwProcessId, event.dwThreadId, true);
			if (std::get<1>(pebBundle) != nullptr)
			{
				auto peb = std::get<0>(pebBundle);
				auto pebBytes = BytesHelper::ToBytes(peb);

				auto databaseQueue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
				if (auto locked = databaseQueue.value().lock())
				{
					SchemaWindowsData winData;
					{
						winData.m_u32ResultsId = profile.u32ResultsId;
						winData.m_bFlushTxn = true;
						winData.m_strDataStructName = "PEB";
						winData.m_u64Address = reinterpret_cast<uint64_t>(std::get<1>(pebBundle));
						winData.m_vecData = pebBytes;
						winData.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();

						{
							std::unique_ptr<Job> job = std::make_unique<Job>();
							job->schema = std::move(winData);
							locked->Push(std::move(job));
						}
					}
				}
			}

		}



		//Set initial bp being hit
		m_dsProcIdtoInitialBreakPointHit.AddValue(event.dwProcessId, true);

		//Set starting bp, if there is one
		SetStartingBreakpoint(event, profile);

		//"INIT" = startLocation
		if (ConstInitStartingPoint == profile.strStartLocation)
		{
			//Check
			if (ShouldProcessThreadEvent(event, profile))
			{
				//Set trap if infinite steps
				if (ConstInfiniteSteps == profile.i64StepsToTake)
				{
					SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
					++profile.u64StepsTakenTotal;
					++profile.mapStepsTakenPerThread[event.dwThreadId];
				}
				else if (ConstStepsFinished < profile.i64StepsToTake)
				{
					//Decrement
					--profile.i64StepsToTake;

					if (profile.i64StepsToTake > 0)
					{
						SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
						++profile.u64StepsTakenTotal;
						++profile.mapStepsTakenPerThread[event.dwThreadId];
					}
				}
			}
		}
	}
	//PATH: Initial/System bp was hit
	else
	{
		++profile.u64StepsTakenTotal;
		++profile.mapStepsTakenPerThread[event.dwThreadId];

		//Get original bp data
		auto value = m_dsProcIdAndAddrToBpValue.GetValue(event.dwProcessId, exceptionEvent.ExceptionRecord.ExceptionAddress);

		//Unset/clear breakpoint, restore original data
		UnsetBreakPoint(event.dwProcessId, exceptionEvent.ExceptionRecord.ExceptionAddress, value.value());

		//Set RIP
		SetRip(event.dwProcessId, event.dwThreadId, contextFlags, u64ExceptionAddr);

		//Don't disasm unless we are supposed too
		if (!ShouldProcessThreadEvent(event, profile))
		{
			return;
		}

		//NOTE: Read at top of function will be an int3, re-read instruction
		{
			auto context = ReadCurrentInstruction(event.dwProcessId, event.dwThreadId, pExceptionAddr, contextFlags, bytes);
			m_cacheInstructions->Put(std::make_tuple(event.dwProcessId, pExceptionAddr), bytes);

			std::vector<uint8_t> regs;
			if (profile.bTakeRegSnapshot)
			{
				regs = TransformRegisters(context);
			}

			{
				if (profile.bTraceFunction)
				{
					if (context.Rsp != 0)
					{
						std::vector<uint8_t> data;

						//Throw if no process handle
						auto pHandle = m_dsProcIdtoProcHandle.GetValue(event.dwProcessId);
						if (!pHandle)
							throw std::runtime_error("ReadCurrentInstruction failed to get process handle");

						if (auto locked = m_wpIOperatingSystem.lock())
						{
							SIZE_T bytesRead;
							uint8_t opcodeMemBuffer[32];

							auto wasRead = locked->ReadProcessMemoryWrapper(pHandle.value(), reinterpret_cast<void*>(context.Rsp), opcodeMemBuffer, 8, &bytesRead);
							if (!std::get<0>(wasRead))
								throw std::runtime_error("ReadCurrentInstruction failed at ReadProcessMemoryWrapper, API failed");
							if (32 != bytesRead)
								throw std::runtime_error("ReadCurrentInstruction failed at ReadProcessMemoryWrapper, incorrect byte counts read");
						}
					}
					//Read RSP
					//Read 8 bytes

				}
			}

			SendThreadDataToDisasmExec(event, std::get<1>(moduleInfo), profile, bytes, u64ExceptionAddr, regs);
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
				}
				else
				{
					//TODO: Implement INIT Start->FiniteSteps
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
		}
		else if (ConstInfiniteSteps == profile.i64StepsToTake)
		{
			if (ShouldProcessThreadEvent(event, profile))

			{
				SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);

				//Bump to keep next trap exception count in-sync (otherwise we get a duplicate)
				++profile.u64StepsTakenTotal;
				++profile.mapStepsTakenPerThread[event.dwThreadId];
			}
		}
	}

	if (ConstInfiniteTimespan != profile.i64Timespan && !m_bKillTimerSet)
	{
		std::jthread t1(&BaseWindowsEngine::TimerKillProcess, this, event.dwProcessId, profile.i64Timespan);
		t1.detach();
		m_bKillTimerSet = true;
	}
}

//-------------------------------------------
/// <summary>
/// - Process trap exception
/// </summary>
/// <param name="event"></param>
/// <param name="profile"></param>
//-------------------------------------------
void ReconWindowsEngine::ProcessTrapException(DEBUG_EVENT& event, WindowsEngineProfile& profile)
{
	//Local members
	uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;

	//Increment total steps taken and total steps taken per thread
	++profile.u64StepsTakenTotal;
	++profile.mapStepsTakenPerThread[event.dwThreadId];

	//Check if we should process
	if (ShouldProcessThreadEvent(event, profile))
	{
		//Set trap if infinite steps
		if (ConstInfiniteSteps == profile.i64StepsToTake)
		{
			SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
		}
		else
		{
			//Check if we have finite steps to take
			if (profile.i64StepsToTake > 0)
			{
				//Decrement
				--profile.i64StepsToTake;

				//If we have more steps, set trap flag
				if (ConstStepsFinished < profile.i64StepsToTake)
				{
					SetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
				}
				else
				{
					UnsetTrapFlag(event.dwProcessId, event.dwThreadId, contextFlags);
				}
			}

		}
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
void ReconWindowsEngine::ProcessMessageData(std::unique_ptr<MessageData> data)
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

			//Create profile
			CreateLocalProfile(path, args, cmdLine, flagsVal, ids, data->m_mapMessageData);
		}
	}

	data.reset();
}

//-------------------------------------------
/// <summary>
/// Send thread data to disassembly executive
/// </summary>
/// <param name="exceptionEvent"></param>
/// <param name="event"></param>
/// <param name="modInfo"></param>
/// <param name="profile"></param>
/// <param name="bytes"></param>
/// <param name="addr"></param>
//-------------------------------------------
void ReconWindowsEngine::SendThreadDataToDisasmExec(
	DEBUG_EVENT& event,
	WindowsEngineProfile::ModuleLoadInfo& modInfo,
	WindowsEngineProfile& profile,
	std::vector<uint8_t>& bytes,
	uint64_t addr,
	std::vector<uint8_t>& regs)
{
	//Build up dat aobject
	RawThreadData threadData;
	threadData.m_u32BinaryId = modInfo.u32BinaryDatabaseId;
	threadData.m_u32ResultsId = profile.u32ResultsId;
	threadData.m_u32ProcessId = event.dwProcessId;
	threadData.m_u32ThreadId = event.dwThreadId;
	threadData.m_u32ThreadNum = m_dsWinIdstoNum.GetValue(event.dwProcessId, event.dwThreadId).value();
	threadData.m_u64RipAddress = addr;
	threadData.m_u64RipOffset = addr - modInfo.u64BaseOfDllEnumerated;
	threadData.m_vecBytesMessageData = bytes;
	threadData.m_u64RipHitOrder = profile.u64StepsTakenTotal;
	threadData.m_u64ThreadTraps = profile.mapStepsTakenPerThread[event.dwThreadId];
	threadData.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();

	if (!regs.empty())
	{
		threadData.m_vecRegisters = regs;
	}

	if (!modInfo.u64BaseOfDllEnumerated)
	{
		threadData.m_strMetadata = "Dll not enumerated, offset = address";
	}

	if (!modInfo.isSizeResolved)
	{
		rawDataQueue.push_back(threadData);
		return;
	}

	ProcessUnresolvedQueue();

	//Get queue
	auto disasmQueue = MessageDisasmQueueRegistry::GetQueue("DisasmExecutive", ConstRootExecId);

	//Send to disassembler
	if (auto spQueue = disasmQueue.value().lock())
	{
		std::future<void> fut;
		std::unique_ptr<DisasmJobData> job = std::make_unique<DisasmJobData>();
		job->data = std::move(threadData);
		fut = job->done.get_future();
		spQueue->Push(std::move(job));
	}
}

//-------------------------------------------
/// <summary>
/// 
/// </summary>
//-------------------------------------------
void ReconWindowsEngine::ProcessUnresolvedQueue()
{
	if (!rawDataQueue.empty())
	{
		for (auto it = rawDataQueue.begin(); it != rawDataQueue.end(); )
		{
			auto moduleInfoNested = FindModuleOffsetAndName(it->m_u32ProcessId, it->m_u64RipAddress);
			if (std::get<1>(moduleInfoNested).isSizeResolved)
			{
				//Get queue
				auto disasmQueue = MessageDisasmQueueRegistry::GetQueue("DisasmExecutive", ConstRootExecId);

				//Send to disassembler
				if (auto spQueue = disasmQueue.value().lock())
				{
					std::future<void> fut;
					std::unique_ptr<DisasmJobData> job = std::make_unique<DisasmJobData>();
					job->data = std::move(*it);
					fut = job->done.get_future();
					spQueue->Push(std::move(job));
				}

				it = rawDataQueue.erase(it);
			}
		}
	}
}

//-------------------------------------------
/// <summary>
/// Start ReconWindowsEngine
/// </summary>
//-------------------------------------------
void ReconWindowsEngine::Start()
{
	m_spLogger->info(std::format("{} was started at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32EngineId));

	this->m_jtEngineManager = std::jthread([&](std::stop_token st) { EngineManagerThread(st); });

	m_barSyncPoint.arrive_and_wait();
	OperationsRegistry::ExecsRunning.AddValue(m_u32EngineId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Stop ReconWindowsEngine
/// </summary>
//-------------------------------------------
void ReconWindowsEngine::Stop()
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