#include <iostream>
#include <regex>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <thread>

#include "../Headers/AgnosticTestCode/AgnosticTestCode.h"
#if defined (_WIN32) || defined(_WIN64)
#include "../Headers/WindowsTestCode/WindowsTestCode.h"
extern "C" void DummyFunctionNoArgVoidRet();
extern "C" int DummyFunctionSingleArgIntRet(const char* userMessage);
extern "C" void DummyFunctionMixedArgsVoidRet(int a, long long b, int c, long long d, int e, long long f);
extern "C" void DummyFunctionMixedArgsVoidRetCaller();

extern "C" void DummyFunctionNoArgVoidRetViaOrdinal();
extern "C" int DummyFunctionSingleArgIntRetViaOrdinal(const char* userMessage);
extern "C" void DummyFunctionMixedArgsVoidRetViaOrdinal(int a, long long b, int c, long long d, int e, long long f);
extern "C" void DummyFunctionMixedArgsVoidRetViaOrdinalCaller();

#elif defined(__linux__)
#include "../Headers/LinuxTestCode/LinuxTestCode.h"
#endif


#if defined (_WIN32) || defined(_WIN64)
std::vector<std::string> vecAllowedTests{
	"AgnosticTest_Helloworld",
	"WindowsTest_Assembly_Helloworld_MessageBox",
	"WindowsTest_Assembly_Helloworld_ViaOrdinal_MessageBox",
	"WindowsTest_Assembly_Helloworld_CustomMessageBox",
	"WindowsTest_Assembly_Helloworld_ViaOrdinal_CustomMessageBox",
	"WindowsTest_Assembly_Helloworld_MixedArgs",
	"WindowsTest_Assembly_Helloworld_ViaOrdinal_MixedArgs",
	"WindowsTest_Assembly_Helloworld_MixedArgs_Indirect",
	"WindowsTest_Assembly_Helloworld_ViaOrdinal_MixedArgs_Indirect",
	"WindowsTest_Helloworld",
	"WindowsTest_ImportedHelloworld"
};
#elif defined(__linux__)
std::vector<std::string> vecAllowedTests{ "AgnosticTest_Helloworld","LinuxTest_Helloworld" };
#endif

using namespace std;

int main(int argc, char* argv[])
{
	cout << "Hello CodeUnderTestV2: " << argv[0] << endl;
	//DummyFunctionNoArgVoidRet();
	// Matches things like: --name=value  or  -v (a flag with no value)
	std::regex kv_pattern(R"(^--([A-Za-z0-9_-]+)=(.*)$)");
	std::regex flag_pattern(R"(^-([A-Za-z0-9_-]+)$)");

	std::map<std::string, std::string> options;
	std::vector<std::string> flags;
	std::vector<std::string> positional;

	for (int i = 1; i < argc; ++i) {
		std::string arg = argv[i];
		std::smatch match;

		if (std::regex_match(arg, match, kv_pattern)) {
			// e.g. --output=file.txt -> key="output", value="file.txt"
			options[match[1].str()] = match[2].str();
		}
		else if (std::regex_match(arg, match, flag_pattern)) {
			// e.g. -v -> flags: ["v"]
			flags.push_back(match[1].str());
		}
		else {
			// anything that doesn't look like a flag/option
			positional.push_back(arg);
		}
	}

	std::cout << "Options:\n";
	for (const auto& [key, value] : options) {
		std::cout << "  " << key << " = " << value << "\n";
	}

	std::cout << "Flags:\n";
	for (const auto& f : flags) {
		std::cout << "  -" << f << "\n";
	}

	std::cout << "Positional args:\n";
	for (const auto& p : positional) {
		std::cout << "  " << p << "\n";
	}

	if (argc == 1)
	{
		cout << "No args, exiting...... " << endl;
		return 0;
	}
	else
	{

		if (options.end() != options.find("test"))
		{
			auto it = std::find_if(
				vecAllowedTests.begin(),
				vecAllowedTests.end(),
				[&](std::string& s)
				{
					return s == options["test"];
				});

			if (it != vecAllowedTests.end())
			{
#if defined (_WIN32) || defined(_WIN64)
				auto test = options["test"].find("Windows");
				if (options["test"].find("Windows") != std::string::npos)
				{
					WindowsTestCode testCode;

					if (options["test"] == "WindowsTest_Helloworld")
					{
						testCode.WindowsTest_Helloworld();
					}
					else if (options["test"] == "WindowsTest_ImportedHelloworld")
					{
						testCode.WindowsTest_ImportedHelloworld();
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_MessageBox")
					{
						DummyFunctionNoArgVoidRet();
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_ViaOrdinal_MessageBox")
					{
						DummyFunctionNoArgVoidRetViaOrdinal();
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_CustomMessageBox")
					{
						DummyFunctionSingleArgIntRet("Custom message for message box");
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_ViaOrdinal_CustomMessageBox")
					{
						DummyFunctionSingleArgIntRetViaOrdinal("Custom message for message box via ordinal");
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_MixedArgs")
					{
						DummyFunctionMixedArgsVoidRet(1, 2, 3, 4, 5, 6);
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_ViaOrdinal_MixedArgs")
					{
						DummyFunctionMixedArgsVoidRetViaOrdinal(1, 2, 3, 4, 5, 6);
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_MixedArgs_Indirect")
					{
						DummyFunctionMixedArgsVoidRetCaller();
					}
					else if (options["test"] == "WindowsTest_Assembly_Helloworld_ViaOrdinal_MixedArgs_Indirect")
					{
						DummyFunctionMixedArgsVoidRetViaOrdinalCaller();
					}
				}
				else
				{
					AgnosticTestCode testCode;

					if (options["test"] == "WindowsTest_Helloworld")
					{
						testCode.AgnosticTest_Helloworld();
					}
				}
#elif defined(__linux__)

				if (options["test"].find("Linux") != std::string::npos)
				{
					LinuxTestCode testCode;

					if (options["test"] == "LinuxTest_Helloworld")
					{
						testCode.LinuxTest_Helloworld();
					}
				}
				else
				{
					AgnosticTestCode testCode;

					if (options["test"] == "WindowsTest_Helloworld")
					{
						testCode.AgnosticTest_Helloworld();
					}
				}
#endif
			}
			else
			{
				cout << "Test not valid and/or not found...... " << endl;
				return 0;
			}
		}


		if (options.end() != options.find("keep_alive"))
		{
			if ("true" == options["keep_alive"])
			{
				while (true)
				{
					cout << "Keeping Alive, Sleeping 1 Second ...... " << endl;
					std::this_thread::sleep_for(std::chrono::seconds(1));
				}
			}
		}

		return 0;
	}
}
