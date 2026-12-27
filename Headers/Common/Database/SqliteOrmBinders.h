#ifndef SQLITE_ORM_BINDERS
#define SQLITE_ORM_BINDERS

#include <sqlite3.h>
#include "SqlError.h"
#include "SqlQueriesHelpers.h"

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include <format>

class SqliteOrmBinders
{

public:
	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaSpineData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32RunId))
		{
			throw SqlError("Failed to bind data: SchemaSpineData.m_u32RunId");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 2, data.m_strRunName.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaSpineData.m_strRunName");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 3, data.m_strRunType.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaSpineData.m_strRunType");
		}
	}

	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaResultsData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32ResultsId))
		{
			throw SqlError("Failed to bind data: SchemaResultsData.m_u32ResultsId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 2, data.m_u32RunId))
		{
			throw SqlError("Failed to bind data: SchemaResultsData.m_u32RunId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 3, data.m_u32ExecutiveId))
		{
			throw SqlError("Failed to bind data: SchemaResultsData.m_u32ExecutiveId");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 4, data.m_strExecutiveType.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaResultsData.m_strExecutiveType");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 5, data.m_strExecutable.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaResultsData.m_strExecutable");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 6, data.m_strExecutableArgs.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaResultsData.m_strExecutableArgs");
		}
	}

	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaBinariesData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32BinaryId))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_u32BinaryId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 2, data.m_u32ResultsId))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_u32ResultsId");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 3, data.m_strBinaryPath.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_strBinaryPath");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 4, data.m_u32BinarySize))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_u32BinarySize");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 5, static_cast<sqlite3_int64>(data.m_u64BinaryBase)))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_u64BinaryBase");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 6, static_cast<sqlite3_int64>(data.m_u64BinaryEntryPoint)))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_u64BinaryEntryPoint");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 7, data.m_strMetadata.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaBinariesData.m_strMetadata");
		}
	}

	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaMapThreadsData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32ResultsId))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u32ResultsId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 2, data.m_u32BinaryId))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u32BinaryId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 3, data.m_u32ThreadId))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u32ThreadId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 4, data.m_u32ThreadNum))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u32ThreadNum");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 5, static_cast<sqlite3_int64>(data.m_u64ThreadTraps)))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u64ThreadTraps");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 6, static_cast<sqlite3_int64>(data.m_u64RipOffset)))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u64RipOffset");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 7, static_cast<sqlite3_int64>(data.m_u64RipHitOrder)))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u64RipHitOrder");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 8, static_cast<sqlite3_int64>(data.m_u64RipTimesHit)))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_u64RipTimesHit");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 9, data.m_strMnemonic.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_strMnemonic");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 10, data.m_strOpcode.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_strOpcode");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 11, data.m_strCreatedTimestamp.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_strCreatedTimestamp");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 12, data.m_strUpdatedTimestamp.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_strUpdatedTimestamp");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 13, data.m_strMetadata.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaMapThreadsData.m_strMetadata");
		}
	}

	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaRegSnapshotData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32ResultsId))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_u32ResultsId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 2, data.m_u32BinaryId))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_u32BinaryId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 3, data.m_u32ThreadNum))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_u32ThreadNum");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 4, static_cast<sqlite3_int64>(data.m_u64RipOffset)))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_u64RipOffset");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 5, data.m_vecRegisters.size()))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_u32VecRegSize");
		}

		if (SQLITE_OK != sqlite3_bind_blob(stmt, 6, data.m_vecRegisters.data(),data.m_vecRegisters.size(), SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_vecRegisters");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 7, data.m_strMnemonic.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_strMnemonic");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 8, data.m_strOpcode.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_strOpcode");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 9, data.m_strCreatedTimestamp.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaRegSnapshotData.m_strCreatedTimestamp");
		}

	}

	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaThreadMetadataData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32ResultsId))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u32ResultsId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 2, data.m_u32ThreadId))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u32ThreadId");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 3, data.m_u32ThreadNum))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u32ThreadNum");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 4, static_cast<sqlite3_int64>(data.m_u64ThreadBase)))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u64ThreadBase");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 5, static_cast<sqlite3_int64>(data.m_u64ThreadBaseOffset)))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u64ThreadBaseOffset");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 6, static_cast<sqlite3_int64>(data.m_u64ThreadAddr)))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u64ThreadAddr");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 7, static_cast<sqlite3_int64>(data.m_u64ThreadAddrOffset)))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u64ThreadAddrOffset");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 8, data.m_u32BinaryId))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_u32BinaryId");
		}

		if (SQLITE_OK != sqlite3_bind_blob(stmt, 9, data.m_vecTeb.data(), data.m_vecTeb.size(), SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_vecRegisters");
		}


		//"INSERT INTO ThreadMetadata "
		//	"("
		//	"ThreadId,"
		//	"ThreadNum,"
		//	"ThreadBase,"
		//	"ThreadBaseOffet,"
		//	"ThreadStartAddr,"
		//	"ThreadStartAddrOffset,"
		//	"ThreadStartBinaryId,"
		//	"Teb,"
		//	"TimeStampC"
		//	")"
		//	"VALUES(?,?,?,?,?,?,?,?,?);";
		if (SQLITE_OK != sqlite3_bind_text(stmt, 10, data.m_strCreatedTimestamp.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaThreadMetadataData.m_strCreatedTimestamp");
		}

	}

	static inline void BindDataInsert(sqlite3_stmt* stmt, const SchemaWindowsData& data)
	{
		if (SQLITE_OK != sqlite3_bind_int(stmt, 1, data.m_u32ResultsId))
		{
			throw SqlError("Failed to bind data: SchemaWindowsData.m_u32ResultsId");
		}

		if (SQLITE_OK != sqlite3_bind_int64(stmt, 2, static_cast<sqlite3_int64>(data.m_u64Address)))
		{
			throw SqlError("Failed to bind data: SchemaWindowsData.m_u64Address");
		}

		if (SQLITE_OK != sqlite3_bind_int(stmt, 3, data.m_vecData.size()))
		{
			throw SqlError("Failed to bind data: SchemaWindowsData.m_u32VecRegSize");
		}

		if (SQLITE_OK != sqlite3_bind_blob(stmt, 4, data.m_vecData.data(), data.m_vecData.size(), SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaWindowsData.m_vecData");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 5, data.m_strDataStructName.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaWindowsData.m_strDataStructName");
		}

		if (SQLITE_OK != sqlite3_bind_text(stmt, 6, data.m_strCreatedTimestamp.c_str(), -1, SQLITE_TRANSIENT))
		{
			throw SqlError("Failed to bind data: SchemaWindowsData.m_strCreatedTimestamp");
		}

	}
};

#endif