#ifndef WINDOWS_TEST_CODE
#define WINDOWS_TEST_CODE

#if defined (_WIN32) || defined(_WIN64)

#include <cstdint>
#include <string>
#include <vector>


class WindowsTestCode
{
public:
	void WindowsTest_Helloworld();
	void WindowsTest_ImportedHelloworld();
};
#endif

#endif