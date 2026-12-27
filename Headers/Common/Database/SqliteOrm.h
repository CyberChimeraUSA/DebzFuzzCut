#ifndef SQLITE_ORM
#define SQLITE_ORM

#include <sqlite3.h>
#include "../Data/ConstantsData.h"
#include "../../DataStore/DataStoreContainers.h"
#include "SqlError.h"
#include "SqlQueriesHelpers.h"
#include "SqliteOrmBinders.h"
#include "SqliteOrmSelectors.h"

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include <format>

class SqliteOrm
{
private:

	struct StmtGuard
	{
		sqlite3_stmt*& s;
		~StmtGuard()
		{
			sqlite3_reset(s);
			sqlite3_clear_bindings(s);
		}
	};

	std::unordered_map<std::string, sqlite3_stmt*> m_umapStatementsCache;

	struct Sqlite3Deleter 
	{
		void operator()(sqlite3* db) const noexcept
		{
			if (db) sqlite3_close_v2(db);
		}
	};

	//ID -> Connection map. Keeps multiple root execs opening database
	inline static DataStoreContainerScalars<uint32_t, std::shared_ptr<sqlite3>> m_dsIdToHandles;

public:

	//IMPORTANT: Destructor and static/stateful map is challenging. Skip for now and ensure things are manually closed
	~SqliteOrm()
	{
		//CloseConnections();
		for (auto& [key, value] : m_umapStatementsCache)
		{
			if (value != nullptr)
			{
				sqlite3_finalize(value);
			}
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Close all connections
	/// </summary>
	//-------------------------------------------
	void CloseConnections()
	{
		auto values = m_dsIdToHandles.GetValues();
		for (const auto& [key, value] : values)
		{
			CloseConnection(key);
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Close unique connection
	/// </summary>
	/// <param name="id"></param>
	//-------------------------------------------
	void CloseConnection(uint32_t id)
	{
		//Get the handle
		auto value = m_dsIdToHandles.GetValue(id);
		if (value != std::nullopt)
		{
			//Get the value
			auto conn = value.value().get();
			if (nullptr == conn)
			{
				throw SqlError("Failed to close connection, handle was null");
			}

			auto isClosed = sqlite3_close_v2(conn);
			if (SQLITE_OK != isClosed)
			{
				std::string errMsg = conn ? sqlite3_errmsg(conn) : "sqlite3_open_v2 failed";
				throw SqlError(errMsg);
			}

			value.value().reset();
		}

		auto isErased = m_dsIdToHandles.EraseValue(id);
	}

	//-------------------------------------------
	/// <summary>
	/// Drops table based on type
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="id"></param>
	//-------------------------------------------
	template<typename T>
	inline void DropTable(uint32_t id)
	{
		const std::string query = SqlQueriesHelpers::GetDropTableQuery(T{});
		WrapperExec(id, query);
	}

	//-------------------------------------------
	/// <summary>
	/// Get record count based on type
	///		- Statement is cached for a query, these are finalized upon class destruction
	///		- Statement reset/cleared by StmtGuard
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="id"></param>
	/// <returns></returns>
	//-------------------------------------------
	template<typename T>
	inline uint64_t GetCount(uint32_t id)
	{
		uint64_t data = 0;

		//Get query, used as key
		sqlite3_stmt* stmt = nullptr;
		const std::string query = SqlQueriesHelpers::GetCount(T{});

		//Cache lookup
		auto isStmtFound = m_umapStatementsCache.find(query);
		if (m_umapStatementsCache.end() == isStmtFound)
		{
			WrapperPrepare(id, query, stmt);
			m_umapStatementsCache[query] = stmt;
		}
		else
		{
			stmt = m_umapStatementsCache[query];
		}

		//sqlite3_reset and sqlite3_clear_bindings called in destructor
		StmtGuard guard{ stmt };

		int step = SQLITE_ROW;
		while (SQLITE_ROW == (step = WrapperStep(stmt,id)))
		{
			SqliteOrmSelectors::SelectCount(stmt, data);
		}

		return data;
	}

	template<typename T>
	inline std::vector<uint32_t> GetUniqueThreadNumbers(uint32_t id)
	{
		std::vector<uint32_t> values;

		//Get query, used as key
		sqlite3_stmt* stmt = nullptr;
		const std::string query = SqlQueriesHelpers::GetUniqueThreadNumbers(T{});

		//Cache lookup
		auto isStmtFound = m_umapStatementsCache.find(query);
		if (m_umapStatementsCache.end() == isStmtFound)
		{
			WrapperPrepare(id, query, stmt);
			m_umapStatementsCache[query] = stmt;
		}
		else
		{
			stmt = m_umapStatementsCache[query];
		}

		//sqlite3_reset and sqlite3_clear_bindings called in destructor
		StmtGuard guard{ stmt };

		int step = SQLITE_ROW;
		while (SQLITE_ROW == (step = WrapperStep(stmt,id)))
		{
			uint32_t data = 0;
			SqliteOrmSelectors::SelectUniqueThreadIds(stmt, data);
			values.push_back(data);
		}

		return values;
	}

	template<typename T>
	inline std::vector<uint32_t> GetTotalRipHitCount(uint32_t id)
	{
		std::vector<uint32_t> values;

		//Get query, used as key
		sqlite3_stmt* stmt = nullptr;
		const std::string query = SqlQueriesHelpers::GetGetTotalRipHitCount(T{});

		//Cache lookup
		auto isStmtFound = m_umapStatementsCache.find(query);
		if (m_umapStatementsCache.end() == isStmtFound)
		{
			WrapperPrepare(id, query, stmt);
			m_umapStatementsCache[query] = stmt;
		}
		else
		{
			stmt = m_umapStatementsCache[query];
		}

		//sqlite3_reset and sqlite3_clear_bindings called in destructor
		StmtGuard guard{ stmt };

		int step = SQLITE_ROW;
		while (SQLITE_ROW == (step = WrapperStep(stmt,id)))
		{
			uint32_t data = 0;
			SqliteOrmSelectors::SelectGetTotalRipHitCount(stmt, data);
			values.push_back(data);
		}

		return values;
	}

	//-------------------------------------------
	/// <summary>
	/// Inserts data for a transaction
	///		- Statement is cached for a query, these are finalized upon class destruction
	///		- Statement reset/cleared by StmtGuard
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="id"></param>
	/// <param name="data"></param>
	//-------------------------------------------
	template<typename T>
	inline void InsertData(uint32_t id, const T& data)
	{
		//Get query, used as key
		const std::string query = SqlQueriesHelpers::GetInsertDataQuery(T{});
		sqlite3_stmt* stmt = nullptr;

		//Cache lookup
		auto isStmtFound = m_umapStatementsCache.find(query);
		if (m_umapStatementsCache.end() == isStmtFound)
		{
			WrapperPrepare(id, query, stmt);
			m_umapStatementsCache[query] = stmt;
		}
		else
		{
			stmt = m_umapStatementsCache[query];
		}

		//sqlite3_reset and sqlite3_clear_bindings called in destructor
		StmtGuard guard{ stmt };

		SqliteOrmBinders::BindDataInsert(stmt, data);
		WrapperStep(stmt,id);
	}

	//-------------------------------------------
	/// <summary>
	/// Creates table based on type
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="id"></param>
	//-------------------------------------------
	template<typename T>
	inline void MakeTable(uint32_t id)
	{
		const std::string query = SqlQueriesHelpers::GetCreateTableQuery(T{});
		WrapperExec(id, query);
	}

	//-------------------------------------------
	/// <summary>
	/// Open's a database connection
	/// </summary>
	/// <param name="id"></param>
	/// <param name="dbPath"></param>
	/// <param name="flags"></param>
	//-------------------------------------------
	void OpenConnection(uint32_t id, std::string dbPath, int flags = SQLITE_OPEN_READONLY | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI)
	{
		//Only root executive can open database for write
		if (id != ConstRootExecId && (flags & SQLITE_OPEN_READWRITE))
		{
			throw SqlError("Only root executive can open database for write");
		}

		//Only open '1' connetion per unique ID
		if (m_dsIdToHandles.GetValue(id).has_value())
		{
			throw SqlError("Connection already open");
		}

		sqlite3* conn = nullptr;

		//Open connection
		auto isOpen = sqlite3_open_v2(dbPath.c_str(), &conn, flags, nullptr);
		if (SQLITE_OK != isOpen)
		{
			std::string errMsg = conn ? sqlite3_errmsg(conn) : "sqlite3_open_v2 failed";

			if (conn)
			{
				auto isClosed = sqlite3_close_v2(conn);
			}

			throw SqlError(errMsg);
		}

		WrapperExec(conn, "PRAGMA foreign_keys=ON;");
		WrapperExec(conn, "PRAGMA journal_mode=WAL;");
		WrapperExec(conn, "PRAGMA synchronous=NORMAL;");
		WrapperExec(conn, "PRAGMA temp_store=MEMORY;");
		WrapperExec(conn, "PRAGMA cache_size=-2000;");
		WrapperExec(conn, "PRAGMA busy_timeout=10000;");

		//Option 1
		//using SqlitePtr = std::unique_ptr<sqlite3, Sqlite3Deleter>;
		//m_dsIdToHandles.AddValue(id, std::move(SqlitePtr(conn)));

		//Option 2
		m_dsIdToHandles.AddValue(id, std::shared_ptr<sqlite3>(conn, Sqlite3Deleter{}));
	}

	//-------------------------------------------
	/// <summary>
	/// Get all records based on type
	///		- Statement is cached for a query, these are finalized upon class destruction
	///		- Statement reset/cleared by StmtGuard
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="id"></param>
	/// <returns></returns>
	//-------------------------------------------
	template<typename T>
	inline std::vector<T>ReadAllData(uint32_t id)
	{
		std::vector<T> data;

		//Get query, used as key
		sqlite3_stmt* stmt = nullptr;
		const std::string query = SqlQueriesHelpers::GetReadAllRecordsDataQuery(T{});

		//Cache lookup
		auto isStmtFound = m_umapStatementsCache.find(query);
		if (m_umapStatementsCache.end() == isStmtFound)
		{
			WrapperPrepare(id, query, stmt);
			m_umapStatementsCache[query] = stmt;
		}
		else
		{
			stmt = m_umapStatementsCache[query];
		}

		//sqlite3_reset and sqlite3_clear_bindings called in destructor
		StmtGuard guard{ stmt };

		int step = SQLITE_ROW;
		while (SQLITE_ROW == (step = WrapperStep(stmt,id)))
		{
			T value;
			SqliteOrmSelectors::SelectAllDataRead(stmt, value);
			data.push_back(value);
		}

		return data;
	}

	//-------------------------------------------
	/// <summary>
	/// Execute a 'BEGIN TRANSACTION' statement
	/// </summary>
	/// <param name="id"></param>
	//-------------------------------------------
	void TransactionBegin(uint32_t id)
	{
		WrapperExec(id, "BEGIN TRANSACTION;");
	}

	//-------------------------------------------
	/// <summary>
	/// Execute a 'COMMIT' statement
	/// </summary>
	/// <param name="id"></param>
	//-------------------------------------------
	void TransactionCommit(uint32_t id)
	{
		WrapperExec(id, "COMMIT;");
	}

	//-------------------------------------------
	/// <summary>
	/// Execute a 'ROLLBACK' statement
	/// </summary>
	/// <param name="id"></param>
	//-------------------------------------------
	void TransactionRollback(uint32_t id)
	{
		WrapperExec(id, "ROLLBACK;");
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_clear_bindings
	/// </summary>
	/// <param name="stmt"></param>
	//-------------------------------------------
	void WrapperClearBindings(sqlite3_stmt* stmt)
	{
		if (SQLITE_OK != sqlite3_clear_bindings(stmt))
		{
			std::string errMsg = "sqlite3_clear_bindings failed";
			throw SqlError(errMsg);
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_exec
	/// </summary>
	/// <param name="id"></param>
	/// <param name="query"></param>
	//-------------------------------------------
	void WrapperExec(uint32_t id, std::string query)
	{
		if (!m_dsIdToHandles.GetValue(id).has_value())
		{
			throw SqlError("Connection not open");
		}

		auto conn = m_dsIdToHandles.GetValue(id).value();
		WrapperExec(conn.get(), query);
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_exec
	/// </summary>
	/// <param name="conn"></param>
	/// <param name="query"></param>
	//-------------------------------------------
	void WrapperExec(sqlite3* conn, std::string query)
	{
		char* err = nullptr;
		if (SQLITE_OK != sqlite3_exec(conn, query.c_str(), nullptr, nullptr, &err))
		{
			std::string errMsg = conn ? sqlite3_errmsg(conn) : "sqlite3_exec failed";
			sqlite3_free(err);
			throw SqlError(errMsg);
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_finalize
	/// </summary>
	/// <param name="stmt"></param>
	//-------------------------------------------
	void WrapperFinalize(sqlite3_stmt* stmt)
	{
		if (SQLITE_OK != sqlite3_finalize(stmt))
		{
			std::string errMsg = "sqlite3_finalize failed";
			throw SqlError(errMsg);
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_last_insert_rowid
	/// </summary>
	/// <param name="stmt"></param>
	//-------------------------------------------
	uint64_t WrapperGetLastRowId(uint32_t id)
	{
		if (!m_dsIdToHandles.GetValue(id).has_value())
		{
			throw SqlError("Connection not open");
		}

		auto conn = m_dsIdToHandles.GetValue(id).value();
		return WrapperGetLastRowId(conn.get());
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_last_insert_rowid
	/// </summary>
	/// <param name="stmt"></param>
	//-------------------------------------------
	uint64_t WrapperGetLastRowId(sqlite3* conn)
	{
		return static_cast<uint64_t>(sqlite3_last_insert_rowid(conn));
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_prepare_v2
	/// </summary>
	/// <param name="conn"></param>
	/// <param name="query"></param>
	//-------------------------------------------
	void WrapperPrepare(uint32_t id, std::string query, sqlite3_stmt*& stmt)
	{
		if (!m_dsIdToHandles.GetValue(id).has_value())
		{
			throw SqlError("Connection not open");
		}

		//auto conn = m_dsIdToHandles.GetValue(id).value().get();
		auto conn = m_dsIdToHandles.GetValue(id).value();
		WrapperPrepare(conn.get(), query, stmt);
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_prepare_v2
	/// </summary>
	/// <param name="conn"></param>
	/// <param name="query"></param>
	/// <param name="stmt"></param>
	//-------------------------------------------
	void WrapperPrepare(sqlite3* conn, std::string query, sqlite3_stmt*& stmt)
	{
		char* err = nullptr;
		if (SQLITE_OK != sqlite3_prepare_v2(conn, query.c_str(), -1, &stmt, nullptr))
		{
			std::string errMsg = conn ? sqlite3_errmsg(conn) : "sqlite3_prepare_v2 failed";
			throw SqlError(errMsg);
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_reset
	/// </summary>
	/// <param name="stmt"></param>
	//-------------------------------------------
	void WrapperReset(sqlite3_stmt* stmt)
	{
		if (SQLITE_OK != sqlite3_reset(stmt))
		{
			std::string errMsg = "sqlite3_reset failed";
			throw SqlError(errMsg);
		}
	}

	//-------------------------------------------
	/// <summary>
	/// Wrapper for sqlite3_step
	/// </summary>
	/// <param name="stmt"></param>
	/// <returns></returns>
	//-------------------------------------------
	int WrapperStep(sqlite3_stmt* stmt, uint32_t id)
	{
		auto rc = sqlite3_step(stmt);

		if (SQLITE_DONE == rc || SQLITE_ROW == rc)
		{
			return rc;
		}
		else
		{
			auto conn = m_dsIdToHandles.GetValue(id).value();

			int ext = sqlite3_extended_errcode(conn.get());
			const char* msg = sqlite3_errmsg(conn.get());
			std::string errMsg = "sqlite3_step failed with error code: " + std::to_string(rc) + 
				" | Error message: " + msg;
			throw SqlError(errMsg);
		}
	}
};

#endif