#include <iostream>
#include <thread>

extern "C" void DummyFunctionNoArgVoidRet();
extern "C" int DummyFunctionSingleArgIntRet(const char* userMessage);
extern "C" void DummyFunctionMixedArgsVoidRet(int a, long long b, int c, long long d, int e, long long f);
extern "C" void DummyFunctionMixedArgsVoidRetCaller();


///////////////////////////////////////////////////////////
/// <summary>
///  CMD -> Path TestNum TestArg Exit
/// </summary>
/// <param name="argc"></param>
/// <param name="argv"></param>
/// <returns></returns>
///////////////////////////////////////////////////////////
int main(int argc, char* argv[])
{
	bool keepAlive = false;
	std::string test = "";
	std::string testArgs = "";

	std::cout << "[Consumer] Consumer Assemblyx64 " << std::endl;
	try
	{
		if (1 == argc)
		{
			std::cout << "[Consumer] No Arg, Skipping All" << std::endl;
			return 0;
		}

		try
		{
			keepAlive = atoi(argv[1]);
		}
		catch (std::exception& ex)
		{
			std::cout << ex.what() << std::endl;
		}

		if (argc < 3)
		{
			std::cout << "Provide Test Name" << std::endl;

			return -1;
		}
		test = argv[2];

		if (argc < 4)
		{
			std::cout << "No Test Args Provided" << std::endl;
		}
		else
		{
			testArgs = argv[3];
		}


		if (test == "DummyFunctionNoArgVoidRet")
		{
			std::cout << "[Consumer] Calling DummyFunctionNoArgVoidRet " << std::endl;
			DummyFunctionNoArgVoidRet();
		}
		else if (test == "DummyFunctionSingleArgIntRet")
		{
			std::cout << "[Consumer] Calling DummyFunctionSingleArgIntRet " << std::endl;
			auto msg = argv[2];
			DummyFunctionSingleArgIntRet(msg);
		}
	}
	catch (std::exception& ex)
	{
		std::cout << ex.what() << std::endl;
	}

	if (keepAlive)
	{
		uint32_t cnt = 0;

		while (true)
		{
			cnt++;

			if (!(cnt % 3))
			{
				std::cout << "Ah Ah Ah Ah......" << std::endl;
			}
			else
			{
				std::cout << "Staying Alive......" << std::endl;
			}
			std::this_thread::sleep_for(std::chrono::seconds(2));
		}
	}
}