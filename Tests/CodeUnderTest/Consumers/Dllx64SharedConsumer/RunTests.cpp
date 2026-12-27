#include "RunTests.h"
#include "../../Dllx64/ABI.h"
#include "../../../../Headers/Common/Helpers/StringHelper.h"

#include <iostream>
#include <vector>
#include <filesystem>

RunTests::RunTests(std::string test, std::string args)
{
	this->m_strTest = test;
	this->m_strArgs = args;
}

void RunTests::Run()
{

	if (this->TestSayHelloWorld == this->m_strTest)
	{
		std::cout << "Started: TestSayHelloWorld" << std::endl;
		SayHelloWorldExternal();
		std::cout << "Finished: TestSayHelloWorld" << std::endl;
	}
	else if (this->TestEchoString == this->m_strTest)
	{
		std::cout << "Started: TestEchoString" << std::endl;
		EchoStringExternal(m_strArgs.c_str());
		std::cout << "Finished: TestEchoString" << std::endl;
	}
	else if (this->TestSharedFileMapSlaveA_1KB == this->m_strTest)
	{
		std::cout << "Started: "<< this->TestSharedFileMapSlaveA_1KB << std::endl;
		std::vector<std::string> result;
		std::istringstream iss(this->m_strArgs);
		std::string token;

		while (iss >> token)
		{
			result.push_back(token);
		}

		if (result.size() < 4)
		{
			std::cout << "Need 4 Test Args" << std::endl;
			return;
		}

		auto errCode = MappedFileReadWriteExternalSlaveA_1KB(result[0].c_str(), result[1].c_str(), result[2].c_str(), result[3].c_str());

		if(errCode)
		{
			std::cout << "ErrorCode: " << std::to_string(errCode) << std::endl;
		}

		std::cout << "Finished: " << this->TestSharedFileMapSlaveA_1KB << std::endl;
	}
	else if (this->TestSharedFileMapSlaveW_1KB == this->m_strTest)
	{
		std::cout << "Started: " << this->TestSharedFileMapSlaveW_1KB << std::endl;
		std::vector<std::wstring> result;

		auto sstrArgs = StringHelpers::ConvertStringToWideString(this->m_strArgs);
		std::wistringstream iss(sstrArgs);
		std::wstring token;

		while (iss >> token)
		{
			result.push_back(token);
		}

		if (result.size() < 4)
		{
			std::cout << "Need 4 Test Args" << std::endl;
			return;
		}

		auto errCode = MappedFileReadWriteExternalSlaveW_1KB(result[0].c_str(), result[1].c_str(), result[2].c_str(), result[3].c_str());

		if (errCode)
		{
			std::cout << "ErrorCode: " << std::to_string(errCode) << std::endl;
		}

		std::cout << "Finished: " << this->TestSharedFileMapSlaveW_1KB << std::endl;
	}
	else if (this->TestSharedFileMapMasterA_1KB == this->m_strTest)
	{
		std::cout << "Started: " << this->TestSharedFileMapMasterA_1KB << std::endl;
		std::vector<std::string> result;
		std::istringstream iss(this->m_strArgs);
		std::string token;

		while (iss >> token)
		{
			result.push_back(token);
		}

		if (result.size() < 5)
		{
			std::cout << "Need 5 Test Args" << std::endl;
			return;
		}

		auto errCode = MappedFileReadWriteExternalMasterA_1KB(result[0].c_str(), result[1].c_str(), result[2].c_str(), result[3].c_str(), result[4].c_str());

		if (errCode)
		{
			std::cout << "ErrorCode: " << std::to_string(errCode) << std::endl;
		}

		std::cout << "Finished: " << this->TestSharedFileMapMasterA_1KB << std::endl;
	}
	else if (this->TestSharedFileMapMasterW_1KB == this->m_strTest)
	{
		std::cout << "Started: " << this->TestSharedFileMapMasterW_1KB << std::endl;
		std::vector<std::wstring> result;

		auto sstrArgs = StringHelpers::ConvertStringToWideString(this->m_strArgs);
		std::wistringstream iss(sstrArgs);
		std::wstring token;

		while (iss >> token)
		{
			result.push_back(token);
		}

		if (result.size() < 5)
		{
			std::cout << "Need 5 Test Args" << std::endl;
			return;
		}

		auto errCode = MappedFileReadWriteExternalMasterW_1KB(result[0].c_str(), result[1].c_str(), result[2].c_str(), result[3].c_str(), result[4].c_str());

		if (errCode)
		{
			std::cout << "ErrorCode: " << std::to_string(errCode) << std::endl;
		}

		std::cout << "Finished: " << this->TestSharedFileMapMasterW_1KB << std::endl;
	}
	else if (this->TestPathManipulationSimpleEvenOdd == this->m_strTest)
	{
		std::cout << "Started: " << this->TestPathManipulationSimpleEvenOdd << std::endl;
		std::vector<std::string> result;
		std::istringstream iss(this->m_strArgs);
		std::string token;

		while (iss >> token)
		{
			result.push_back(token);
		}

		if (result.size() < 2)
		{
			std::cout << "Need 2 Test Args" << std::endl;
			return;
		}

		bool wasSuccess = PathManipulationSimpleEvenOddPathChangeExternal(result[0].c_str(), atoi(result[1].c_str()));

		if (!wasSuccess)
		{
			std::cout << "Failed" << std::endl;
		}

		std::cout << "Finished: " << this->TestPathManipulationSimpleEvenOdd << std::endl;
	}
	else
	{
		std::cout << "Unknown: Nothing Ran" << std::endl;
	}
}