#include "../../Headers/WindowsTestCode/WindowsTestCode.h"
#include "../../Libraries/Windows/WindowsABI.h"

#include <iostream>
#if defined (_WIN32) || defined(_WIN64)

void WindowsTestCode::WindowsTest_Helloworld()
{
	std::cout << "WindowsTest_Helloworld" << std::endl;
}

void WindowsTestCode::WindowsTest_ImportedHelloworld()
{
	uint32_t resp = SayHelloWorldExternal();
}
#endif