#ifndef HELLO_WORLD_TESTS
#define HELLO_WORLD_TESTS

#include <cstdint>
#include <string>
#if defined (_WIN32) || defined(_WIN64)

class HelloWorld
{
public:
	HelloWorld();
	~HelloWorld();
	uint32_t SayHelloWorld();
	uint32_t EchoString(std::string echo);

private:

};

#endif
#endif