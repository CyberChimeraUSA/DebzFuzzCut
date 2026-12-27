#ifndef HELLO_WORLD_TESTS
#define HELLO_WORLD_TESTS

#include <cstdint>
#include <string>

class HelloWorld
{
public:
	HelloWorld();
	~HelloWorld();
	uint32_t SayHelloWorld();
	uint32_t EchoString(std::string echo);

private:
	const size_t m_bufferSize1KB = 1024;

};

#endif