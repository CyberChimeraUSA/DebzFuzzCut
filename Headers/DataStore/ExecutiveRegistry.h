#ifndef EXECUTIVE_REGISTRY
#define EXECUTIVE_REGISTRY

#include <cstdint>
#include <memory>
#include <vector>
#include <mutex>
#include <map>
#include <unordered_map>

#include "DataStoreContainers.h"

//-------------------------------------------
/// <summary>
/// Header-Only registry for storing operation metrics
/// TODO: Research ways to ensure cleanup
/// </summary>
//-------------------------------------------
class OperationsRegistry
{
public:
	static inline DataStoreContainerVectors<uint32_t, std::string> ExecsCreated;
	static inline DataStoreContainerVectors<uint32_t, std::string> MgrsCreated;
	static inline DataStoreContainerVectors<uint32_t, std::string> ExecsRunning;
	static inline DataStoreContainerVectors<uint32_t, std::string> MgrsRunning;
};

#endif