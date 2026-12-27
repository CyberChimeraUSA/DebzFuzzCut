#include "SharedMemory.h"
#include "Windows.h"

#include <iostream>
#include <vector>
#include <thread>

SharedMemory::SharedMemory()
{
	std::cout << "Constructing SharedMemory" << std::endl;
}

uint32_t SharedMemory::SharedFileMapReadWriteSlaveA_1KB(std::string mappedfilepath, 
	std::string namedSem, std::string expectedValues, std::string calllersExpectedValues)
{
	uint32_t returnCode = 0;

	std::cout << "Expected String: " << expectedValues << std::endl;

	HANDLE hMapFile = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, mappedfilepath.c_str());
	if (!hMapFile)
	{
		std::cerr << "Failed to open file mapping" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	LPVOID hMapFileView = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 0);
	if (!hMapFileView)
	{
		std::cerr << "Failed to map view of file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	HANDLE hSem = OpenSemaphoreA(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, false, namedSem.c_str());
	if (!hSem)
	{
		std::cerr << "Failed to open semaphore mapping" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	std::string readVal = reinterpret_cast<char*>(hMapFileView);
	std::cout << "Read String: " << readVal << std::endl;

	if (strcmp(expectedValues.c_str(), readVal.c_str()))
	{
		std::cerr << "Strings don't match" << std::endl;
		returnCode = 0xFFFFFFFF;
	}
	else
	{
		strcpy_s(reinterpret_cast<char*>(hMapFileView), 1024, calllersExpectedValues.c_str());
		std::cout << "Strings match" << std::endl;
	}

	BOOL respReleasedSem= ReleaseSemaphore(hSem, 1, NULL);
	if (!respReleasedSem)
	{
		std::cerr << "Failed to release semaphore" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respUnmap = UnmapViewOfFile(hMapFileView);
	if (!respUnmap)
	{
		std::cerr << "Failed to unmap view of file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respCloseMap = CloseHandle(hMapFile);
	if (!respCloseMap)
	{
		std::cerr << "Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respCloseSem = CloseHandle(hSem);
	if (!respCloseSem)
	{
		std::cerr << "Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	return returnCode;
}

uint32_t SharedMemory::SharedFileMapReadWriteSlaveW_1KB(std::wstring mappedfilepath, 
	std::wstring namedSem, std::wstring expectedValues, std::wstring calllersExpectedValues)
{
	uint32_t returnCode = 0;

	std::wcout << L"Expected String: " << expectedValues << std::endl;

	HANDLE hMapFile = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, mappedfilepath.c_str());
	if (!hMapFile)
	{
		std::wcerr << L"Failed to open file mapping" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	LPVOID hMapFileView = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 0);
	if (!hMapFileView)
	{
		std::wcerr << L"Failed to map view of file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	HANDLE hSem = OpenSemaphoreW(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, false, namedSem.c_str());
	if (!hSem)
	{
		std::wcerr << L"Failed to open semaphore mapping" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	std::wstring readVal = reinterpret_cast<wchar_t*>(hMapFileView);
	std::wcout << L"Read String: " << readVal << std::endl;

	if (wcscmp(expectedValues.c_str(), readVal.c_str()))
	{
		std::wcerr << L"Strings don't match" << std::endl;
		returnCode = 0xFFFFFFFF;
	}
	else
	{
		wcscpy_s(reinterpret_cast<wchar_t*>(hMapFileView), 1024, calllersExpectedValues.c_str());
		std::wcout << L"Strings match" << std::endl;
	}

	BOOL respReleasedSem = ReleaseSemaphore(hSem, 1, NULL);
	if (!respReleasedSem)
	{
		std::wcerr << L"Failed to release semaphore" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respUnmap = UnmapViewOfFile(hMapFileView);
	if (!respUnmap)
	{
		std::wcerr << L"Failed to unmap view of file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respCloseMap = CloseHandle(hMapFile);
	if (!respCloseMap)
	{
		std::wcerr << L"Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respCloseSem = CloseHandle(hSem);
	if (!respCloseSem)
	{
		std::wcerr << L"Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	return returnCode;
}

uint32_t SharedMemory::SharedFileMapReadWriteMasterA_1KB(std::string mappedfilepath, std::string namedMasterSem, std::string namedSlaveSem, 
	std::string expectedValues, std::string calllersExpectedValues)
{
	uint32_t returnCode = 0;

	std::cout << "Expected String: " << expectedValues << std::endl;

	HANDLE hSem = CreateSemaphoreExA(nullptr, 0, 1, namedMasterSem.c_str(), 0, SEMAPHORE_ALL_ACCESS);
	if (!hSem)
	{
		std::cerr << "Failed to open semaphore" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	HANDLE hSlaveSem = OpenSemaphoreA(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, false, namedSlaveSem.c_str());
	if (!hSlaveSem)
	{
		std::cerr << "Failed to open semaphore" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	HANDLE hMapFile = CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 1024, mappedfilepath.c_str());
	if (!hMapFile)
	{
		std::cerr << "Failed to create file map" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	LPVOID hMapFileView = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 1024);
	if (!hMapFileView)
	{
		std::cerr << "Failed to map file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	std::cout << "Copying: " << calllersExpectedValues << " to buffer" << std::endl;

	//Copy to Slave
	strcpy_s(reinterpret_cast<char*>(hMapFileView), 1024, calllersExpectedValues.c_str());

	{
		std::cout << "Released Semaphore" << std::endl;
		BOOL respReleasedSem = ReleaseSemaphore(hSlaveSem, 1, NULL);
		if (!respReleasedSem)
		{
			std::cerr << "Failed to release semaphore" << std::endl;

			auto errCode = GetLastError();
			return errCode;
		}

		std::this_thread::sleep_for(std::chrono::seconds(2));

		std::cout << "Waiting on Semaphore" << std::endl;
		DWORD waitRes = WaitForSingleObject(hSem, INFINITE);
		if (waitRes)
		{
			std::cerr << "Failed to wait on semaphore" << std::endl;

			auto errCode = GetLastError();
			return errCode;
		}

		std::string readVal = reinterpret_cast<char*>(hMapFileView);
		std::cout << "Reading Buffer: " << readVal << std::endl;

		if (strcmp(expectedValues.c_str(), readVal.c_str()))
		{
			std::cerr << "Strings don't match" << std::endl;
			returnCode = 0xFFFFFFFF;
		}
		else
		{
			std::cout << "Strings match" << std::endl;
		}
	}

	std::this_thread::sleep_for(std::chrono::seconds(2));

	std::cout << "Copying: " << calllersExpectedValues << " Back to buffer" << std::endl;

	//Copy to Slave (Confirms bi-direction)
	strcpy_s(reinterpret_cast<char*>(hMapFileView), 1024, calllersExpectedValues.c_str());

	{
		BOOL respReleasedSem = ReleaseSemaphore(hSlaveSem, 1, NULL);
		if (!respReleasedSem)
		{
			std::cerr << "Failed to release semaphore" << std::endl;

			auto errCode = GetLastError();
			return errCode;
		}
	}

	BOOL respUnmap = UnmapViewOfFile(hMapFileView);
	if (!respUnmap)
	{
		std::cerr << "Failed to unmap view of file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respCloseMap = CloseHandle(hMapFile);
	if (!respCloseMap)
	{
		std::cerr << "Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL handleSemClosed = CloseHandle(hSem);
	if (!handleSemClosed)
	{
		std::cerr << "Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL handleSemSlaveClosed = CloseHandle(hSlaveSem);
	if (!handleSemSlaveClosed)
	{
		std::cerr << "Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	return returnCode;
}

uint32_t SharedMemory::SharedFileMapReadWriteMasterW_1KB(std::wstring mappedfilepath, std::wstring namedMasterSem, std::wstring namedSlaveSem,
	std::wstring expectedValues, std::wstring calllersExpectedValues)
{
	uint32_t returnCode = 0;

	std::wcout << L"Expected String: " << expectedValues << std::endl;

	HANDLE hSem = CreateSemaphoreExW(nullptr, 0, 1, namedMasterSem.c_str(), 0, SEMAPHORE_ALL_ACCESS);
	if (!hSem)
	{
		std::wcerr << L"Failed to open semaphore" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	HANDLE hSlaveSem = OpenSemaphoreW(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, false, namedSlaveSem.c_str());
	if (!hSlaveSem)
	{
		std::wcerr << L"Failed to open semaphore" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	HANDLE hMapFile = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 1024, mappedfilepath.c_str());
	if (!hMapFile)
	{
		std::wcerr << L"Failed to create file map" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	LPVOID hMapFileView = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 1024);
	if (!hMapFileView)
	{
		std::wcerr << L"Failed to map file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	std::wcout << L"Copying: " << calllersExpectedValues << L" to buffer" << std::endl;

	//Copy to Slave
	wcscpy_s(reinterpret_cast<wchar_t*>(hMapFileView), 1024, calllersExpectedValues.c_str());

	{
		std::wcout << L"Released Semaphore" << std::endl;

		BOOL respReleasedSem = ReleaseSemaphore(hSlaveSem, 1, NULL);
		if (!respReleasedSem)
		{
			std::wcerr << L"Failed to release semaphore" << std::endl;

			auto errCode = GetLastError();
			return errCode;
		}

		std::this_thread::sleep_for(std::chrono::seconds(2));

		std::wcout << L"Waiting on Semaphore" << std::endl;

		DWORD respWaitObject = WaitForSingleObject(hSem, INFINITE);
		if (respWaitObject)
		{
			std::wcerr << L"Failed to wait on semaphore" << std::endl;

			auto errCode = GetLastError();
			return errCode;
		}

		std::wstring readVal = reinterpret_cast<wchar_t*>(hMapFileView);
		std::wcout << L"Reading Buffer: " << readVal << std::endl;

		if (wcscmp(expectedValues.c_str(), readVal.c_str()))
		{
			std::wcerr << L"Strings don't match" << std::endl;
			returnCode = 0xFFFFFFFF;
		}
		else
		{
			std::wcout << L"Strings match" << std::endl;
		}
	}

	std::this_thread::sleep_for(std::chrono::seconds(2));

	std::wcout << L"Copying: " << calllersExpectedValues << L" Back to buffer" << std::endl;

	//Copy to Slave (Confirms bi-direction)
	wcscpy_s(reinterpret_cast<wchar_t*>(hMapFileView), 1024, calllersExpectedValues.c_str());

	{
		BOOL respReleasedSem = ReleaseSemaphore(hSlaveSem, 1, NULL);
		if (!respReleasedSem)
		{
			std::wcerr << L"Failed to release semaphore" << std::endl;

			auto errCode = GetLastError();
			return errCode;
		}
	}

	BOOL respUnmap = UnmapViewOfFile(hMapFileView);
	if (!respUnmap)
	{
		std::wcerr << L"Failed to unmap view of file" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL respCloseMap = CloseHandle(hMapFile);
	if (!respCloseMap)
	{
		std::wcerr << L"Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL handleSemClosed = CloseHandle(hSem);
	if (!handleSemClosed)
	{
		std::wcerr << L"Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	BOOL handleSemSlaveClosed = CloseHandle(hSlaveSem);
	if (!handleSemSlaveClosed)
	{
		std::wcerr << L"Failed to close handle" << std::endl;

		auto errCode = GetLastError();
		return errCode;
	}

	return returnCode;
}

SharedMemory::~SharedMemory()
{
	std::cout << "Destructing SharedMemory" << std::endl;
}