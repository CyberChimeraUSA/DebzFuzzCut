#include "../Headers/EntryPoint.h"
#include "../Headers/Interfaces/IOperatingSystem.h"
#include "../Headers/Managers/MapThreadsManager.h"
#include "../Headers/Managers/MapFunctionsManager.h"
#include "../Headers/Managers/FuzzThreadsManager.h"
#include "../Headers/DataStore/ConfigRegistry.h"

#if defined (_WIN32) || defined(_WIN64)
#include "../Headers/Common/Apis/WindowsApi.h"
#include "../Headers/Engine/ReconWindowsEngine.h"
#include "../Headers/Engine/FuzzWindowsEngine.h"
#elif defined(__linux__)
#include "../Headers/Common/Apis/LinuxApi.h"
#endif

//-------------------------------------------
/// <summary>
/// Constructor
/// - Allocates executives
/// - Drives log configuration
/// </summary>
/// <param name="type"></param>
/// <param name="cfgOpsPath"></param>
/// <param name="cfgSystemPath"></param>
/// <param name="bypassCmdLine"></param>
//-------------------------------------------
EntryPoint::EntryPoint(
	std::string& type, 
	std::string& cfgOpsPath, 
	std::string& cfgSystemPath
)
	:m_strType(type)
	,m_strConfigOperationsPath(cfgOpsPath)
	,m_strConfigSystemPath(cfgSystemPath)
{
	//Allocate/Validate/Configure ConfigExecutive
	m_upConfigExecutive = std::make_unique<ConfigExecutive>(cfgOpsPath, cfgSystemPath);
	m_upConfigExecutive->ValidateAllSettings();
	m_upConfigExecutive->ConfigureLogs();

	//Write logger, must do after config execttive allocation
	auto logger = spdlog::get("EngineLog");
	logger->info(std::format("Application starting up"));

	AllocateExecutives();
}

//-------------------------------------------
/// <summary>
/// Destructor
/// - Frees executives
/// - Shutsdown logger
/// </summary>
//-------------------------------------------
EntryPoint::~EntryPoint()
{
	FreeExecutives();

	spdlog::shutdown();
}

//-------------------------------------------
/// <summary>
/// - Allocate executives
/// </summary>
//-------------------------------------------
void EntryPoint::AllocateExecutives()
{
	//Allocate ErrorExecutive
	m_upErrorExecutive = std::make_unique<ErrorExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });

	//Allocate (conditionally) CommandLineExecutive if running as a CLI app
	if ("CLI" == m_strType)
		m_upCommandLineExecutive = std::make_unique<CommandLineExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });

	//Allocate DatabaseExecutive
	m_upDatabaseExecutive = std::make_unique<DatabaseExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });

	//Allocate DisasmExecutive
	m_upDisasmExecutive = std::make_unique<DisasmExecutive>([this](std::string reason) { ShutdownCallback(std::move(reason)); });
}

//-------------------------------------------
/// <summary>
/// - Add spine entry
/// </summary>
//-------------------------------------------
void EntryPoint::AddSpineEntry()
{
	//Get database queue
	auto databaseQueue = MessageTransactionQueueRegistry::GetQueue("DatabaseExecutive", ConstRootExecId);
	if (auto locked = databaseQueue.value().lock())
	{
		//Build spine model
		SchemaSpineData spineData;
		{
			spineData.m_u32RunId = ConfigRegistry::GetSystemDatabaseSettings().m_u32RunId;
			spineData.m_strRunType = m_strType;
			spineData.m_strRunName = "";
			spineData.m_bFlushTxn = true; //Force txn to flush immediately
		}

		//Write to queue
		{
			std::unique_ptr<Job> job = std::make_unique<Job>();
			job->schema = std::move(spineData);
			locked->Push(std::move(job));
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Deploy engines
/// </summary>
//-------------------------------------------
void EntryPoint::DeployEngines()
{
	auto logger = spdlog::get("EngineLog");

	//OS specific configurations
#if defined (_WIN32) || defined(_WIN64)
	std::shared_ptr<IOperatingSystem> m_spIOperatingSystem = std::make_shared<WindowsApi>();
	std::unique_ptr<ReconWindowsEngine> m_upReconWindowsEngine;
	std::unique_ptr<FuzzWindowsEngine> m_upFuzzWindowsEngine;
#elif defined(__linux__)
	std::shared_ptr<IOperatingSystem> m_spIOperatingSystem = std::make_shared<LinuxApi>();
#endif

	//Allocate Engine
	auto engineType = m_upConfigExecutive->ExpectedConfigOperationType();
	if (engineType == "ATTACK")
	{
		std::cout << "TODO ATTACK" << std::endl;
	}
	else if (engineType == "RECON")
	{
#if defined(_WIN32) || defined(_WIN64)
		m_upReconWindowsEngine = std::make_unique<ReconWindowsEngine>(m_spIOperatingSystem, [this](std::string reason) { ShutdownCallback(std::move(reason)); });
		m_upReconWindowsEngine->GetCreatedTime();
		m_upReconWindowsEngine->Start();
#elif defined(__linux__)
		std::cout << "TODO RECON" << std::endl;
#endif
	}
	else if (engineType == "EXPLORE")
	{
		std::cout << "TODO EXPLORE" << std::endl;
	}

	//Managers
	std::vector<std::unique_ptr<IManager>> upManagers;

	auto opSettings = ConfigRegistry::GetExecutiveOperatorSettings();

	//Allocate/Start Managers
	for (const auto& settings : opSettings)
	{
		for (const auto& profile : settings.m_dataManagerOptions.m_dataProfiles)
		{
			if ("RECON_MAP_THREADS" == profile.m_strProfileType)
			{
				auto upMapThreadsManager = std::make_unique<MapThreadsManager>([this](std::string reason) { ShutdownCallback(std::move(reason)); }, settings);
				upMapThreadsManager->Start();

				upManagers.push_back(std::move(upMapThreadsManager));
			}
			if ("RECON_MAP_FUNCTIONS" == profile.m_strProfileType)
			{
				auto upMapFunctionsManager = std::make_unique<MapFunctionsManager>([this](std::string reason) { ShutdownCallback(std::move(reason)); }, settings);
				upMapFunctionsManager->Start();

				upManagers.push_back(std::move(upMapFunctionsManager));
			}
			else if ("ATTACK_FUZZ_REGISTERS" == profile.m_strProfileType)
			{
				auto upFuzzThreadsManager = std::make_unique<FuzzThreadsManager>([this](std::string reason) { ShutdownCallback(std::move(reason)); }, settings);
				upFuzzThreadsManager->Start();

				upManagers.push_back(std::move(upFuzzThreadsManager));
			}
		}
	}

	//Wait for shutdown event
	std::unique_lock lock(m_mtxShutdownLock);
	m_cvShutdownReady.wait(lock, [this] { return m_atmbShutdownTriggered.load(); });

	logger->info(std::format("Application shutting down"));

	//Clean static settings
	ConfigRegistry::DeleteExecutiveOperatorSettings();

	//Stop/Free managers
	for (auto& managers : upManagers)
	{
		managers->Stop();
		managers.reset();
	}

#if defined (_WIN32) || defined(_WIN64)
	//Stop/Free Recon engine
	if (m_upReconWindowsEngine)
	{
		m_upReconWindowsEngine->Stop();
		m_upReconWindowsEngine.reset();
	}
#endif
}

//-------------------------------------------
/// <summary>
/// - Free executives
/// </summary>
//-------------------------------------------
void EntryPoint::FreeExecutives()
{
	//Free DisasmExecutive
	m_upDisasmExecutive.reset();

	//Free DatabaseExecutive
	m_upDatabaseExecutive.reset();

	//Free ConfigExecutive
	m_upConfigExecutive.reset();

	//Free ErrorExecutive
	m_upErrorExecutive.reset();

	//Free (conditionally) CommandLineExecutive
	if ("CLI" == m_strType)
		m_upCommandLineExecutive.reset();
}

//-------------------------------------------
/// <summary>
/// - Starts executives
/// </summary>
//-------------------------------------------
void EntryPoint::RunApp()
{
	auto logger = spdlog::get("EngineLog");
	
	StartExecutives();
	AddSpineEntry();
	DeployEngines();
	StopExecutives();
}

//-------------------------------------------
/// <summary>
/// - Callback routine for shutdown
/// </summary>
/// <param name="reason"></param>
//-------------------------------------------
void EntryPoint::ShutdownCallback(std::string reason)
{
	auto logger = spdlog::get("EngineLog");
	logger->info(std::format("Shutdown callback triggered: {}", reason));

	//Store and trigger shutdown
	m_atmbShutdownTriggered.store(true);
	m_cvShutdownReady.notify_all();
}

//-------------------------------------------
/// <summary>
/// - Start executives
/// </summary>
//-------------------------------------------
void EntryPoint::StartExecutives()
{
	//Start ErrorExecutive
	m_upErrorExecutive->Start();

	//Start (conditionally) CommandLineExecutive
	if ("CLI" == m_strType)
		m_upCommandLineExecutive->Start();

	//Start DatabaseExecutive
	m_upDatabaseExecutive->Start();

	//Start DisasmExecutive
	m_upDisasmExecutive->Start();
}

//-------------------------------------------
/// <summary>
/// - Stop executives
/// </summary>
//-------------------------------------------
void EntryPoint::StopExecutives()
{
	//Stop DisasmExecutive
	m_upDisasmExecutive->Stop();

	//Stop DatabaseExecutive
	m_upDatabaseExecutive->Stop();

	//Stop (conditionally) CommandLineExecutive
	if ("CLI" == m_strType)
		m_upCommandLineExecutive->Stop();

	//Stop ErrorExecutive
	m_upErrorExecutive->Stop();
}

//-------------------------------------------
/// <summary>
/// - Stop application
/// </summary>
/// <param name="reason"></param>
//-------------------------------------------
void EntryPoint::StopApp(std::string& reason)
{
	ShutdownCallback(reason);
}