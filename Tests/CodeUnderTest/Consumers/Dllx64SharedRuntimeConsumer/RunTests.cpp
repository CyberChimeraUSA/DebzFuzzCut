#include <Windows.h>
#include <iostream>

#include "RunTests.h"
#include "../../Dllx64/ABI.h"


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

		HINSTANCE hinst;

		typedef uint32_t(__cdecl* SAY_HELLO)();
		SAY_HELLO sayhello;

		try
		{
			hinst = LoadLibrary(TEXT("Dllx64.dll"));
			if (nullptr == hinst)
			{
				throw(new std::exception("hinst in null"));
			}

			sayhello = (SAY_HELLO)GetProcAddress(hinst, "SayHelloWorldExternal");
			if (nullptr == sayhello)
			{
				throw(new std::exception("SAY_HELLO in null"));
			}

			uint32_t instanceId = (sayhello)();
		}
		catch (std::exception& ex)
		{
			std::cout << ex.what() << std::endl;
		}

		std::cout << "Finished: TestSayHelloWorld" << std::endl;
	}
	else
	{
		std::cout << "Unknown: Nothing Ran" << std::endl;
	}
}