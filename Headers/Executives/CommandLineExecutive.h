#ifndef COMMAND_LINE
#define COMMAND_LINE

#include "../Interfaces/IExecutive.h"
#include "../Common/Data/ConstantsData.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <iostream>
#include <thread>
#include <functional>
#include <barrier>

class CommandLineExecutive : public IExecutive
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------
	uint32_t m_u32ExecId = ConstRootExecId;

	const std::string m_strExecType = "CommandLineExecutive";
	std::string m_strTimeCreated;

	std::barrier<> m_barSyncPoint;
	std::function<void(std::string)> m_fxnCallbackShutdown;
	std::jthread m_jtInputManager;

	std::shared_ptr<spdlog::logger> m_spLogger;

	//---------------------------------
	// Private Functions
	//---------------------------------
	void InputManager(std::stop_token st);

public:
	//---------------------------------
	// Special Functions
	//---------------------------------
	virtual ~CommandLineExecutive();
	explicit CommandLineExecutive(std::function<void(std::string)> shutdown);

	//---------------------------------
	// Public Functions
	//---------------------------------
	virtual std::string GetCreatedTime() override;
	virtual void Start() override;
	virtual void Stop() override;
};

#endif