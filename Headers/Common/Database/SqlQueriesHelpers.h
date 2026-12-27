#ifndef SQL_QUERIES_HELPERS
#define SQL_QUERIES_HELPERS

#include "SqlQueries.h"
#include "../Data/SchemaResultsData.h"
#include "../Data/SchemaSpineData.h"
#include "../Data/SchemaBinariesData.h"
#include "../Data/SchemaMapThreadsData.h"
#include "../Data/SchemaRegSnapshotData.h"
#include "../Data/SchemaThreadMetadataData.h"
#include "../Data/SchemaWindowsData.h"

class SqlQueriesHelpers
{
public:
	static inline std::string GetCreateTableQuery(const SchemaSpineData&) { return SqlQueries::Sqlite_CreateTable_Spine; }
	static inline std::string GetCreateTableQuery(const SchemaResultsData&) { return SqlQueries::Sqlite_CreateTable_Results; }
	static inline std::string GetCreateTableQuery(const SchemaBinariesData&) { return SqlQueries::Sqlite_CreateTable_Binaries; }
	static inline std::string GetCreateTableQuery(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_CreateTable_MapThreads; }
	static inline std::string GetCreateTableQuery(const SchemaRegSnapshotData&) { return SqlQueries::Sqlite_CreateTable_RegSnap; }
	static inline std::string GetCreateTableQuery(const SchemaThreadMetadataData&) { return SqlQueries::Sqlite_CreateTable_ThreadMetadata; }
	static inline std::string GetCreateTableQuery(const SchemaWindowsData&) { return SqlQueries::Sqlite_CreateTable_WindowsDataStructures; }

	static inline std::string GetDropTableQuery(const SchemaSpineData&) { return SqlQueries::Sqlite_DropTable_Spine; }
	static inline std::string GetDropTableQuery(const SchemaResultsData&) { return SqlQueries::Sqlite_DropTable_Results; }
	static inline std::string GetDropTableQuery(const SchemaBinariesData&) { return SqlQueries::Sqlite_DropTable_Binaries; }
	static inline std::string GetDropTableQuery(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_DropTable_MapThreads; }
	static inline std::string GetDropTableQuery(const SchemaRegSnapshotData&) { return SqlQueries::Sqlite_DropTable_RegSnap; }
	static inline std::string GetDropTableQuery(const SchemaThreadMetadataData&) { return SqlQueries::Sqlite_DropTable_ThreadMetadata; }
	static inline std::string GetDropTableQuery(const SchemaWindowsData&) { return SqlQueries::Sqlite_DropTable_WindowsDataStructures; }

	static inline std::string GetInsertDataQuery(const SchemaSpineData&) { return SqlQueries::Sqlite_InsertTable_Spine; }
	static inline std::string GetInsertDataQuery(const SchemaResultsData&) { return SqlQueries::Sqlite_InsertTable_Results; }
	static inline std::string GetInsertDataQuery(const SchemaBinariesData&) { return SqlQueries::Sqlite_InsertTable_Binaries; }
	static inline std::string GetInsertDataQuery(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_InsertTable_MapThreads; }
	static inline std::string GetInsertDataQuery(const SchemaRegSnapshotData&) { return SqlQueries::Sqlite_InsertTable_RegSnap; }
	static inline std::string GetInsertDataQuery(const SchemaThreadMetadataData&) { return SqlQueries::Sqlite_InsertTable_ThreadMetadata; }
	static inline std::string GetInsertDataQuery(const SchemaWindowsData&) { return SqlQueries::Sqlite_InsertTable_WindowsDataStructures; }

	static inline std::string GetReadAllRecordsDataQuery(const SchemaSpineData&) { return SqlQueries::Sqlite_ReadAllRecords_Spine; }
	static inline std::string GetReadAllRecordsDataQuery(const SchemaResultsData&) { return SqlQueries::Sqlite_ReadAllRecords_Results; }
	static inline std::string GetReadAllRecordsDataQuery(const SchemaBinariesData&) { return SqlQueries::Sqlite_ReadAllRecords_Binaries; }
	static inline std::string GetReadAllRecordsDataQuery(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_ReadAllRecords_MapThreads; }
	static inline std::string GetReadAllRecordsDataQuery(const SchemaRegSnapshotData&) { return SqlQueries::Sqlite_ReadAllRecords_RegSnap; }
	static inline std::string GetReadAllRecordsDataQuery(const SchemaThreadMetadataData&) { return SqlQueries::Sqlite_ReadAllRecords_ThreadMetadata; }
	static inline std::string GetReadAllRecordsDataQuery(const SchemaWindowsData&) { return SqlQueries::Sqlite_ReadAllRecords_WindowsDataStructures; }

	static inline std::string GetCount(const SchemaSpineData&) { return SqlQueries::Sqlite_GetCount_Spine; }
	static inline std::string GetCount(const SchemaResultsData&) { return SqlQueries::Sqlite_GetCount_Results; }
	static inline std::string GetCount(const SchemaBinariesData&) { return SqlQueries::Sqlite_GetCount_Binaries; }
	static inline std::string GetCount(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_GetCount_MapThreads; }
	static inline std::string GetCount(const SchemaRegSnapshotData&) { return SqlQueries::Sqlite_GetCount_RegSnap; }
	static inline std::string GetCount(const SchemaThreadMetadataData&) { return SqlQueries::Sqlite_GetCount_ThreadMetadata; }
	static inline std::string GetCount(const SchemaWindowsData&) { return SqlQueries::Sqlite_GetCount_WindowsDataStructures; }

	static inline std::string GetUniqueThreadNumbers(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_GetUniqueThreadNumbers_MapThreads; }
	static inline std::string GetUniqueThreadIds(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_GetUniqueThreadIds_MapThreads; }
	static inline std::string GetGetTotalRipHitCount(const SchemaMapThreadsData&) { return SqlQueries::Sqlite_GetTotalRipHitCount_MapThreads; }

};

#endif