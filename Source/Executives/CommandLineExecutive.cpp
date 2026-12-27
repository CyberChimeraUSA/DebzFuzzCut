#include "../../Headers/Executives/CommandLineExecutive.h"
#include "../../Headers/Common/Helpers/TimeHelper.h"
#include "../../Headers/DataStore/ExecutiveRegistry.h"

//-------------------------------------------
/// <summary>
/// Constructor
/// - Stores shutdown callback
/// </summary>
//-------------------------------------------
CommandLineExecutive::CommandLineExecutive(std::function<void(std::string)> shutdown)
	:m_fxnCallbackShutdown(std::move(shutdown))
	,m_barSyncPoint(2)
{
	//Created time
	m_strTimeCreated = TimeHelper::GetCurrentTimestamp();
	m_spLogger = spdlog::get("EngineLog");
	if (!m_spLogger)
		throw std::runtime_error("Logger not configured");

	//Log
	m_spLogger->info(std::format("{} was created at {} | ExecId {}", m_strExecType, m_strTimeCreated, m_u32ExecId));
	
	//Add metrics
	OperationsRegistry::ExecsCreated.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// Destructor
/// - Triggers management thread to stop
/// </summary>
//-------------------------------------------
CommandLineExecutive::~CommandLineExecutive()
{
	//Stop management thread
	Stop();

	//Log and free logger
	m_spLogger->info(std::format("{} was destroyed at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
	m_spLogger.reset();

	//Add metrics
	OperationsRegistry::ExecsCreated.EraseValueOfType_string(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Get created time
/// </summary>
/// <returns></returns>
//-------------------------------------------
std::string CommandLineExecutive::GetCreatedTime()
{
	return m_strTimeCreated;
}

//-------------------------------------------
/// <summary>
/// - Input manager
/// </summary>
/// <param name="st"></param>
//-------------------------------------------
void CommandLineExecutive::InputManager(std::stop_token st)
{
	m_barSyncPoint.arrive_and_wait();

	while (!st.stop_requested())
	{
		std::cout << "Cli Controls" << std::endl;
		std::cout << "  Status/S/s/status....... Get Status" << std::endl;
		std::cout << "  Metrics/M/m/metrics..... Get Metrics" << std::endl;
		std::cout << "  Exit/E/e/exit........... Exit" << std::endl;

		std::cout << "Input> ";
		std::string input;
		std::cin >> input;

		if (input == "Exit" || input == "E" || input == "e" || input == "exit")
		{
			std::cout << "Stopping........" << std::endl;
			m_fxnCallbackShutdown("CommandLine triggered a shutdown");
			break;
		}
		else if (input == "Metrics" || input == "M" || input == "m" || input == "metrics")
		{
			std::cout << "-----------------------------" << std::endl;
			std::cout << "-----   Metrics Dump   ------" << std::endl;
			std::cout << "-----------------------------" << std::endl;

			auto createdExecs = OperationsRegistry::ExecsCreated.GetValues();
			auto runningExecs = OperationsRegistry::ExecsRunning.GetValues();
			auto createdMgrs = OperationsRegistry::MgrsCreated.GetValues();
			auto runningMgrs = OperationsRegistry::MgrsRunning.GetValues();

			std::cout << "Created Executives" << std::endl;
			for (const auto& [key, value] : createdExecs)
			{
				std::cout << std::format("Id: 0x{:0x} ({})", key, key) << std::endl;
				for (const auto& execType : value)
				{
					std::cout << std::format("  - {}", execType) << std::endl;
				}
			}
			std::cout << std::endl;

			std::cout << "Created Managers" << std::endl;
			for (const auto& [key, value] : createdMgrs)
			{
				std::cout << std::format("Id: 0x{:0x} ({})", key,key) << std::endl;
				for (const auto& mgrType : value)
				{
					std::cout << std::format("  - {}", mgrType) << std::endl;
				}
			}
			std::cout << std::endl;
			std::cout << "-----------------------------" << std::endl;


			std::cout << "Running Executives" << std::endl;
			for (const auto& [key, value] : runningExecs)
			{
				std::cout << std::format("Id: 0x{:0x} ({})", key, key) << std::endl;
				for (const auto& execType : value)
				{
					std::cout << std::format("  - {}", execType) << std::endl;
				}
			}
			std::cout << std::endl;

			std::cout << "Running Managers" << std::endl;
			for (const auto& [key, value] : runningMgrs)
			{
				std::cout << std::format("Id: 0x{:0x} ({})", key, key) << std::endl;
				for (const auto& mgrType : value)
				{
					std::cout << std::format("  - {}", mgrType) << std::endl;
				}
			}
			std::cout << std::endl;
			std::cout << std::endl;
		}
	}
}

//-------------------------------------------
/// <summary>
/// - Start input manager
/// </summary>
//-------------------------------------------
void CommandLineExecutive::Start()
{
	m_spLogger->info(std::format("{} was started at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

	//Start manager
	m_jtInputManager = std::jthread([&](std::stop_token st) { InputManager(st); });

	//Wait until threads allocated
	m_barSyncPoint.arrive_and_wait();

	//Add metrics
	OperationsRegistry::ExecsRunning.AddValue(m_u32ExecId, m_strExecType);
}

//-------------------------------------------
/// <summary>
/// - Stop input manager
/// </summary>
//-------------------------------------------
void CommandLineExecutive::Stop()
{
	//Stop thread
	if (m_jtInputManager.joinable())
	{
		m_spLogger->info(std::format("{} triggered stop at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));
		m_jtInputManager.request_stop();
		std::cout << "CommandLine stop requested, enter any key........." << std::endl;
		m_jtInputManager.join();
		m_spLogger->info(std::format("{} was stopped at {} | ExecId {}", m_strExecType, TimeHelper::GetCurrentTimestamp(), m_u32ExecId));

		//Add metrics
		OperationsRegistry::ExecsRunning.EraseValueOfType_string(m_u32ExecId, m_strExecType);
	}
}
