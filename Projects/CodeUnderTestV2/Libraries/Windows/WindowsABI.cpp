#include "WindowsABI.h"
#include "TestHelloWorld.h"

#if defined (_WIN32) || defined(_WIN64)

uint32_t __cdecl SayHelloWorldInternal()
{
	HelloWorld helloworld;
	return helloworld.SayHelloWorld();
}

uint32_t __cdecl EchoStringInternal(std::string echo)
{
	HelloWorld helloworld;
	return helloworld.EchoString(echo);
}

extern "C" {

	uint32_t __cdecl SayHelloWorldExternal()
	{
		return SayHelloWorldInternal();
	}

	uint32_t __cdecl EchoStringExternal(const char* echo)
	{
		return EchoStringInternal(echo);
	}
}
#endif