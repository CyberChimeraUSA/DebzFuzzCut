#ifndef SQLITE_ORM_SELECTORS
#define SQLITE_ORM_SELECTORS

#include <sqlite3.h>
#include "SqlError.h"
#include "SqlQueriesHelpers.h"

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include <format>
#include <cstring>
class SqliteOrmSelectors
{

public:
	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaSpineData& data)
	{
		data.m_u32RunId = sqlite3_column_int(stmt, 0);

		const auto* runName = sqlite3_column_text(stmt, 1);
		data.m_strRunName = runName ? reinterpret_cast<const char*>(runName) : "";

		const auto* runType = sqlite3_column_text(stmt, 2);
		data.m_strRunType = runType ? reinterpret_cast<const char*>(runType) : "";

		const auto* startTs = sqlite3_column_text(stmt, 3);
		data.m_strStartTime = startTs ? reinterpret_cast<const char*>(startTs) : "";
	}

	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaResultsData& data)
	{
		data.m_u32ResultsId = sqlite3_column_int(stmt, 0);
		data.m_u32RunId = sqlite3_column_int(stmt, 1);
		data.m_u32ExecutiveId = sqlite3_column_int(stmt, 2);

		const auto* execType = sqlite3_column_text(stmt, 3);
		data.m_strExecutiveType = execType ? reinterpret_cast<const char*>(execType) : "";

		const auto* executable = sqlite3_column_text(stmt, 4);
		data.m_strExecutable = executable ? reinterpret_cast<const char*>(executable) : "";

		const auto* executableArgs = sqlite3_column_text(stmt, 5);
		data.m_strExecutableArgs = executableArgs ? reinterpret_cast<const char*>(executableArgs) : "";
	}

	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaBinariesData& data)
	{
		data.m_u32BinaryId = sqlite3_column_int(stmt, 0);
		data.m_u32ResultsId = sqlite3_column_int(stmt, 1);

		const auto* binPath = sqlite3_column_text(stmt, 2);
		data.m_strBinaryPath = binPath ? reinterpret_cast<const char*>(binPath) : "";

		data.m_u32BinarySize = sqlite3_column_int(stmt, 3);
		data.m_u64BinaryBase = sqlite3_column_int64(stmt, 4);
		data.m_u64BinaryEntryPoint = sqlite3_column_int64(stmt, 5);
		const auto* metadata = sqlite3_column_text(stmt, 6);
		data.m_strMetadata = metadata ? reinterpret_cast<const char*>(metadata) : "";
	}

	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaRegSnapshotData& data)
	{
		data.m_u64Id = sqlite3_column_int64(stmt, 0);
		data.m_u32ResultsId = sqlite3_column_int(stmt, 1);
		data.m_u32BinaryId = sqlite3_column_int(stmt, 2);
		data.m_u32ThreadNum = sqlite3_column_int(stmt, 3);
		data.m_u64RipOffset = sqlite3_column_int64(stmt, 4);

		const uint32_t blobSizeColumn = sqlite3_column_int(stmt, 5);
		int blobSizeActual = sqlite3_column_bytes(stmt, 6);

		if (blobSizeColumn != static_cast<uint32_t>(blobSizeActual))
		{
			throw std::runtime_error("Blob size mismatch");
		}

		const void* blob = sqlite3_column_blob(stmt, 6);

		using ElemT = typename std::decay_t<decltype(data.m_vecRegisters)>::value_type;
		if (blobSizeActual % sizeof(ElemT) != 0)
		{
			throw std::runtime_error("Blob size not a multiple of element size");
		}

		data.m_vecRegisters.resize(blobSizeActual / sizeof(ElemT));
		std::memcpy(data.m_vecRegisters.data(), blob, blobSizeActual);

		//const uint32_t blobSizeColumn = sqlite3_column_int(stmt, 5);
		//int blobSizeActual = sqlite3_column_bytes(stmt, 6);

		//if (blobSizeColumn != blobSizeActual)
		//{
		//	throw std::runtime_error("Blob size mismatch");
		//}

		//const void* blob = sqlite3_column_blob(stmt, 6);
		//std::memcpy(&data.m_vecRegisters, blob, blobSizeActual);

		const auto* mnemonic = sqlite3_column_text(stmt, 7);
		data.m_strMnemonic = mnemonic ? reinterpret_cast<const char*>(mnemonic) : "";

		const auto* opcode = sqlite3_column_text(stmt, 8);
		data.m_strOpcode = opcode ? reinterpret_cast<const char*>(opcode) : "";

		const auto* cTimestamp = sqlite3_column_text(stmt, 9);
		data.m_strCreatedTimestamp = cTimestamp ? reinterpret_cast<const char*>(cTimestamp) : "";

	}

	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaMapThreadsData& data)
	{
		data.m_u64Id = sqlite3_column_int64(stmt, 0);
		data.m_u32ResultsId = sqlite3_column_int(stmt, 1);
		data.m_u32BinaryId = sqlite3_column_int(stmt, 2);
		data.m_u32ThreadId = sqlite3_column_int(stmt, 3);
		data.m_u32ThreadNum = sqlite3_column_int(stmt, 4);
		data.m_u64ThreadTraps = sqlite3_column_int64(stmt, 5);
		data.m_u64RipOffset = sqlite3_column_int64(stmt, 6);
		data.m_u64RipHitOrder = sqlite3_column_int64(stmt, 7);
		data.m_u64RipTimesHit = sqlite3_column_int64(stmt, 8);

		const auto* mnemonic = sqlite3_column_text(stmt, 9);
		data.m_strMnemonic = mnemonic ? reinterpret_cast<const char*>(mnemonic) : "";

		const auto* opcode = sqlite3_column_text(stmt, 10);
		data.m_strOpcode = opcode ? reinterpret_cast<const char*>(opcode) : "";

		const auto* cTimestamp = sqlite3_column_text(stmt, 11);
		data.m_strCreatedTimestamp = cTimestamp ? reinterpret_cast<const char*>(cTimestamp) : "";

		const auto* uTimestamp = sqlite3_column_text(stmt, 12);
		data.m_strUpdatedTimestamp = uTimestamp ? reinterpret_cast<const char*>(uTimestamp) : "";
	}

	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaThreadMetadataData& data)
	{
		data.m_u64Id = sqlite3_column_int64(stmt, 0);
		data.m_u32ResultsId = sqlite3_column_int(stmt, 1);
		data.m_u32ThreadId = sqlite3_column_int(stmt, 2);
		data.m_u32ThreadNum = sqlite3_column_int(stmt, 3);
		data.m_u64ThreadBase = sqlite3_column_int64(stmt, 4);
		data.m_u64ThreadBaseOffset = sqlite3_column_int64(stmt, 5);
		data.m_u64ThreadAddr = sqlite3_column_int64(stmt, 6);
		data.m_u64ThreadAddrOffset = sqlite3_column_int64(stmt, 7);
		data.m_u32BinaryId = sqlite3_column_int(stmt, 8);
		int blobSizeActual = sqlite3_column_bytes(stmt, 9);
		const void* blob = sqlite3_column_blob(stmt, 9);
		using ElemT = typename std::decay_t<decltype(data.m_vecTeb)>::value_type;
		if (blobSizeActual % sizeof(ElemT) != 0)
		{
			throw std::runtime_error("Blob size not a multiple of element size");
		}
		data.m_vecTeb.resize(blobSizeActual / sizeof(ElemT));
		std::memcpy(data.m_vecTeb.data(), blob, blobSizeActual);
		const auto* cTimestamp = sqlite3_column_text(stmt, 10);
		data.m_strCreatedTimestamp = cTimestamp ? reinterpret_cast<const char*>(cTimestamp) : "";
	}

	static inline void SelectAllDataRead(sqlite3_stmt* stmt, SchemaWindowsData& data)
	{
		data.m_u64Id = sqlite3_column_int64(stmt, 0);
		data.m_u32ResultsId = sqlite3_column_int(stmt, 1);
		data.m_u64Address = sqlite3_column_int64(stmt, 2);

		const uint32_t blobSizeColumn = sqlite3_column_int(stmt, 3);
		int blobSizeActual = sqlite3_column_bytes(stmt, 4);

		if (blobSizeColumn != static_cast<uint32_t>(blobSizeActual))
		{
			throw std::runtime_error("Blob size mismatch");
		}

		const void* blob = sqlite3_column_blob(stmt, 4);

		using ElemT = typename std::decay_t<decltype(data.m_vecData)>::value_type;
		if (blobSizeActual % sizeof(ElemT) != 0)
		{
			throw std::runtime_error("Blob size not a multiple of element size");
		}

		data.m_vecData.resize(blobSizeActual / sizeof(ElemT));
		std::memcpy(data.m_vecData.data(), blob, blobSizeActual);

		const auto* name = sqlite3_column_text(stmt, 5);
		data.m_strDataStructName = name ? reinterpret_cast<const char*>(name) : "";

		const auto* cTimestamp = sqlite3_column_text(stmt, 6);
		data.m_strCreatedTimestamp = cTimestamp ? reinterpret_cast<const char*>(cTimestamp) : "";

	}

	static inline void SelectCount(sqlite3_stmt* stmt, uint64_t& data)
	{
		data = sqlite3_column_int64(stmt, 0);
	}

	static inline void SelectUniqueThreadIds(sqlite3_stmt* stmt, uint32_t& data)
	{
		data = sqlite3_column_int(stmt, 0);
	}

	static inline void SelectGetTotalRipHitCount(sqlite3_stmt* stmt, uint32_t& data)
	{
		data = sqlite3_column_int(stmt, 0);
	}
};

#endif