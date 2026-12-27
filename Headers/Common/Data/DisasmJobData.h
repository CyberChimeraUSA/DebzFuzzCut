#ifndef DISASM_JOB_DATA
#define DISASM_JOB_DATA

#include <cstdint>
#include <string>
#include <variant>
#include <future>

#include "RawThreadData.h"

struct DisasmJobData {
	std::variant<RawThreadData> data;
	std::promise<void> done;
};


#endif // !DISAMS_JOB_DATA
