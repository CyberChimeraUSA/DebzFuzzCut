#ifndef WINDOWS_ENGINE_PROFILE
#define WINDOWS_ENGINE_PROFILE

#include <string>
#include <vector>
#include <map>

class WindowsEngineProfile
{
public:

	struct CreateProcessInfo
	{
		void* pStartAddress = nullptr;
		uint64_t u64StartAddress = 0;
		void* pImageBaseAddress = nullptr;
		uint64_t u64ImageBaseAddress = 0;
		void* pImageNameAddress = nullptr;
		uint64_t u64ImageNameAddress = 0;
		void* pTlsBaseAddress = nullptr;
		uint64_t u64TlsBaseAddress = 0;
		bool bIsUnicode = false;
	};

	struct ModuleLoadInfo
	{
		void* pBaseOfDll = nullptr;
		uint64_t u64BaseOfDll = 0;
		void* pImageName = nullptr;
		uint64_t u64ImageName = 0;
		bool isSizeResolved = false;
		std::string strNameInMemory;
		std::string strNameEnumerated;
		void* pBaseOfDllEnumerated = nullptr;
		uint64_t u64BaseOfDllEnumerated = 0;
		uint32_t u32SizeOfImageEnumerated = 0;
		void* pEntryPointEnumerated = nullptr;
		uint64_t u64EntryPointEnumerated = 0;
		void* pImageEndCalculated = nullptr;
		uint64_t u64ImageEndCalculated = 0;
		uint32_t u32BinaryDatabaseId = 0;
		bool bHasBeenSentToDatabase = false;
	};

	//TODO: Add IDs needed to write to database
	uint32_t u32OwnerId;
	uint32_t u32ResultsId;
	int64_t i64Timespan = 0;
	int64_t i64StepsToTake = 0;
	std::string strStartLocation;
	bool bTakeRegSnapshot = false;
	std::string strThreadsToProcess;
	std::vector<uint32_t> vecThreadsToProcess;

	bool bStorePeb = false;
	bool bClearDbgFlag = false;
	bool bTrackOnlyMainThread = false;
	bool bTraceFunction = false;

	std::string strPath;
	std::string strArgs;
	std::string strCmdLine;
	unsigned long ulFlags = 0;

	uint32_t u32ModulesLoadedTotal = 0;
	uint32_t u32ModulesActivelyLoaded = 0;
	uint32_t u32ModulesEnumeratedTotal = 0;

	uint32_t u32ThreadsCreatedTotal = 0;
	uint32_t u32ThreadsActivelyRunning = 0;

	uint64_t u64StepsTakenTotal = 0;

	CreateProcessInfo createProcessInfo;

	std::map<uint64_t, ModuleLoadInfo> mapDllInfo;
	std::map<uint32_t, uint64_t> mapStepsTakenPerThread;

	std::string strAttackType;
	std::vector<std::string> vecRegsToFuzz;
	uint32_t u32MutationsPerProcess = 0;
	uint32_t u32MutationsPerCycle = 0;
};

#endif