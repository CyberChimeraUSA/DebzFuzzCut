#include "../../Headers/Engine/BaseWindowsEngine.h"
#include "../../Headers/Common/Helpers/RandomValueHelper.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/DataStore/MessageDataQueueRegistry.h"
#include "../../Headers/DataStore/MessageTransactionQueueRegistry.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"
#include "../../Headers/Common/Helpers/StringHelper.h"
#include "../../Headers/DataStore/MetricsRegistry.h"
#include "../../Headers/Common/Helpers/BytesHelper.h"
#if defined (_WIN32) || defined(_WIN64)

//-------------------------------------------
/// <summary>
/// Constructor
/// </summary>
/// <param name="iOSApi"></param>
/// <param name="shutdown"></param>
/// <param name="id"></param>
/// <param name="type"></param>
//-------------------------------------------
BaseWindowsEngine::BaseWindowsEngine(
	std::weak_ptr<IOperatingSystem> iOSApi,    //API wrapper injection
	std::function<void(std::string)> shutdown, //Shutdown function injection
	uint32_t id,      //ID=1
	std::string type //Type=ReconWindowsEngine
)
	:m_fxnCallbackShutdown(std::move(shutdown)),
	m_wpIOperatingSystem(iOSApi),
	m_u32EngineId(id),
	m_strExecType(type)
{
	//No logger, throw
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");
}

//-------------------------------------------
/// <summary>
/// Constructor
/// </summary>
//-------------------------------------------
BaseWindowsEngine::BaseWindowsEngine()
{
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");
}

//-------------------------------------------
/// <summary>
/// Destructor
/// </summary>
//-------------------------------------------
BaseWindowsEngine::~BaseWindowsEngine()
{
	auto procsShutdown = m_dsProcIdtoProcessShutdownTriggered.GetValues();
	for (const auto& [procId, wasShutdown] : procsShutdown)
	{
		if (!wasShutdown)
		{
			//Get thread IDs via process ID
			auto threadIds = m_dsProcIdToThreadIds.GetValue(procId);
			if (threadIds)
			{
				for (auto& threadId : threadIds.value())
				{
					auto tHandle = m_dsProcIdtoThreadHandle.GetValue(procId, threadId);
					if (auto locked = m_wpIOperatingSystem.lock())
					{
						if (tHandle)
						{
							//Close handles
							auto isTHandleClosed = locked->CloseHandleWrapper(tHandle.value());
							if (!std::get<0>(isTHandleClosed))
								m_spLogger->warn("~BaseWindowsEngine failed to close thread handle, might have been closed by thread exit event");

							m_dsProcIdtoThreadHandle.EraseValue(procId, threadId);
							m_dsWinIdstoNum.EraseValue(procId, threadId);
						}
					}

				}

				if (!m_dsProcIdToThreadIds.EraseValues(procId))
					m_spLogger->warn("~BaseWindowsEngine failed to erase ProcIdToThreadIds");

				if (!m_dsProcIdOpenThreadHandlesCount.EraseValue(procId))
					m_spLogger->warn("~BaseWindowsEngine failed to erase ProcIdOpenThreadHandlesCount");

				if (!m_dsProcIdCloseThreadHandlesCount.EraseValue(procId))
					m_spLogger->warn("~BaseWindowsEngine failed to erase CloseThreadHandlesCount");
			}

			//Get process handle via process ID
			auto pHandle = m_dsProcIdtoProcHandle.GetValue(procId);
			if (pHandle)
			{
				if (auto locked = m_wpIOperatingSystem.lock())
				{
					if (pHandle)
					{
						//Close handle
						auto isTHandleClosed = locked->CloseHandleWrapper(pHandle.value());
						if (!std::get<0>(isTHandleClosed))
							m_spLogger->warn("~BaseWindowsEngine failed to close process handle");

						m_dsProcIdtoProcHandle.EraseValue(procId);
					}
				}
			}

			if (!m_dsProcIdtoLocalProfile.EraseValue(procId))
				m_spLogger->warn("~BaseWindowsEngine failed to erase ProcIdtoLocalProfile");

		}
	}

	MetricsRegistry::ProcessesCreated.store(0);
	MetricsRegistry::ProcessesExited.store(0);
	m_spLogger->info(std::format("{} was destroyed at {} | ExecId {}", "BaseWindowsEngine", TimeHelper::GetCurrentTimestamp(), m_u32EngineId));
	m_spLogger.reset();
}

//-------------------------------------------
/// <summary>
/// - Checks if modules have been enumerated
/// </summary>
/// <param name="event"></param>
/// <param name="metadata"></param>
/// <param name="writeToDb"></param>
//-------------------------------------------
void BaseWindowsEngine::CheckAndEnumerateUnresolvedModules(DEBUG_EVENT& event, std::string metadata, bool writeToDb)
{
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("CheckAndEnumerateUnresolvedModules failed to find local profile for process");

	if (profile.value().u32ModulesEnumeratedTotal == profile.value().u32ModulesLoadedTotal)
		return;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		HMODULE hModules[1024];
		DWORD cbNeeded;
		auto pHandle = m_dsProcIdtoProcHandle.GetValue(event.dwProcessId);
		if (!pHandle)
			throw std::runtime_error("CheckAndEnumerateUnresolvedModules failed to get process handle");

		auto isEnumerated = locked->EnumProcessModulesWrapper(pHandle.value(), hModules, sizeof(hModules), &cbNeeded);
		if (std::get<0>(isEnumerated))
		{
			size_t moduleCount = cbNeeded / sizeof(HMODULE);
			char moduleName[MAX_PATH];
			for (size_t i = 0; i < moduleCount; ++i)
			{
				auto gotFileName = locked->GetModuleFileNameWrapper(pHandle.value(), hModules[i], moduleName, MAX_PATH);
				if (std::get<0>(gotFileName))
				{
					MODULEINFO modInfo = { 0 };
					auto gotModuleInformation = locked->GetModuleInformationWrapper(pHandle.value(), hModules[i], &modInfo, sizeof(modInfo));
					if (std::get<0>(gotModuleInformation))
					{
						auto& dllInfo = profile.value().mapDllInfo[reinterpret_cast<uint64_t>(modInfo.lpBaseOfDll)];

						//Only resolved those that haven't been resolved yet, otherwise counts will be skewed
						if (!dllInfo.isSizeResolved)
						{
							//TODO: Cleanup, feels dirty
							dllInfo.strNameEnumerated = moduleName;
							dllInfo.pBaseOfDllEnumerated = modInfo.lpBaseOfDll;
							dllInfo.u64BaseOfDllEnumerated = reinterpret_cast<uint64_t>(modInfo.lpBaseOfDll);
							dllInfo.pEntryPointEnumerated = modInfo.EntryPoint;
							dllInfo.u64EntryPointEnumerated = reinterpret_cast<uint64_t>(modInfo.EntryPoint);
							dllInfo.u32SizeOfImageEnumerated = modInfo.SizeOfImage;
							dllInfo.pImageEndCalculated = reinterpret_cast<void*>(reinterpret_cast<uint64_t>(modInfo.lpBaseOfDll) + static_cast<uint64_t>(modInfo.SizeOfImage));
							dllInfo.u64ImageEndCalculated = reinterpret_cast<uint64_t>(modInfo.lpBaseOfDll) + static_cast<uint64_t>(modInfo.SizeOfImage);
							dllInfo.isSizeResolved = true;


							if (!dllInfo.bHasBeenSentToDatabase && writeToDb)
							{
								//std::cout << "Sending " << dllInfo.strNameEnumerated << " to Database" << std::endl;
								//TODO: Get DB queue, build model, send over
								auto databaseQueue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
								if (auto locked = databaseQueue.value().lock())
								{
									SchemaBinariesData resultsData;
									{
										//TODO: Cleanup, feels dirty
										resultsData.m_u32BinaryId = dllInfo.u32BinaryDatabaseId;
										resultsData.m_u32ResultsId = profile.value().u32ResultsId;
										resultsData.m_strBinaryPath = dllInfo.strNameEnumerated;
										resultsData.m_u32BinarySize = dllInfo.u32SizeOfImageEnumerated;
										resultsData.m_u64BinaryBase = dllInfo.u64BaseOfDllEnumerated;
										resultsData.m_u64BinaryEntryPoint = dllInfo.u64EntryPointEnumerated;
										resultsData.m_bFlushTxn = true;
										//resultsData.m_strMetadata = std::to_string(RandomValueHelper::GetRandom64bitNumber()); //contstrain violation test
										resultsData.m_strMetadata = metadata; //contstrain violation test
									}

									//ResultsData
									{
										std::unique_ptr<Job> job = std::make_unique<Job>();
										job->schema = std::move(resultsData);
										locked->Push(std::move(job));
									}
								}
								dllInfo.bHasBeenSentToDatabase = true;
							}

							++profile.value().u32ModulesEnumeratedTotal;

						}
					}
				}

			}
		}

	}

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());
}

//-------------------------------------------
/// <summary>
/// - Clear debug flag from PEB
/// </summary>
/// <param name="pHandle"></param>
/// <param name="pId"></param>
/// <param name="tId"></param>
//-------------------------------------------
void BaseWindowsEngine::ClearDebugFlag(HANDLE pHandle, uint32_t pId, uint32_t tId)
{
	auto pebBundle = ReadPeb(pHandle, pId, tId,false);
	std::get<0>(pebBundle).BeingDebugged = 0;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto wasWritten = locked->WriteProcessMemoryWrapper(pHandle, std::get<1>(pebBundle), &std::get<0>(pebBundle), sizeof(PEB), nullptr);
		if (!std::get<1>(wasWritten))
		{
			m_spLogger->warn(std::format("Failed to clear debug flag"));
		}
	}

	auto pebBundleSanity = ReadPeb(pHandle, pId, tId,false);
	if (std::get<0>(pebBundle).BeingDebugged)
	{
		m_spLogger->warn(std::format("Debug flag was not cleared"));
	}
}

//-------------------------------------------
/// <summary>
/// Creates engine process
/// - Calls CreateProcessWrapper
///		- Shutdown callback called if fails
/// - Store process/thread metadata for later lookups
/// </summary>
/// <param name="path"></param>
/// <param name="args"></param>
/// <param name="cmdLine"></param>
/// <param name="flags"></param>
/// <returns> Process and Thread ids as a tuple</returns>
//-------------------------------------------
std::tuple<uint32_t, uint32_t> BaseWindowsEngine::CreateEngineProcess(std::string& path, std::string& args, std::string& cmdLine, unsigned long flags)
{
	SECURITY_ATTRIBUTES winSecAttr;
	PROCESS_INFORMATION winCreateProcInfo;
	STARTUPINFOA startupInfoA;

	std::memset(&winSecAttr, 0, sizeof(SECURITY_ATTRIBUTES));
	std::memset(&winCreateProcInfo, 0, sizeof(PROCESS_INFORMATION));
	std::memset(&startupInfoA, 0, sizeof(STARTUPINFOA));
	startupInfoA.cb = sizeof(STARTUPINFOA);
	winSecAttr.nLength = sizeof(SECURITY_ATTRIBUTES);

	uint32_t accessFlagsProcess = PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION | PROCESS_TERMINATE;
	uint32_t accessFlagsThread = THREAD_SUSPEND_RESUME | THREAD_SET_CONTEXT | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_TERMINATE;

	if (!BytesHelper::IsBitSet(flags, 0))
	{
		m_spLogger->warn(std::format("Debug bit in process flags 0x:{:X} not set for process starting {} | ExecId {}", flags, cmdLine, m_u32EngineId));
	}

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		//Create Windows process
		auto wasCreated = locked->CreateProcessWrapper(path, args, cmdLine, flags, winSecAttr, startupInfoA, winCreateProcInfo);
		if (!std::get<0>(wasCreated))
		{
			m_fxnCallbackShutdown(std::format("{} failed to create process using CreateProcessWrapper | Windows error code {} | ExecId {}", m_strExecType, std::get<1>(wasCreated), m_u32EngineId));
		}

		//Open process handle with flags
		auto pHandle = locked->OpenProcessHandleWrapper(accessFlagsProcess, false, winCreateProcInfo.dwProcessId);
		if (!std::get<0>(pHandle))
		{
			m_fxnCallbackShutdown(std::format("{} failed to get process handle using OpenProcessHandleWrapper | Windows error code {} | ExecId {}", m_strExecType, std::get<1>(pHandle), m_u32EngineId));
		}

		//Open thread handle with flags
		auto tHandle = locked->OpenThreadHandleWrapper(accessFlagsThread, false, winCreateProcInfo.dwThreadId);
		if (!std::get<0>(tHandle))
		{
			m_fxnCallbackShutdown(std::format("{} failed to get thread handle using OpenThreadHandleWrapper | Windows error code {} | ExecId {}", m_strExecType, std::get<1>(tHandle), m_u32EngineId));
		}

		//Allocate PortableExecutable and parse file
		try
		{
			std::shared_ptr<PortableExecutable> pe = std::make_shared<PortableExecutable>(path);
			m_dsProcToPeData.AddValue(winCreateProcInfo.dwProcessId, std::move(pe));
		}
		catch (std::exception& ex)
		{
			m_fxnCallbackShutdown(std::format("{} failed to read in PE file | Exception {} | ExecId {}", m_strExecType, ex.what(), m_u32EngineId));
		}

		m_dsProcIdtoProcHandle.AddValue(winCreateProcInfo.dwProcessId, std::get<0>(pHandle));
		m_dsProcIdtoThreadHandle.AddValue(winCreateProcInfo.dwProcessId, winCreateProcInfo.dwThreadId, std::get<0>(tHandle));
		m_dsProcIdToThreadIds.AddValue(winCreateProcInfo.dwProcessId, winCreateProcInfo.dwThreadId);
		m_dsWinIdstoNum.AddValue(winCreateProcInfo.dwProcessId, winCreateProcInfo.dwThreadId, 1);
		m_dsProcIdOpenThreadHandlesCount.AddValue(winCreateProcInfo.dwProcessId, 1);
		m_dsProcIdCloseThreadHandlesCount.AddValue(winCreateProcInfo.dwProcessId, 0);
	}

	m_spLogger->info(std::format("{} process starting {} | ExecId {}", m_strExecType, cmdLine, m_u32EngineId));

	return std::make_tuple(winCreateProcInfo.dwProcessId, winCreateProcInfo.dwThreadId);
}

//-------------------------------------------
/// <summary>
/// Creates local profile for engine (Called after we create process, we need process id as a key)
/// - Parses through remainder for message data
/// - Stores in a local map, using process id as a key
/// </summary>
/// <param name="path"></param>
/// <param name="args"></param>
/// <param name="cmdLine"></param>
/// <param name="flags"></param>
/// <param name="ids"></param>
/// <param name="data"></param>
//-------------------------------------------
void BaseWindowsEngine::CreateLocalProfile(std::string& path, std::string& args, std::string& cmdLine, unsigned long flags,
	std::tuple<uint32_t, uint32_t>& ids, std::unordered_map<std::string, std::string>& data)
{
	//Allocate profile
	WindowsEngineProfile profile;
	profile.strPath = path;
	profile.strArgs = args;
	profile.strCmdLine = cmdLine;
	profile.ulFlags = flags;

	//Get Timespan
	if (data.find("Timespan") != data.end())
		profile.i64Timespan = std::stoll(data["Timespan"]);

	//Get StartLocation
	if (data.find("StartLocation") != data.end())
		profile.strStartLocation = data["StartLocation"];

	//Get StepsToTake
	if (data.find("StepsToTake") != data.end())
		profile.i64StepsToTake = std::stoll(data["StepsToTake"]);

	//Get DisasmThreadNum
	if (data.find("ThreadsToProcess") != data.end())
		profile.strThreadsToProcess = data["ThreadsToProcess"];

	//Get TakRegSnapshot
	if (data.find("TakRegSnapshot") != data.end())
	{
		if (data["TakRegSnapshot"] == "true")
			profile.bTakeRegSnapshot = true;
		else
			profile.bTakeRegSnapshot = false;
	}

	//Get StorePeb
	if (data.find("StorePeb") != data.end())
	{
		if (data["StorePeb"] == "true")
			profile.bStorePeb = true;
		else
			profile.bStorePeb = false;
	}

	//Get ClearDbgFlag
	if (data.find("ClearDbgFlag") != data.end())
	{
		if (data["ClearDbgFlag"] == "true")
			profile.bClearDbgFlag = true;
		else
			profile.bClearDbgFlag = false;
	}

	//Get MgrId
	if (data.find("MgrId") != data.end())
		profile.u32OwnerId = std::stoul(data["MgrId"]);

	//Get ResId
	if (data.find("ResId") != data.end())
		profile.u32ResultsId = std::stoul(data["ResId"]);

	profile.vecThreadsToProcess = StringHelpers::ParseCsv32bitUnsignedNumerics(profile.strThreadsToProcess);

	if (std::find(
		profile.vecThreadsToProcess.begin(),
		profile.vecThreadsToProcess.end(),
		1) != profile.vecThreadsToProcess.end()
		&&
		profile.vecThreadsToProcess.size() == 1)
	{
		profile.bTrackOnlyMainThread = true;
	}

	std::string regs = "";
	if (data.find("Registers") != data.end())
		regs = data["Registers"];

	if (regs != "")
		profile.vecRegsToFuzz = StringHelpers::ParseCsvIndividualStrings(regs);

	if (data.find("AttackType") != data.end())
		profile.strAttackType = data["AttackType"];

	if (data.find("MutationsPerProcess") != data.end())
		profile.u32MutationsPerProcess = std::stoul(data["MutationsPerProcess"]);

	if (data.find("MutationsPerCycle") != data.end())
		profile.u32MutationsPerCycle = std::stoul(data["MutationsPerCycle"]);

	//Get TraceFunction
	if (data.find("TraceFunction") != data.end())
	{
		if (data["TraceFunction"] == "true")
			profile.bTraceFunction = true;
		else
			profile.bTraceFunction = false;
	}

	m_dsProcIdtoLocalProfile.AddValue(std::get<0>(ids), profile);
}

//-------------------------------------------
/// <summary>
/// Find module offset
/// </summary>
/// <param name="procId"></param>
/// <param name="address"></param>
/// <returns></returns>
//-------------------------------------------
std::tuple<uint64_t, WindowsEngineProfile::ModuleLoadInfo> BaseWindowsEngine::FindModuleOffsetAndName(uint32_t procId, uint64_t address)
{
	auto profile = m_dsProcIdtoLocalProfile.GetValue(procId);
	if (!profile)
		throw std::runtime_error("FindModuleOffsetAndName failed to find local profile for process");

	WindowsEngineProfile::ModuleLoadInfo empty{};
	//Get the upper bound
	auto it = profile.value().mapDllInfo.upper_bound(address);
	if (it == profile.value().mapDllInfo.begin())
	{
		return std::make_tuple(0, empty);
	}
	--it;

	uint64_t offset = address - it->second.u64BaseOfDll;

	return std::make_tuple(offset, it->second);
}

//-------------------------------------------
/// <summary>
/// Gets supported registers for fuzzing
/// </summary>
/// <returns></returns>
//-------------------------------------------
std::vector<std::string> BaseWindowsEngine::GetSupportedX64Registers()
{
	std::vector<std::string> regs = {
		"RAX", 
		"RBX",
		"RCX", 
		"RDX",
		"R8", 
		"R9", 
		"R10", 
		"R11", 
		"R12", 
		"R13", 
		"R14", 
		"R15", 
		"RSP", 
		"RBP", 
		"RSI", 
		"RDI", 
		"RIP" 
	};

	return regs;
}

//-------------------------------------------
/// <summary>
/// Handler for dll load event
/// </summary>
/// <param name="event"></param>
/// <returns></returns>
//-------------------------------------------
uint32_t BaseWindowsEngine::HandlerDllLoad(DEBUG_EVENT& event)
{
	LOAD_DLL_DEBUG_INFO& dllLoadEvent = event.u.LoadDll;

	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerDllLoad failed to find local profile for process");

	++profile.value().u32ModulesActivelyLoaded;
	++profile.value().u32ModulesLoadedTotal;

	auto pHandle = m_dsProcIdtoProcHandle.GetValue(event.dwProcessId);
	if (!pHandle)
		throw std::runtime_error("HandlerDllLoad failed to find handle for process");


	WindowsEngineProfile::ModuleLoadInfo dllInfo;
	auto dllName = ReadModuleName(pHandle.value(), dllLoadEvent.lpImageName, dllLoadEvent.fUnicode);
	dllInfo.strNameInMemory = dllName;
	dllInfo.pBaseOfDll = dllLoadEvent.lpBaseOfDll;
	dllInfo.u64BaseOfDll = reinterpret_cast<uint64_t>(dllLoadEvent.lpBaseOfDll);
	dllInfo.pImageName = dllLoadEvent.lpImageName;
	dllInfo.u64ImageName = reinterpret_cast<uint64_t>(dllLoadEvent.lpImageName);
	dllInfo.u32BinaryDatabaseId = RandomValueHelper::GetRandom32bitNumber();
	profile.value().mapDllInfo[reinterpret_cast<uint64_t>(dllLoadEvent.lpBaseOfDll)] = dllInfo;

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());
	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Handler for dll unload event
/// </summary>
/// <param name="event"></param>
/// <returns></returns>
//-------------------------------------------
uint32_t BaseWindowsEngine::HandlerDllUnload(DEBUG_EVENT& event)
{
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerDllLoad failed to find local profile for process");

	--profile.value().u32ModulesActivelyLoaded;

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());
	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Handler for process creation event
/// </summary>
/// <param name="event"></param>
/// <returns>DBG_CONTINUE</returns>
//-------------------------------------------
uint32_t BaseWindowsEngine::HandlerProcessCreation(DEBUG_EVENT& event)
{
	MetricsRegistry::ProcessesCreated.fetch_add(1, std::memory_order_relaxed);
	HandlerProcessCreationValidateParams(event);
	HandlerProcessCreationUpdateProfile(event);

	m_dsProcIdtoProcessShutdownTriggered.AddValue(event.dwProcessId, false);

	{
		auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
		if (!profile)
			throw std::runtime_error("HandlerProcessCreation failed to find local profile for process");

		auto databaseQueue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		if (auto locked = databaseQueue.value().lock())
		{
			auto moduleStartAddress = FindModuleOffsetAndName(event.dwProcessId, reinterpret_cast<uint64_t>(event.u.CreateProcessInfo.lpStartAddress));
			auto moduleThreadLocalBase = FindModuleOffsetAndName(event.dwProcessId, reinterpret_cast<uint64_t>(event.u.CreateProcessInfo.lpThreadLocalBase));
			SchemaThreadMetadataData resultsData;
			{
				resultsData.m_u32ResultsId = profile.value().u32ResultsId;
				resultsData.m_u32ThreadNum = m_dsWinIdstoNum.GetValue(event.dwProcessId, event.dwThreadId).value();
				resultsData.m_u32ThreadId = event.dwThreadId;
				resultsData.m_u64ThreadAddr = reinterpret_cast<uint64_t>(event.u.CreateProcessInfo.lpStartAddress);
				resultsData.m_u64ThreadAddrOffset = reinterpret_cast<uint64_t>(event.u.CreateProcessInfo.lpStartAddress) - std::get<1>(moduleStartAddress).u64BaseOfDll;
				resultsData.m_u64ThreadBase = reinterpret_cast<uint64_t>(event.u.CreateProcessInfo.lpThreadLocalBase);
				resultsData.m_u32BinaryId = std::get<1>(moduleStartAddress).u32BinaryDatabaseId;
				resultsData.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();
				resultsData.m_bFlushTxn = true;
			}

			//ResultsData
			{
				std::unique_ptr<Job> job = std::make_unique<Job>();
				job->schema = std::move(resultsData);
				locked->Push(std::move(job));
			}
		}
	}

	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Update profile for process creation event
/// - Verify we have a local profile
/// - Bump thread information
/// - Update profile
/// </summary>
/// <param name="event"></param>
/// <returns>void or throws 'runtime_error'</returns>
//-------------------------------------------
void BaseWindowsEngine::HandlerProcessCreationUpdateProfile(DEBUG_EVENT& event)
{
	CREATE_PROCESS_DEBUG_INFO& procCreateEvent = event.u.CreateProcessInfo;

	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerProcessCreation failed to find local profile for process");

	++profile.value().u32ThreadsCreatedTotal;
	++profile.value().u32ThreadsActivelyRunning;
	++profile.value().u32ModulesActivelyLoaded;
	++profile.value().u32ModulesLoadedTotal;

	profile.value().createProcessInfo.pStartAddress = procCreateEvent.lpStartAddress;
	profile.value().createProcessInfo.u64StartAddress = reinterpret_cast<uint64_t>(procCreateEvent.lpStartAddress);
	profile.value().createProcessInfo.pImageBaseAddress = procCreateEvent.lpBaseOfImage;
	profile.value().createProcessInfo.u64ImageBaseAddress = reinterpret_cast<uint64_t>(procCreateEvent.lpBaseOfImage);
	profile.value().createProcessInfo.pTlsBaseAddress = procCreateEvent.lpThreadLocalBase;
	profile.value().createProcessInfo.u64TlsBaseAddress = reinterpret_cast<uint64_t>(procCreateEvent.lpThreadLocalBase);
	profile.value().createProcessInfo.pImageNameAddress = procCreateEvent.lpImageName;
	profile.value().createProcessInfo.u64ImageNameAddress = reinterpret_cast<uint64_t>(procCreateEvent.lpImageName);
	profile.value().createProcessInfo.bIsUnicode = procCreateEvent.fUnicode;

	WindowsEngineProfile::ModuleLoadInfo moduleInfo;
	moduleInfo.pBaseOfDll = procCreateEvent.lpBaseOfImage;
	moduleInfo.u64BaseOfDll = reinterpret_cast<uint64_t>(procCreateEvent.lpBaseOfImage);
	moduleInfo.pImageName = procCreateEvent.lpImageName;
	moduleInfo.u64ImageName = reinterpret_cast<uint64_t>(procCreateEvent.lpImageName);
	moduleInfo.u32BinaryDatabaseId = RandomValueHelper::GetRandom32bitNumber();
	profile.value().mapDllInfo[reinterpret_cast<uint64_t>(procCreateEvent.lpBaseOfImage)] = moduleInfo;

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());
}

//-------------------------------------------
/// <summary>
/// Validation for process creation event
/// - Validate CreateEngineProcess stored threadIds correctly
/// </summary>
/// <param name="event"></param>
/// <returns>void or throws 'runtime_error'</returns>
//-------------------------------------------
void BaseWindowsEngine::HandlerProcessCreationValidateParams(DEBUG_EVENT& event)
{
	auto threadIds = m_dsProcIdToThreadIds.GetValue(event.dwProcessId);
	if (!threadIds)
		throw std::runtime_error("HandlerProcessCreation failed to find initial threadId for process");

	if (threadIds.value().size() != 1)
		throw std::runtime_error("HandlerProcessCreation should only have single threadId for process");

	if (threadIds.value()[0] != event.dwThreadId)
		throw std::runtime_error("HandlerProcessCreation initial thread doesn't match expected");
}

//-------------------------------------------
/// <summary>
/// Handler for process exit event
/// </summary>
/// <param name="event"></param>
/// <returns>DBG_CONTINUE</returns>
//-------------------------------------------
uint32_t BaseWindowsEngine::HandlerProcessExit(DEBUG_EVENT& event)
{
	MetricsRegistry::ProcessesExited.fetch_add(1, std::memory_order_relaxed);

	EXIT_PROCESS_DEBUG_INFO& procExitEvent = event.u.ExitProcess;
	HandlerProcessExitCleanup(event);
	HandlerProcessExitVerifyCleanup(event);
	m_spLogger->info(std::format("{} process exiting with exit code 0x{:X} | ExecId {}", m_strExecType, procExitEvent.dwExitCode, m_u32EngineId));


	m_dsProcIdtoProcessShutdownTriggered.AddValue(event.dwProcessId, true);
	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Cleans up allocated data
/// - Handles closed
/// - Data remove from tracking maps
/// </summary>
/// <param name="event"></param>
/// <returns>void or throws 'runtime_error'</returns>
//-------------------------------------------
void BaseWindowsEngine::HandlerProcessExitCleanup(DEBUG_EVENT& event)
{
	auto isErased = m_dsWinIdstoNum.EraseValue(event.dwProcessId, event.dwThreadId);
	if (!isErased)
		throw std::runtime_error("HandlerProcessExit failed to erase processId/threadIds");

	auto isThreadIdErased = m_dsProcIdToThreadIds.EraseValueOfType_uint32_t(event.dwProcessId, event.dwThreadId);
	if (!isThreadIdErased)
		throw std::runtime_error("HandlerProcessExit failed to erase thread");

	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(event.dwProcessId, event.dwThreadId);
	if (!tHandle)
		throw std::runtime_error("HandlerProcessExit failed to get thread handle");

	auto pHandle = m_dsProcIdtoProcHandle.GetValue(event.dwProcessId);
	if (!pHandle)
		throw std::runtime_error("HandlerProcessExit failed to get process handle");

	auto peData = m_dsProcToPeData.EraseValue(event.dwProcessId);
	if (!peData)
		throw std::runtime_error("HandlerProcessExit failed to erase pe data");

	auto initBpHitHasVal = m_dsProcIdtoInitialBreakPointHit.GetValue(event.dwProcessId);
	if (initBpHitHasVal)
	{
		auto initBpHit = m_dsProcIdtoInitialBreakPointHit.EraseValue(event.dwProcessId);
		if (!initBpHit)
			throw std::runtime_error("HandlerProcessExit failed to erase init bp data");
	}

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto isTHandleClosed = locked->CloseHandleWrapper(tHandle.value());
		if (!std::get<0>(isTHandleClosed))
			m_spLogger->warn("HandlerProcessExit failed to close thread handle, might have been closed by thread exit event");

		auto closenHandles = m_dsProcIdCloseThreadHandlesCount.GetValue(event.dwProcessId);
		if (closenHandles)
			m_dsProcIdCloseThreadHandlesCount.AddValue(event.dwProcessId, ++closenHandles.value());

		m_dsProcIdtoThreadHandle.EraseValue(event.dwProcessId, event.dwThreadId);

		auto isPHandleClosed = locked->CloseHandleWrapper(pHandle.value());
		if (!std::get<0>(isPHandleClosed))
			throw std::runtime_error("HandlerProcessExit failed to close process handle");

		m_dsProcIdtoProcHandle.EraseValue(event.dwProcessId);
	}

	HandlerProcessExitCleanupStaleThreads(event);

	//Erase process information
	auto areThreadIdsErased = m_dsProcIdToThreadIds.EraseValues(event.dwProcessId);
	if (!areThreadIdsErased)
		throw std::runtime_error("HandlerProcessExit failed to erase threadIds");

	m_dsProcIdtoLocalProfile.EraseValue(event.dwProcessId);
}

//-------------------------------------------
/// <summary>
/// Cleans up stale threadIds
/// - Handles closed
/// - Data remove from tracking maps
/// </summary>
/// <param name="event"></param>
/// <returns>void or throws 'runtime_error'</returns>
//-------------------------------------------
void BaseWindowsEngine::HandlerProcessExitCleanupStaleThreads(DEBUG_EVENT& event)
{
	//Thread-Exit should take care of these but want to be sure no handles remian open by accident
	auto ids = m_dsProcIdToThreadIds.GetValue(event.dwProcessId);
	if (ids)
	{
		for (const auto& id : ids.value())
		{
			auto isErased = m_dsWinIdstoNum.EraseValue(event.dwProcessId, id);
			if (!isErased)
				throw std::runtime_error("HandlerProcessExit failed to erase processId/threadIds");

			auto tHandle = m_dsProcIdtoThreadHandle.GetValue(event.dwProcessId, id);
			if (!tHandle)
				throw std::runtime_error("HandlerProcessExit failed to get thread handle");

			if (auto locked = m_wpIOperatingSystem.lock())
			{
				auto isClosed = locked->CloseHandleWrapper(tHandle.value());
				if (!std::get<0>(isClosed))
					throw std::runtime_error("Failed to close thread handle");

				auto closenHandles = m_dsProcIdCloseThreadHandlesCount.GetValue(event.dwProcessId);
				if (closenHandles)
					m_dsProcIdCloseThreadHandlesCount.AddValue(event.dwProcessId, ++closenHandles.value());

				m_dsProcIdtoThreadHandle.EraseValue(event.dwProcessId, event.dwThreadId);
			}
		}
	}
}

//-------------------------------------------
/// <summary>
/// Verifies cleanup
/// </summary>
/// <param name="event"></param>
/// <returns>void or throws 'runtime_error'</returns>
//-------------------------------------------
void BaseWindowsEngine::HandlerProcessExitVerifyCleanup(DEBUG_EVENT& event)
{
	auto closedHandleCount = m_dsProcIdCloseThreadHandlesCount.GetValue(event.dwProcessId);
	if (!closedHandleCount)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup failed to get thread handle close count");

	auto openHandleCount = m_dsProcIdOpenThreadHandlesCount.GetValue(event.dwProcessId);
	if (!openHandleCount)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup failed to get thread handle open count");

	if (closedHandleCount.value() != openHandleCount.value())
		throw std::runtime_error(std::format("HandlerProcessExitVerifyCleanup failed, open count {} != close count {}", openHandleCount.value(), closedHandleCount.value()));

	auto isclosedHandleCountErased = m_dsProcIdCloseThreadHandlesCount.EraseValue(event.dwProcessId);
	if (!isclosedHandleCountErased)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup erase thread handle close count");

	auto iscOpenHandleCountErased = m_dsProcIdOpenThreadHandlesCount.EraseValue(event.dwProcessId);
	if (!iscOpenHandleCountErased)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup erase thread handle open count");

	auto hasThreadIdsValue = m_dsProcIdToThreadIds.GetValue(event.dwProcessId);
	if (hasThreadIdsValue)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup failed to erase threadIds");

	auto hasThreadHandlesValue = m_dsProcIdtoProcHandle.GetValue(event.dwProcessId);
	if (hasThreadHandlesValue)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup failed to erase handles");

	auto hasProfileValue = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (hasProfileValue)
		throw std::runtime_error("HandlerProcessExitVerifyCleanup failed to erase profile");
}

//-------------------------------------------
/// <summary>
/// Handler for thread creation event
/// - Verify we have a local profile
/// - Bump thread information
/// - Add threadId to threadNum mapping
/// - Add threadId to process thread mapping
/// - Update profile
/// </summary>
/// <param name="event"></param>
/// <returns>DBG_CONTINUE</returns>
//-------------------------------------------
uint32_t BaseWindowsEngine::HandlerThreadCreation(DEBUG_EVENT& event)
{
	CREATE_THREAD_DEBUG_INFO& procExitEvent = event.u.CreateThread;

	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerThreadCreation failed to find local profile for process");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto tHandle = locked->OpenThreadHandleWrapper(THREAD_SUSPEND_RESUME | THREAD_SET_CONTEXT | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_TERMINATE, false, event.dwThreadId);
		if (!std::get<0>(tHandle))
		{
			m_spLogger->warn(std::format("{} failed to get thread handle using OpenThreadHandleWrapper, trying more restrictive permissions | Windows error code {} | ExecId {}", m_strExecType, std::get<1>(tHandle), m_u32EngineId));

			tHandle = locked->OpenThreadHandleWrapper(SYNCHRONIZE, false, event.dwThreadId);
			if (!std::get<0>(tHandle))
			{
				m_fxnCallbackShutdown(std::format("{} failed to get thread handle using OpenThreadHandleWrapper | Windows error code {} | ExecId {}", m_strExecType, std::get<1>(tHandle), m_u32EngineId));
			}
		}

		auto openHandles = m_dsProcIdOpenThreadHandlesCount.GetValue(event.dwProcessId);
		if (openHandles)
			m_dsProcIdOpenThreadHandlesCount.AddValue(event.dwProcessId, ++openHandles.value());

		m_dsProcIdtoThreadHandle.AddValue(event.dwProcessId, event.dwThreadId, std::get<0>(tHandle));
	}

	++profile.value().u32ThreadsCreatedTotal;
	++profile.value().u32ThreadsActivelyRunning;

	//Store threadId to threadNum mapping
	m_dsWinIdstoNum.AddValue(event.dwProcessId, event.dwThreadId, profile.value().u32ThreadsCreatedTotal);

	//Add threadId to processId's threadId list
	m_dsProcIdToThreadIds.AddValue(event.dwProcessId, event.dwThreadId);

	{
		auto databaseQueue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
		if (auto locked = databaseQueue.value().lock())
		{
			auto moduleStartAddress = FindModuleOffsetAndName(event.dwProcessId, reinterpret_cast<uint64_t>(event.u.CreateThread.lpStartAddress));
			auto moduleThreadLocalBase = FindModuleOffsetAndName(event.dwProcessId, reinterpret_cast<uint64_t>(event.u.CreateThread.lpThreadLocalBase));
			SchemaThreadMetadataData resultsData;
			{
				resultsData.m_u32ResultsId = profile.value().u32ResultsId;
				resultsData.m_u32ThreadNum = m_dsWinIdstoNum.GetValue(event.dwProcessId, event.dwThreadId).value();
				resultsData.m_u32ThreadId = event.dwThreadId;
				resultsData.m_u64ThreadAddr = reinterpret_cast<uint64_t>(event.u.CreateThread.lpStartAddress);
				resultsData.m_u64ThreadAddrOffset = reinterpret_cast<uint64_t>(event.u.CreateThread.lpStartAddress) - std::get<1>(moduleStartAddress).u64BaseOfDll;
				resultsData.m_u64ThreadBase = reinterpret_cast<uint64_t>(event.u.CreateThread.lpThreadLocalBase);
				resultsData.m_u32BinaryId = std::get<1>(moduleStartAddress).u32BinaryDatabaseId;
				resultsData.m_strCreatedTimestamp = TimeHelper::GetCurrentTimestamp();
				resultsData.m_bFlushTxn = true;
			}

			//ResultsData
			{
				std::unique_ptr<Job> job = std::make_unique<Job>();
				job->schema = std::move(resultsData);
				locked->Push(std::move(job));
			}
		}
	}

	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());

	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Handler for thread exit event
/// </summary>
/// <param name="event"></param>
/// <returns></returns>
//-------------------------------------------
uint32_t BaseWindowsEngine::HandlerThreadExit(
	DEBUG_EVENT& event  //Debug EVENT ref (Windows Type)
)
{
	//Throw if no profile
	auto profile = m_dsProcIdtoLocalProfile.GetValue(event.dwProcessId);
	if (!profile)
		throw std::runtime_error("HandlerThreadExit failed to find local profile for process");

	EXIT_THREAD_DEBUG_INFO& procExitEvent = event.u.ExitThread;


	auto isThreadIdErased = m_dsProcIdToThreadIds.EraseValueOfType_uint32_t(event.dwProcessId, event.dwThreadId);
	if (!isThreadIdErased)
		throw std::runtime_error("HandlerThreadExit failed to erase thread");

	auto isThreadNumErased = m_dsWinIdstoNum.EraseValue(event.dwProcessId, event.dwThreadId);
	if (!isThreadNumErased)
		throw std::runtime_error("HandlerThreadExit failed to erase thread number");

	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(event.dwProcessId, event.dwThreadId);
	if (!tHandle)
		throw std::runtime_error("HandlerThreadExit failed to get thread handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto isClosed = locked->CloseHandleWrapper(tHandle.value());
		if (!std::get<0>(isClosed))
			throw std::runtime_error("Failed to close thread handle");

		m_dsProcIdtoThreadHandle.EraseValue(event.dwProcessId, event.dwThreadId);

		auto closenHandles = m_dsProcIdCloseThreadHandlesCount.GetValue(event.dwProcessId);
		if (closenHandles)
			m_dsProcIdCloseThreadHandlesCount.AddValue(event.dwProcessId, ++closenHandles.value());
	}

	//Reduce active thread count
	--profile.value().u32ThreadsActivelyRunning;

	//Update profile
	m_dsProcIdtoLocalProfile.AddValue(event.dwProcessId, profile.value());

	return DBG_CONTINUE;
}

//-------------------------------------------
/// <summary>
/// Read string from memory as ansi
/// </summary>
/// <param name="hProcess"></param>
/// <param name="lpStringAddress"></param>
/// <returns></returns>
//-------------------------------------------
std::string BaseWindowsEngine::ReadAnsiString(
	HANDLE hProcess,  //HANDLE (Windows Type)
	void* lpStringAddress //Address
)
{
	//Locals
	SIZE_T bytesRead;
	CHAR buffer[1];
	std::string retVal;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		// Read the string character by character until null terminator '\0';
		while (
			std::get<0>(locked->ReadProcessMemoryWrapper(hProcess, lpStringAddress, buffer, sizeof(buffer), &bytesRead)) &&
			buffer[0] != '\0')
		{
			//Build up string
			retVal += buffer[0];
			lpStringAddress = static_cast<char*>(lpStringAddress) + 1; // Move to the next character
		}
	}
	return retVal;
}

//-------------------------------------------
/// <summary>
/// Read current instruction from memory
/// </summary>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="addr"></param>
/// <param name="ctxFlags"></param>
/// <param name="data"></param>
//-------------------------------------------
CONTEXT BaseWindowsEngine::ReadCurrentInstruction(
	uint32_t pId, //Process Id
	uint32_t tId, //Thread Id
	void* addr,   //Address
	uint32_t ctxFlags, //Context flags
	std::vector<uint8_t>& data //Raw data
)
{
	//Throw if no thread handle
	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(pId, tId);
	if (!tHandle)
		throw std::runtime_error("ReadCurrentInstruction failed to get thread handle");

	CONTEXT context = {};
	context.ContextFlags = ctxFlags;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		//Get context
		auto gotContext = locked->GetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(gotContext))
			throw std::runtime_error("ReadCurrentInstruction failed to get thread context");
	}

	//Throw if no process handle
	auto pHandle = m_dsProcIdtoProcHandle.GetValue(pId);
	if (!pHandle)
		throw std::runtime_error("ReadCurrentInstruction failed to get process handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		SIZE_T bytesRead;
		uint8_t opcodeMemBuffer[32];

		auto wasRead = locked->ReadProcessMemoryWrapper(pHandle.value(), addr, data.data(), 32, &bytesRead);
		if (!std::get<0>(wasRead))
			throw std::runtime_error("ReadCurrentInstruction failed at ReadProcessMemoryWrapper, API failed");
		if (32 != bytesRead)
			throw std::runtime_error("ReadCurrentInstruction failed at ReadProcessMemoryWrapper, incorrect byte counts read");
	}

	return context;
}

//-------------------------------------------
/// <summary>
/// Wrapper to read imported function offset, calculate offset
/// </summary>
/// <param name="pId"></param>
/// <param name="rva"></param>
/// <param name="exectuableBase"></param>
/// <returns></returns>
//-------------------------------------------
uint64_t BaseWindowsEngine::ReadImportedFunctionOffest(
	uint32_t pId, //Process Id
	uint32_t rva, //RVA, 32-bit from PE file
	uint64_t exectuableBase //Base Address, 64-bit address from debug exception
)
{
	//Locals
	std::array<uint8_t, 8> byteStorage{};
	SIZE_T bytesRead = 0;
	uint64_t absoluteAddress = 0;

	//Throw if no process handle
	auto pHandle = m_dsProcIdtoProcHandle.GetValue(pId);
	if (!pHandle)
		throw std::runtime_error("ReadImportedFunctionOffest failed to get process handle");

	//Calculate address
	void* addr = reinterpret_cast<void*>(rva + exectuableBase);

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto importAddress = locked->ReadProcessMemoryWrapper(pHandle.value(), addr, &absoluteAddress, 8, &bytesRead);
		if (!std::get<0>(importAddress))
			throw std::runtime_error("ReadImportedFunctionOffest failed at ReadProcessMemoryWrapper, API failed");
		if (8 != bytesRead)
			throw std::runtime_error("ReadImportedFunctionOffest failed at ReadProcessMemoryWrapper, incorrect byte counts read");
		if (0 == absoluteAddress)
			throw std::runtime_error("ReadImportedFunctionOffest failed at ReadProcessMemoryWrapper, absoluteAddress was 0");
	}

	return absoluteAddress;
}

//-------------------------------------------
/// <summary>
/// Read module name, calls subsequent in-memory string readers
/// </summary>
/// <param name="handle"></param>
/// <param name="lpImageName"></param>
/// <param name="isUnicode"></param>
/// <returns></returns>
//-------------------------------------------
std::string BaseWindowsEngine::ReadModuleName(
	HANDLE handle,  //HANDLE (Windows Type)
	void* lpImageName, //Pointer to image name
	bool isUnicode //IsUnicode flag
)
{
	//Localss
	SIZE_T bytesRead = 0;
	std::string dllName = "";
	void* lpStringAddress = nullptr;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		//Pull Address from Guest Memory
		auto wasSuccess = locked->ReadProcessMemoryWrapper(handle, lpImageName, &lpStringAddress, sizeof(void*), &bytesRead);
		if (!std::get<0>(wasSuccess))
			throw std::runtime_error("ReadModuleName failed to read module name");

		// Now read the actual string (Unicode or ANSI)
		if (!isUnicode)
		{
			//Read from memory as Ansi
			dllName = this->ReadAnsiString(handle, lpStringAddress);
		}
		else
		{
			//Read from memory as Unicode
			auto dllNameLong = ReadUnicodeString(handle, lpStringAddress);
			dllName = StringHelpers::ConvertWideStringToString(dllNameLong);
		}

	}
	return dllName;
}

//-------------------------------------------
/// <summary>
/// - Reads PEB
/// </summary>
/// <param name="pHandle"></param>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="atEntry"></param>
/// <returns></returns>
//-------------------------------------------
std::tuple<PEB, void*>  BaseWindowsEngine::ReadPeb(HANDLE pHandle, uint32_t pId, uint32_t tId, bool atEntry = false)
{
	std::tuple<PEB, void*, uint32_t> respNtQuery;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		respNtQuery = locked->ReadPebViaNtQueryWrapper(pHandle);
	}

	//Sanity check to see if NtQuery matches RDI
	if (atEntry)
	{
		std::tuple<PEB, void*, uint32_t> respRdi;

		CONTEXT ctx{ 0 };
		uint32_t contextFlags = CONTEXT_CONTROL | CONTEXT_ALL | CONTEXT_FLOATING_POINT;
		ctx.ContextFlags = contextFlags;
		if (auto locked = m_wpIOperatingSystem.lock())
		{
			ReadThreadContext(pId, tId, ctx);

			if (0 != ctx.Rdi)
			{
				respRdi = locked->ReadPebViaRdiRegister(pHandle, ctx);
			}
		}

		if (std::get<1>(respRdi) != std::get<1>(respNtQuery))
		{
			m_spLogger->warn(std::format("PEB address from NtQuery doesn't match Rdi"));
		}
	}

	return std::make_tuple(std::get<0>(respNtQuery), std::get<1>(respNtQuery));
}

//-------------------------------------------
/// <summary>
/// Read thread context
/// </summary>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="context"></param>
//-------------------------------------------
void BaseWindowsEngine::ReadThreadContext(
	uint32_t pId, //Process Id
	uint32_t tId,  //Thread Id
	CONTEXT& context //CONTEXT reference (Windows Type)
)
{
	//Throw if no thread handle
	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(pId, tId);
	if (!tHandle)
		throw std::runtime_error("ReadThreadContext failed to get thread handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto gotThreadContext = locked->GetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(gotThreadContext))
			throw std::runtime_error("ReadThreadContext failed at GetThreadContextWrapper, API failed");
	}
}

//-------------------------------------------
/// <summary>
/// Read string from memory as unicode/wide
/// </summary>
/// <param name="hProcess"></param>
/// <param name="lpStringAddress"></param>
/// <returns></returns>
//-------------------------------------------
std::wstring BaseWindowsEngine::ReadUnicodeString(
	HANDLE hProcess, //HANDLE (Windows Type)
	void* lpStringAddress //Address
)
{
	//Locals
	SIZE_T bytesRead;
	WCHAR buffer[1];
	std::wstring retVal;

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		// Read the string character by character until null terminator L'\0';
		while (
			std::get<0>(locked->ReadProcessMemoryWrapper(hProcess, lpStringAddress, buffer, sizeof(buffer), &bytesRead))
			&& buffer[0] != L'\0'
			)
		{
			//Build up string
			retVal += buffer[0];
			lpStringAddress = static_cast<wchar_t*>(lpStringAddress) + 1; // Move to the next character
		}
	}
	return retVal;
}

//-------------------------------------------
/// <summary>
/// - Set Breakpoint
/// </summary>
/// <param name="pId"></param>
/// <param name="addr"></param>
//-------------------------------------------
void BaseWindowsEngine::SetBreakPoint(
	uint32_t pId, //Process Id
	void* addr //Address
)
{
	//Locals
	std::array<uint8_t, 1> byteStorage{};
	std::array<uint8_t, 1> byteStorageSanity{};
	SIZE_T bytesRead = 0;
	SIZE_T bytesWritten = 0;
	uint8_t breakPoint = 0xCC;

	//Throw if no process handle
	auto pHandle = m_dsProcIdtoProcHandle.GetValue(pId);
	if (!pHandle)
		throw std::runtime_error("SetBreakPoint failed to get process handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto orgData = locked->ReadProcessMemoryWrapper(pHandle.value(), addr, &byteStorage, 1, &bytesRead);
		if (!std::get<0>(orgData))
			throw std::runtime_error("SetBreakPoint failed at first ReadProcessMemoryWrapper, API failed");
		if (breakPoint == byteStorage[0])
			throw std::runtime_error("SetBreakPoint failed at first ReadProcessMemoryWrapper, BP already at address");
		if (1 != bytesRead)
			throw std::runtime_error("SetBreakPoint failed at first ReadProcessMemoryWrapper, incorrect byte counts read");

		auto bpData = locked->WriteProcessMemoryWrapper(pHandle.value(), addr, &breakPoint, 1, &bytesWritten);
		if (!std::get<0>(bpData))
			throw std::runtime_error("SetBreakPoint failed at WriteProcessMemoryWrapper, API failed");
		if (1 != bytesWritten)
			throw std::runtime_error("SetBreakPoint failed WriteProcessMemoryWrapper, incorrect byte counts written");

		auto currentData = locked->ReadProcessMemoryWrapper(pHandle.value(), addr, &byteStorageSanity, 1, &bytesRead);
		if (!std::get<0>(currentData))
			throw std::runtime_error("SetBreakPoint failed at second ReadProcessMemoryWrapper, API failed");
		if (breakPoint != byteStorageSanity[0])
			throw std::runtime_error("SetBreakPoint failed at second ReadProcessMemoryWrapper, BP not at address");
		if (1 != bytesRead)
			throw std::runtime_error("SetBreakPoint failed at second ReadProcessMemoryWrapper, incorrect byte counts read");

		//std::cout << "(Diag) SetBreakPoint" << std::endl;

		m_dsProcIdAndAddrToBpValue.AddValue(pId, addr, byteStorage[0]);


		if (!m_dsProcIdAndAddrToBpValue.GetValue(pId, addr))
		{
			//std::cout << "(Diag) SetBreakPoint: Fail " << std::endl;;
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Set RIP
/// </summary>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="ctxFlags"></param>
/// <param name="rip"></param>
//-------------------------------------------
void BaseWindowsEngine::SetRip(
	uint32_t pId, //Process Id
	uint32_t tId, //Thread Id
	uint32_t ctxFlags, //Context flags
	uint64_t rip //RIP address
)
{
	//Throw if no thread handle
	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(pId, tId);
	if (!tHandle)
		throw std::runtime_error("SetRip failed to get thread handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		CONTEXT context;

		//Set Context-Flags
		context.ContextFlags = ctxFlags;

		//Get Context
		auto gotThreadContext = locked->GetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(gotThreadContext))
			throw std::runtime_error("SetRip failed at GetThreadContextWrapper, API failed");

		//Set RIP
		context.Rip = rip;

		//Set Context
		auto setThreadContext = locked->SetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(setThreadContext))
			throw std::runtime_error("SetRip failed at SetThreadContextWrapper, API failed");
	}
}

//-------------------------------------------
/// <summary>
/// - Set a register value
/// </summary>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="ctxFlags"></param>
/// <param name="reg"></param>
/// <param name="value"></param>
//-------------------------------------------
void BaseWindowsEngine::SetReg64bitValueFlag(
	uint32_t pId,
	uint32_t tId,
	uint32_t ctxFlags,
	std::string reg,
	uint64_t value
)
{
	//Throw if no thread handle
	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(pId, tId);
	if (!tHandle)
		throw std::runtime_error("SetTrapFlag failed to get thread handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		CONTEXT context;

		//Set Context-Flags
		context.ContextFlags = ctxFlags;

		//Get Context
		auto gotThreadContext = locked->GetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(gotThreadContext))
			throw std::runtime_error("SetTrapFlag failed at GetThreadContextWrapper, API failed");


		if (reg == "RAX")
			context.Rax = value;
		else if (reg == "RBX")
			context.Rbx = value;
		else if (reg == "RCX")
			context.Rcx = value;
		else if (reg == "RDX")
			context.Rdx = value;
		else if (reg == "R8")
			context.R8 = value;
		else if (reg == "R9")
			context.R9 = value;
		else if (reg == "R10")
			context.R10 = value;
		else if (reg == "R11")
			context.R11 = value;
		else if (reg == "R12")
			context.R12 = value;
		else if (reg == "R13")
			context.R13 = value;
		else if (reg == "R14")
			context.R14 = value;
		else if (reg == "R15")
			context.R15 = value;
		else if (reg == "RIP")
			context.Rip = value;
		else if (reg == "RSP")
			context.Rsp = value;
		else if (reg == "RBP")
			context.Rbp = value;
		else if (reg == "RSI")
			context.Rsi = value;
		else if (reg == "RDI")
			context.Rdi = value;
		//TODO: Add rest


		//Set Context
		auto setThreadContext = locked->SetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(setThreadContext))
			throw std::runtime_error("SetTrapFlag failed at SetThreadContextWrapper, API failed");
	}
}

//-------------------------------------------
/// <summary>
/// Set trap flag
/// </summary>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="ctxFlags"></param>
//-------------------------------------------
void BaseWindowsEngine::SetTrapFlag(
	uint32_t pId, //Process Id
	uint32_t tId, //Thread Id
	uint32_t ctxFlags //Context flags
)
{
	//Throw if no thread handle
	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(pId, tId);
	if (!tHandle)
		throw std::runtime_error("SetTrapFlag failed to get thread handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		CONTEXT context;

		//Set Context-Flags
		context.ContextFlags = ctxFlags;

		//Get Context
		auto gotThreadContext = locked->GetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(gotThreadContext))
			throw std::runtime_error("SetTrapFlag failed at GetThreadContextWrapper, API failed");

		//Set EFlags trap bit
		context.EFlags |= 0x100;

		//Set Context
		auto setThreadContext = locked->SetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(setThreadContext))
			throw std::runtime_error("SetTrapFlag failed at SetThreadContextWrapper, API failed");
	}
}

//-------------------------------------------
/// <summary>
/// - Set breakpoint at profiles starting point
/// </summary>
/// <param name="event"></param>
/// <param name="profile"></param>
//-------------------------------------------
void BaseWindowsEngine::SetStartingBreakpoint(
	DEBUG_EVENT& event, //Debug EVENT (Windows Type)
	WindowsEngineProfile& profile //Reference to profile
)
{
	//Get PE data
	auto peData = m_dsProcToPeData.GetValue(event.dwProcessId);

	//If we found PE data
	if (peData)
	{
		//Get IAT
		auto peDataIat = peData.value()->GetImportAddressTable();

		//Search for symbol in IAT
		auto it = std::find_if(
			peDataIat.m_vecEntries.begin(), //IAT begin
			peDataIat.m_vecEntries.end(),   //IAT end
			[&](PortableExecutableData::ImportAddressTableEntryFull& s) //Lambda for vector type
			{
				return StringHelpers::StripAtNull(s.dataImportTable.dataMetadata.strFunctionName) == profile.strStartLocation;
			});

		//If we found symbol, extract rva and calculate address
		if (it != peDataIat.m_vecEntries.end())
		{
			//Pull out values
			auto value = *it;
			auto addr = profile.createProcessInfo.u64ImageBaseAddress;

			//Calculate import address
			auto importedFunctionAddress = ReadImportedFunctionOffest(event.dwProcessId, value.dataMetadata.u32FunctionRva, addr);

			//Set BP at calculated address
			SetBreakPoint(event.dwProcessId, reinterpret_cast<void*>(importedFunctionAddress));
		}
		else if (profile.bTraceFunction)
		{
			throw std::runtime_error("SetStartingBreakpoint failed, TraceFunction was set to 'true' but no symbol was found");
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Checks if we should process event
/// </summary>
/// <param name="event"></param>
/// <param name="profile"></param>
/// <returns></returns>
//-------------------------------------------
bool BaseWindowsEngine::ShouldProcessThreadEvent(DEBUG_EVENT& event, WindowsEngineProfile& profile)
{
	if (
		//If ThreadNum lookup matches ThreadNum from profile
		std::find(
			profile.vecThreadsToProcess.begin(),
			profile.vecThreadsToProcess.end(),
			m_dsWinIdstoNum.GetValue(event.dwProcessId, event.dwThreadId)) != profile.vecThreadsToProcess.end()
		||
		//If profile matches all threads
		std::find(
			profile.vecThreadsToProcess.begin(),
			profile.vecThreadsToProcess.end(),
			ConstAllThreads) != profile.vecThreadsToProcess.end()
		)
	{
		return true;
	}
	else if (profile.bTraceFunction)
	{
		return true;
	}

	return false;
}

//-------------------------------------------
/// <summary>
/// - Transform registers from CONTEXT to vector
/// </summary>
/// <param name="context"></param>
/// <returns></returns>
//-------------------------------------------
std::vector<uint8_t> BaseWindowsEngine::TransformRegisters(CONTEXT& context)
{
	std::unordered_map<std::string, std::string> regsMap;

	regsMap["Rax"] = std::to_string(context.Rax);
	regsMap["Rbx"] = std::to_string(context.Rbx);
	regsMap["Rcx"] = std::to_string(context.Rcx);
	regsMap["Rdx"] = std::to_string(context.Rdx);
	regsMap["Rsp"] = std::to_string(context.Rsp);
	regsMap["Rbp"] = std::to_string(context.Rbp);
	regsMap["Rsi"] = std::to_string(context.Rsi);
	regsMap["Rdi"] = std::to_string(context.Rdi);
	regsMap["R8"] = std::to_string(context.R8);
	regsMap["R9"] = std::to_string(context.R9);
	regsMap["R10"] = std::to_string(context.R10);
	regsMap["R11"] = std::to_string(context.R11);
	regsMap["R12"] = std::to_string(context.R12);
	regsMap["R13"] = std::to_string(context.R13);
	regsMap["R14"] = std::to_string(context.R14);
	regsMap["R15"] = std::to_string(context.R15);
	regsMap["RIP"] = std::to_string(context.Rip);

	regsMap["P1Home"] = std::to_string(context.P1Home);
	regsMap["P2Home"] = std::to_string(context.P2Home);
	regsMap["P3Home"] = std::to_string(context.P3Home);
	regsMap["P4Home"] = std::to_string(context.P4Home);
	regsMap["P5Home"] = std::to_string(context.P5Home);
	regsMap["P6Home"] = std::to_string(context.P6Home);

	regsMap["SegCs"] = std::to_string(context.SegCs);
	regsMap["SegDs"] = std::to_string(context.SegDs);
	regsMap["SegEs"] = std::to_string(context.SegEs);
	regsMap["SegFs"] = std::to_string(context.SegFs);
	regsMap["SegGs"] = std::to_string(context.SegGs);
	regsMap["SegSs"] = std::to_string(context.SegSs);
	regsMap["EFlags"] = std::to_string(context.EFlags);

	regsMap["ContextFlags"] = std::to_string(context.ContextFlags);
	regsMap["MxCsr"] = std::to_string(context.MxCsr);

	regsMap["Dr0"] = std::to_string(context.Dr0);
	regsMap["Dr1"] = std::to_string(context.Dr1);
	regsMap["Dr2"] = std::to_string(context.Dr2);
	regsMap["Dr3"] = std::to_string(context.Dr3);
	regsMap["Dr6"] = std::to_string(context.Dr6);
	regsMap["Dr7"] = std::to_string(context.Dr7);

	regsMap["DebugControl"] = std::to_string(context.DebugControl);
	regsMap["LastBranchToRip"] = std::to_string(context.LastBranchToRip);
	regsMap["LastBranchFromRip"] = std::to_string(context.LastBranchFromRip);
	regsMap["LastExceptionToRip"] = std::to_string(context.LastExceptionToRip);
	regsMap["LastExceptionFromRip"] = std::to_string(context.LastExceptionFromRip);

	regsMap["FltSave_ControlWord"] = std::to_string(context.FltSave.ControlWord);
	regsMap["FltSave.StatusWord"] = std::to_string(context.FltSave.StatusWord);
	regsMap["FltSave.TagWord"] = std::to_string(context.FltSave.TagWord);
	regsMap["FltSave.Reserved1"] = std::to_string(context.FltSave.Reserved1);
	regsMap["FltSave.ErrorOpcode"] = std::to_string(context.FltSave.ErrorOpcode);
	regsMap["FltSave.ErrorOffset"] = std::to_string(context.FltSave.ErrorOffset);
	regsMap["FltSave.ErrorSelector"] = std::to_string(context.FltSave.ErrorSelector);
	regsMap["FltSave.Reserved2"] = std::to_string(context.FltSave.Reserved2);
	regsMap["FltSave.DataOffset"] = std::to_string(context.FltSave.DataOffset);
	regsMap["FltSave.DataSelector"] = std::to_string(context.FltSave.DataSelector);
	regsMap["FltSave.Reserved3"] = std::to_string(context.FltSave.Reserved3);
	regsMap["FltSave.MxCsr"] = std::to_string(context.FltSave.MxCsr);
	regsMap["FltSave.MxCsr_Mask"] = std::to_string(context.FltSave.MxCsr_Mask);
	regsMap["FltSave.FloatRegisters.0.High"] = std::to_string(context.FltSave.FloatRegisters[0].High);
	regsMap["FltSave.FloatRegisters.0.Low"] = std::to_string(context.FltSave.FloatRegisters[0].Low);
	regsMap["FltSave.FloatRegisters.1.High"] = std::to_string(context.FltSave.FloatRegisters[1].High);
	regsMap["FltSave.FloatRegisters.1.Low"] = std::to_string(context.FltSave.FloatRegisters[1].Low);
	regsMap["FltSave.FloatRegisters.2.High"] = std::to_string(context.FltSave.FloatRegisters[2].High);
	regsMap["FltSave.FloatRegisters.2.Low"] = std::to_string(context.FltSave.FloatRegisters[2].Low);
	regsMap["FltSave.FloatRegisters.3.High"] = std::to_string(context.FltSave.FloatRegisters[3].High);
	regsMap["FltSave.FloatRegisters.3.Low"] = std::to_string(context.FltSave.FloatRegisters[3].Low);
	regsMap["FltSave.FloatRegisters.4.High"] = std::to_string(context.FltSave.FloatRegisters[4].High);
	regsMap["FltSave.FloatRegisters.4.Low"] = std::to_string(context.FltSave.FloatRegisters[4].Low);
	regsMap["FltSave.FloatRegisters.5.High"] = std::to_string(context.FltSave.FloatRegisters[5].High);
	regsMap["FltSave.FloatRegisters.5.Low"] = std::to_string(context.FltSave.FloatRegisters[5].Low);
	regsMap["FltSave.FloatRegisters.6.High"] = std::to_string(context.FltSave.FloatRegisters[6].High);
	regsMap["FltSave.FloatRegisters.6.Low"] = std::to_string(context.FltSave.FloatRegisters[6].Low);
	regsMap["FltSave.FloatRegisters.7.High"] = std::to_string(context.FltSave.FloatRegisters[7].High);
	regsMap["FltSave.FloatRegisters.7.Low"] = std::to_string(context.FltSave.FloatRegisters[7].Low);
	regsMap["FltSave.XmmRegisters.0.High"] = std::to_string(context.FltSave.XmmRegisters[0].High);
	regsMap["FltSave.XmmRegisters.0.Low"] = std::to_string(context.FltSave.XmmRegisters[0].Low);
	regsMap["FltSave.XmmRegisters.1.High"] = std::to_string(context.FltSave.XmmRegisters[1].High);
	regsMap["FltSave.XmmRegisters.1.Low"] = std::to_string(context.FltSave.XmmRegisters[1].Low);
	regsMap["FltSave.XmmRegisters.2.High"] = std::to_string(context.FltSave.XmmRegisters[2].High);
	regsMap["FltSave.XmmRegisters.2.Low"] = std::to_string(context.FltSave.XmmRegisters[2].Low);
	regsMap["FltSave.XmmRegisters.3.High"] = std::to_string(context.FltSave.XmmRegisters[3].High);
	regsMap["FltSave.XmmRegisters.3.Low"] = std::to_string(context.FltSave.XmmRegisters[3].Low);
	regsMap["FltSave.XmmRegisters.4.High"] = std::to_string(context.FltSave.XmmRegisters[4].High);
	regsMap["FltSave.XmmRegisters.4.Low"] = std::to_string(context.FltSave.XmmRegisters[4].Low);
	regsMap["FltSave.XmmRegisters.5.High"] = std::to_string(context.FltSave.XmmRegisters[5].High);
	regsMap["FltSave.XmmRegisters.5.Low"] = std::to_string(context.FltSave.XmmRegisters[5].Low);
	regsMap["FltSave.XmmRegisters.6.High"] = std::to_string(context.FltSave.XmmRegisters[6].High);
	regsMap["FltSave.XmmRegisters.6.Low"] = std::to_string(context.FltSave.XmmRegisters[6].Low);
	regsMap["FltSave.XmmRegisters.7.High"] = std::to_string(context.FltSave.XmmRegisters[7].High);
	regsMap["FltSave.XmmRegisters.7.Low"] = std::to_string(context.FltSave.XmmRegisters[7].Low);
	regsMap["FltSave.XmmRegisters.8.High"] = std::to_string(context.FltSave.XmmRegisters[8].High);
	regsMap["FltSave.XmmRegisters.8.Low"] = std::to_string(context.FltSave.XmmRegisters[8].Low);
	regsMap["FltSave.XmmRegisters.9.High"] = std::to_string(context.FltSave.XmmRegisters[9].High);
	regsMap["FltSave.XmmRegisters.9.Low"] = std::to_string(context.FltSave.XmmRegisters[9].Low);
	regsMap["FltSave.XmmRegisters.10.High"] = std::to_string(context.FltSave.XmmRegisters[10].High);
	regsMap["FltSave.XmmRegisters.10.Low"] = std::to_string(context.FltSave.XmmRegisters[10].Low);
	regsMap["FltSave.XmmRegisters.11.High"] = std::to_string(context.FltSave.XmmRegisters[11].High);
	regsMap["FltSave.XmmRegisters.11.Low"] = std::to_string(context.FltSave.XmmRegisters[11].Low);
	regsMap["FltSave.XmmRegisters.12.High"] = std::to_string(context.FltSave.XmmRegisters[12].High);
	regsMap["FltSave.XmmRegisters.12.Low"] = std::to_string(context.FltSave.XmmRegisters[12].Low);
	regsMap["FltSave.XmmRegisters.13.High"] = std::to_string(context.FltSave.XmmRegisters[13].High);
	regsMap["FltSave.XmmRegisters.13.Low"] = std::to_string(context.FltSave.XmmRegisters[13].Low);
	regsMap["FltSave.XmmRegisters.14.High"] = std::to_string(context.FltSave.XmmRegisters[14].High);
	regsMap["FltSave.XmmRegisters.14.Low"] = std::to_string(context.FltSave.XmmRegisters[14].Low);
	regsMap["FltSave.XmmRegisters.15.High"] = std::to_string(context.FltSave.XmmRegisters[15].High);
	regsMap["FltSave.XmmRegisters.15.Low"] = std::to_string(context.FltSave.XmmRegisters[15].Low);

	regsMap["VectorControl"] = std::to_string(context.VectorControl);
	regsMap["VectorRegister.0.High"] = std::to_string(context.VectorRegister[0].High);
	regsMap["VectorRegister.0.Low"] = std::to_string(context.VectorRegister[0].Low);
	regsMap["VectorRegister.1.High"] = std::to_string(context.VectorRegister[1].High);
	regsMap["VectorRegister.1.Low"] = std::to_string(context.VectorRegister[1].Low);
	regsMap["VectorRegister.2.High"] = std::to_string(context.VectorRegister[2].High);
	regsMap["VectorRegister.2.Low"] = std::to_string(context.VectorRegister[2].Low);
	regsMap["VectorRegister.3.High"] = std::to_string(context.VectorRegister[3].High);
	regsMap["VectorRegister.3.Low"] = std::to_string(context.VectorRegister[3].Low);
	regsMap["VectorRegister.4.High"] = std::to_string(context.VectorRegister[4].High);
	regsMap["VectorRegister.4.Low"] = std::to_string(context.VectorRegister[4].Low);
	regsMap["VectorRegister.5.High"] = std::to_string(context.VectorRegister[5].High);
	regsMap["VectorRegister.5.Low"] = std::to_string(context.VectorRegister[5].Low);
	regsMap["VectorRegister.6.High"] = std::to_string(context.VectorRegister[6].High);
	regsMap["VectorRegister.6.Low"] = std::to_string(context.VectorRegister[6].Low);
	regsMap["VectorRegister.7.High"] = std::to_string(context.VectorRegister[7].High);
	regsMap["VectorRegister.7.Low"] = std::to_string(context.VectorRegister[7].Low);
	regsMap["VectorRegister.8.High"] = std::to_string(context.VectorRegister[8].High);
	regsMap["VectorRegister.8.Low"] = std::to_string(context.VectorRegister[8].Low);
	regsMap["VectorRegister.9.High"] = std::to_string(context.VectorRegister[9].High);
	regsMap["VectorRegister.9.Low"] = std::to_string(context.VectorRegister[9].Low);
	regsMap["VectorRegister.10.High"] = std::to_string(context.VectorRegister[10].High);
	regsMap["VectorRegister.10.Low"] = std::to_string(context.VectorRegister[10].Low);
	regsMap["VectorRegister.11.High"] = std::to_string(context.VectorRegister[11].High);
	regsMap["VectorRegister.11.Low"] = std::to_string(context.VectorRegister[11].Low);
	regsMap["VectorRegister.12.High"] = std::to_string(context.VectorRegister[12].High);
	regsMap["VectorRegister.12.Low"] = std::to_string(context.VectorRegister[12].Low);
	regsMap["VectorRegister.13.High"] = std::to_string(context.VectorRegister[13].High);
	regsMap["VectorRegister.13.Low"] = std::to_string(context.VectorRegister[13].Low);
	regsMap["VectorRegister.14.High"] = std::to_string(context.VectorRegister[14].High);
	regsMap["VectorRegister.14.Low"] = std::to_string(context.VectorRegister[14].Low);
	regsMap["VectorRegister.15.High"] = std::to_string(context.VectorRegister[15].High);
	regsMap["VectorRegister.15.Low"] = std::to_string(context.VectorRegister[15].Low);
	regsMap["VectorRegister.16.High"] = std::to_string(context.VectorRegister[16].High);
	regsMap["VectorRegister.16.Low"] = std::to_string(context.VectorRegister[16].Low);
	regsMap["VectorRegister.17.High"] = std::to_string(context.VectorRegister[17].High);
	regsMap["VectorRegister.17.Low"] = std::to_string(context.VectorRegister[17].Low);
	regsMap["VectorRegister.18.High"] = std::to_string(context.VectorRegister[18].High);
	regsMap["VectorRegister.18.Low"] = std::to_string(context.VectorRegister[18].Low);
	regsMap["VectorRegister.19.High"] = std::to_string(context.VectorRegister[19].High);
	regsMap["VectorRegister.19.Low"] = std::to_string(context.VectorRegister[19].Low);
	regsMap["VectorRegister.20.High"] = std::to_string(context.VectorRegister[20].High);
	regsMap["VectorRegister.20.Low"] = std::to_string(context.VectorRegister[20].Low);
	regsMap["VectorRegister.21.High"] = std::to_string(context.VectorRegister[21].High);
	regsMap["VectorRegister.21.Low"] = std::to_string(context.VectorRegister[21].Low);
	regsMap["VectorRegister.22.High"] = std::to_string(context.VectorRegister[22].High);
	regsMap["VectorRegister.22.Low"] = std::to_string(context.VectorRegister[22].Low);
	regsMap["VectorRegister.23.High"] = std::to_string(context.VectorRegister[23].High);
	regsMap["VectorRegister.23.Low"] = std::to_string(context.VectorRegister[23].Low);
	regsMap["VectorRegister.24.High"] = std::to_string(context.VectorRegister[24].High);
	regsMap["VectorRegister.24.Low"] = std::to_string(context.VectorRegister[24].Low);
	regsMap["VectorRegister.25.High"] = std::to_string(context.VectorRegister[25].High);
	regsMap["VectorRegister.25.Low"] = std::to_string(context.VectorRegister[25].Low);

	std::vector<uint8_t> regs = BytesHelper::Serialize(regsMap);
	return regs;
}

//-------------------------------------------
/// <summary>
/// - Used to kill short lived processes
/// </summary>
/// <param name="procId"></param>
/// <param name="ttl"></param>
//-------------------------------------------
void BaseWindowsEngine::TimerKillProcess(uint32_t procId, int64_t ttl)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(ttl));

	auto handle = m_dsProcIdtoProcHandle.GetValue(procId);
	if (handle)
	{
		if (auto locked = m_wpIOperatingSystem.lock())
		{
			auto isTerminated = locked->TerminateProcessWrapper(handle.value(), 1234);
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Unset/Clear breakpoint, restore data
/// </summary>
/// <param name="pId"></param>
/// <param name="addr"></param>
/// <param name="data"></param>
//-------------------------------------------
void BaseWindowsEngine::UnsetBreakPoint(
	uint32_t pId, //Process Id
	void* addr,   //Address to set BP
	uint8_t data  //Original data
)
{
	//Locals
	std::array<uint8_t, 1> byteStorage{};
	std::array<uint8_t, 1> byteStorageSanity{};
	SIZE_T bytesRead = 0;
	SIZE_T bytesWritten = 0;
	uint8_t breakPoint = 0xCC;

	//Throw if no process handle
	auto pHandle = m_dsProcIdtoProcHandle.GetValue(pId);
	if (!pHandle)
		throw std::runtime_error("UnsetBreakPoint failed to get process handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		auto bpData = locked->ReadProcessMemoryWrapper(pHandle.value(), addr, &byteStorageSanity, 1, &bytesRead);
		if (!std::get<0>(bpData))
			throw std::runtime_error("UnsetBreakPoint failed at first ReadProcessMemoryWrapper, API failed");
		if (breakPoint != byteStorageSanity[0])
			throw std::runtime_error("UnsetBreakPoint failed at first ReadProcessMemoryWrapper, BP not at address");
		if (1 != bytesRead)
			throw std::runtime_error("UnsetBreakPoint failed at first ReadProcessMemoryWrapper, incorrect byte counts read");

		auto orgData = locked->WriteProcessMemoryWrapper(pHandle.value(), addr, &data, 1, &bytesWritten);
		if (!std::get<0>(orgData))
			throw std::runtime_error("UnsetBreakPoint failed at WriteProcessMemoryWrapper, API failed");
		if (1 != bytesWritten)
			throw std::runtime_error("UnsetBreakPoint failed WriteProcessMemoryWrapper, incorrect byte counts written");

		auto currentData = locked->ReadProcessMemoryWrapper(pHandle.value(), addr, &byteStorage, 1, &bytesRead);
		if (!std::get<0>(currentData))
			throw std::runtime_error("UnsetBreakPoint failed at second ReadProcessMemoryWrapper, API failed");
		if (data != byteStorage[0])
			throw std::runtime_error("UnsetBreakPoint failed at second ReadProcessMemoryWrapper, data not at address");
		if (1 != bytesRead)
			throw std::runtime_error("UnsetBreakPoint failed at second ReadProcessMemoryWrapper, incorrect byte counts read");

		//std::cout << "(Diag) UnsetBreakPoint" << std::endl;

		m_dsProcIdAndAddrToBpValue.EraseValue(pId, addr);
	}
}

//-------------------------------------------
/// <summary>
/// - Clears trap flag
/// </summary>
/// <param name="pId"></param>
/// <param name="tId"></param>
/// <param name="ctxFlags"></param>
//-------------------------------------------
void BaseWindowsEngine::UnsetTrapFlag(uint32_t pId, uint32_t tId, uint32_t ctxFlags)
{
	//Throw if no thread handle
	auto tHandle = m_dsProcIdtoThreadHandle.GetValue(pId, tId);
	if (!tHandle)
		throw std::runtime_error("SetTrapFlag failed to get thread handle");

	if (auto locked = m_wpIOperatingSystem.lock())
	{
		CONTEXT context;

		//Set Context-Flags
		context.ContextFlags = ctxFlags;

		//Get Context
		auto gotThreadContext = locked->GetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(gotThreadContext))
			throw std::runtime_error("SetTrapFlag failed at GetThreadContextWrapper, API failed");

		//Set EFlags trap bit
		context.EFlags &= ~0x100;

		//Set Context
		auto setThreadContext = locked->SetThreadContextWrapper(tHandle.value(), context);
		if (!std::get<0>(setThreadContext))
			throw std::runtime_error("SetTrapFlag failed at SetThreadContextWrapper, API failed");
	}
}

//-------------------------------------------
/// <summary>
/// - Update profile ids
/// </summary>
/// <param name="oldProcId"></param>
/// <param name="newIds"></param>
//-------------------------------------------
void BaseWindowsEngine::UpdateProfileIds(uint32_t oldProcId, std::tuple<uint32_t, uint32_t> newIds)
{
	//Get profile
	auto profile = m_dsProcIdtoLocalProfile.GetValue(oldProcId);
	if (!profile)
		throw std::runtime_error("UpdateProfileIds failed to find local profile for process");

	m_dsProcIdtoLocalProfile.AddValue(std::get<0>(newIds), profile.value());
}

//-------------------------------------------
/// <summary>
/// - Update runtime profile
/// </summary>
/// <param name="profile"></param>
/// <param name="newIds"></param>
//-------------------------------------------
void BaseWindowsEngine::UpdateProfile(WindowsEngineProfile profile, std::tuple<uint32_t, uint32_t> newIds)
{
	m_dsProcIdtoLocalProfile.AddValue(std::get<0>(newIds), profile);
}

#endif