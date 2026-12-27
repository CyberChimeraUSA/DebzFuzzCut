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
	const std::string TestSharedFileMapSlaveA_1KB = "TestSharedFileMapSlaveA_1KB";
	const std::string TestSharedFileMapSlaveW_1KB = "TestSharedFileMapSlaveW_1KB";
	const std::string TestSharedFileMapMasterA_1KB = "TestSharedFileMapMasterA_1KB";
	const std::string TestSharedFileMapMasterW_1KB = "TestSharedFileMapMasterW_1KB";
	const std::string TestPathManipulationSimpleEvenOdd = "TestPathManipulationSimpleEvenOdd";

};
#endif // !RUN_TESTS
