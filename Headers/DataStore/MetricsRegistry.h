#ifndef METRICS_REGISTRY
#define METRICS_REGISTRY

#include <cstdint>
#include <memory>
#include <mutex>
#include <map>
#include <atomic>

#include "DataStoreContainers.h"

//-------------------------------------------
/// <summary>
/// Header-Only registry for storing runtime metrics
/// TODO: Research ways to ensure cleanup
/// </summary>
//-------------------------------------------
class MetricsRegistry
{
public:
	static inline std::atomic<uint32_t> ProcessesCreated;
	static inline std::atomic<uint32_t> ProcessesExited;

};

#endif