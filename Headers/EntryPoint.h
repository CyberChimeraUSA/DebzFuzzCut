#ifndef ENTRY_POINT
#define ENTRY_POINT

#include "Executives/CommandLineExecutive.h"
#include "Executives/ErrorExecutive.h"
#include "Executives/ConfigExecutive.h"
#include "Executives/DatabaseExecutive.h"
#include "Executives/DisasmExecutive.h"

#include <string>
#include <memory>
#include <format>
#include <iostream>

class EntryPoint
{
private:
	//---------------------------------
	// Private Data Structures
	//---------------------------------
	std::string m_strType; //TODO: Doesn't do anything now but maybe in future if we compile as a consumable library
	std::string m_strConfigOperationsPath;
	std::string m_strConfigSystemPath;

	std::mutex m_mtxShutdownLock;
	std::condition_variable m_cvShutdownReady;
	std::atomic<bool> m_atmbShutdownTriggered{ false };

	std::unique_ptr<CommandLineExecutive> m_upCommandLineExecutive;
	std::unique_ptr<ErrorExecutive> m_upErrorExecutive;
	std::unique_ptr<ConfigExecutive> m_upConfigExecutive;
	std::unique_ptr<DatabaseExecutive> m_upDatabaseExecutive;
	std::unique_ptr<DisasmExecutive> m_upDisasmExecutive;

	//---------------------------------
	// Private Functions
	//---------------------------------
	void AllocateExecutives();
	void AddSpineEntry();
	void DeployEngines();
	void FreeExecutives();
	void StartExecutives();
	void StopExecutives();
	void ShutdownCallback(std::string reason);

public:
	//---------------------------------
	// Special Functions
	//---------------------------------
	EntryPoint(std::string& type, std::string& cfgPath, std::string& cfgSystemPath);
	~EntryPoint();

	//---------------------------------
	// Public Functions
	//---------------------------------
	void RunApp();
	void StopApp(std::string& reason);


};

#endif