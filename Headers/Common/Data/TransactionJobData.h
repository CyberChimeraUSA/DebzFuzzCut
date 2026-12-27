#ifndef TRANSACTION_JOB_DATA
#define TRANSACTION_JOB_DATA

#include <cstdint>
#include <string>

#include "SchemaSpineData.h"
#include "SchemaResultsData.h"
#include "SchemaBinariesData.h"
#include "SchemaMapThreadsData.h"
#include "SchemaRegSnapshotData.h"
#include "SchemaThreadMetadataData.h"
#include "SchemaWindowsData.h"

//enum class JOB_TYPE
//{
//
//};

struct Job {
	std::variant<SchemaSpineData, SchemaResultsData, SchemaBinariesData, SchemaMapThreadsData, SchemaRegSnapshotData, SchemaThreadMetadataData, SchemaWindowsData> schema;
	std::promise<void> done;
};


#endif // !TRANSACTION_JOB_DATA
