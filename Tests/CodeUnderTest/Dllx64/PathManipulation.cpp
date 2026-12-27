#include "PathManipulation.h"
#include "Windows.h"
#include <iostream>

PathManipulation::PathManipulation()
{

}

PathManipulation::~PathManipulation()
{

}

bool PathManipulation::SimpleEvenOddPathChange(std::string namedPipe, uint32_t num)
{
	std::cout << "In SimpleEvenOddPathChange" << std::endl;

	bool wasWritten = false;

	HANDLE pipe = CreateFileA(
		namedPipe.c_str(),
		GENERIC_READ | GENERIC_WRITE,
		0,
		nullptr,
		OPEN_EXISTING,
		0,
		nullptr
	);

	if (INVALID_HANDLE_VALUE == pipe)
	{
		std::cout << "Invalid pipe" << std::endl;
		return wasWritten;
	}

	const char* even = "EVEN";
	const char* odd = "ODD";
	DWORD written;

	//Odd
	if (num % 2)
	{
		std::cout << "Writing odd" << std::endl;
		wasWritten = WriteFile(pipe, odd, strlen(odd), &written, nullptr);
	}

	//Even
	else
	{
		std::cout << "Writing Even" << std::endl;
		wasWritten = WriteFile(pipe, even, strlen(even), &written, nullptr);
	}
	
	CloseHandle(pipe);

	return wasWritten;
}