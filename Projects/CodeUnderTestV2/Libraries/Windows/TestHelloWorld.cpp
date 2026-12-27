#include "TestHelloWorld.h"

#include <iostream>
#include <vector>
#if defined (_WIN32) || defined(_WIN64)

HelloWorld::HelloWorld()
{
	std::cout << "Constructing HelloWorld" << std::endl;
}

uint32_t HelloWorld::SayHelloWorld()
{
	std::cout << "Hello World From DLL" << std::endl;
	return 0x1234;
}

uint32_t HelloWorld::EchoString(std::string echo)
{
	std::cout << echo << std::endl;
	return 0x1234;
}

HelloWorld::~HelloWorld()
{
	std::cout << "Destructing HelloWorld" << std::endl;
}
#endif