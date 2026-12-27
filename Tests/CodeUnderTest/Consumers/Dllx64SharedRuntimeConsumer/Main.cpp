#include <iostream>
#include <thread>

#include "RunTests.h"

int main(int argc, char* argv[])
{
	bool keepAlive = false;
	std::string test = "";
	std::string testArgs = "";

	std::cout << "[Consumer] Consumer Dllx64 " << std::endl;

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

	RunTests runtests(test, testArgs);
	runtests.Run();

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