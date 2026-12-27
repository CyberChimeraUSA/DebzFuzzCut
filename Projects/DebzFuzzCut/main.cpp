#include "../../Headers/EntryPoint.h"

#include <iostream>
#include <memory>

int main(int argc, char** argv)
{
	//If less 1 or less, don't run
	if (argc != 4)
	{
		std::cout << "Invalid number of arguments" << std::endl;
		return -1;
	}

	try
	{
		//Get type
		std::string type = argv[1];

		//Get config file path
		std::string configPath = argv[2];

		//Get system config file path
		std::string configSystemPath = argv[3];

		//Allocate and run app
		std::unique_ptr<EntryPoint> upEntryPoint = std::make_unique<EntryPoint>(type, configPath, configSystemPath);
		upEntryPoint->RunApp();
		upEntryPoint.reset();

		return 0;
	}
	catch (std::exception& ex)
	{
		return -1;
	}
}