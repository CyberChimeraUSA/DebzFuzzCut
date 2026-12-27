#ifndef RUN_TESTS
#define RUN_TESTS

#include <string>
class RunTests
{
public:
	RunTests(std::string test, std::string args);

	void Run();
private:
	std::string m_strTest;
	std::string m_strArgs;

	const std::string TestSayHelloWorld = "TestSayHelloWorld";
	const std::string TestEchoString = "TestEchoString";
};
#endif // !RUN_TESTS
