#ifndef SQL_QUERIES
#define SQL_QUERIES


class SqlQueries
{
public:

	//-------------------------------------------------------------------
	//Spine Summary: 
	// 	   Takes user provided arguments. 
	//	   Allows control at the top-most level.
	//	   Ensures uniqueness accross tests/runs.
	// 	   Record in Spine indicates a single execution
	//-------------------------------------------------------------------
#pragma region SPINE
	static inline std::string Sqlite_CreateTable_Spine =
		"CREATE TABLE IF NOT EXISTS Spine "
		"("
		"RunId		INTEGER PRIMARY KEY NOT NULL, " //User Provided
		"RunName	TEXT, "			   //User Provided (Nice Name)
		"RunType	TEXT, "			   //User Provided (Prod/Test)
		"StartTime	DATETIME NOT NULL DEFAULT(strftime('%Y-%m-%d %H:%M:%f', 'now')), "
		"UNIQUE(RunId, RunType, RunName)"
		");";

	static inline std::string Sqlite_DropTable_Spine =
		"DROP TABLE IF EXISTS Spine;";

	static inline std::string Sqlite_InsertTable_Spine =
		"INSERT INTO Spine "
		"("
		"RunId,"
		"RunName,"
		"RunType"
		")"
		"VALUES(?,?,?);";

	static inline std::string Sqlite_ReadAllRecords_Spine =
		"SELECT * FROM Spine;";

	static inline std::string Sqlite_GetCount_Spine =
		"SELECT COUNT(*) FROM Spine";
#pragma endregion

	//-------------------------------------------------------------------
	//Results Summary: 
	// 	  Each 'operational' executive will be given a record
	//		- Multiple of same 'operational' executive can exist if ExecutiveId is unique
	//			- Example: We can 'MapThreads' of 10 different/same executables as long as ExecutiveId is unique

	//-------------------------------------------------------------------
#pragma region RESULTS

	static inline std::string Sqlite_CreateTable_Results =
		"CREATE TABLE IF NOT EXISTS Results "
		"("
		"ResultId		INTEGER PRIMARY KEY NOT NULL, "
		"RunId			INTEGER NOT NULL REFERENCES Spine(RunId) ON DELETE CASCADE, " //Reference the Run (Single Execution)
		"ExecutiveId	INTEGER NOT NULL, " //Random Exec Id (Stored within Exec class)
		"ExecutiveType	TEXT NOT NULL, "	//Fixed Exec Type (MapThreads, Fuzzing, PathManip., etc.)
		"Executable		TEXT, "				//Exe Path
		"ExecutableArgs TEXT, "				//Exe Args
		"UNIQUE(RunId, ExecutiveId, ExecutiveType) "
		");";

	static inline std::string Sqlite_InsertTable_Results =
		"INSERT INTO Results "
		"("
		"ResultId,"
		"RunId,"
		"ExecutiveId,"
		"ExecutiveType,"
		"Executable,"
		"ExecutableArgs"
		")"
		"VALUES(?,?,?,?,?,?);";

	static inline std::string Sqlite_DropTable_Results =
		"DROP TABLE IF EXISTS Results;";

	static inline std::string Sqlite_ReadAllRecords_Results =
		"SELECT * FROM Results;";

	static inline std::string Sqlite_GetCount_Results =
		"SELECT COUNT(*) FROM Results";
#pragma endregion

#pragma region BINARIES

	static inline std::string Sqlite_CreateTable_Binaries =
		"CREATE TABLE IF NOT EXISTS Binaries "
		"("
		"BinaryId			INTEGER PRIMARY KEY NOT NULL, "
		"ResultId			INTEGER NOT NULL REFERENCES Results(ResultId) ON DELETE CASCADE, "
		"BinaryPath			TEXT NOT NULL, "
		"BinarySize			INTEGER, "
		"BinaryBase			INTEGER, "
		"BinaryEntryPoint	INTEGER, "
		"Metadata			TEXT NOT NULL, "
		"UNIQUE(ResultId, BinaryPath, BinarySize, BinaryBase, BinaryEntryPoint, Metadata)"
		");";

	static inline std::string Sqlite_InsertTable_Binaries =
		"INSERT INTO Binaries "
		"("
		"BinaryId,"
		"ResultId,"
		"BinaryPath,"
		"BinarySize,"
		"BinaryBase,"
		"BinaryEntryPoint,"
		"Metadata"
		")"
		"VALUES(?,?,?,?,?,?,?);";

	static inline std::string Sqlite_DropTable_Binaries =
		"DROP TABLE IF EXISTS Binaries;";

	static inline std::string Sqlite_ReadAllRecords_Binaries =
		"SELECT * FROM Binaries;";

	static inline std::string Sqlite_GetCount_Binaries =
		"SELECT COUNT(*) FROM Binaries";
#pragma endregion

#pragma region MAP_THREADS
	static inline std::string Sqlite_CreateTable_MapThreads =
		"CREATE TABLE IF NOT EXISTS MapThreads "
		"("
		"Id          INTEGER PRIMARY KEY AUTOINCREMENT," //PK
		"ResultId    INTEGER NOT NULL REFERENCES Results(ResultId) ON DELETE CASCADE, "	 //FK
		"BinaryId    INTEGER NOT NULL REFERENCES Binaries(BinaryId) ON DELETE CASCADE, " //FK
		"ThreadId    INTEGER, "			 //Optional Thread ID
		"ThreadNum   INTEGER NOT NULL, " //Required Thread Number (Tracked by app)
		"ThreadTraps INTEGER, "			 //Optional Steps/Traps issued
		"RipOffset   INTEGER NOT NULL, " //Required offset
		"RipHitOrder INTEGER NOT NULL, " //Required order hit (default to 0 and let DB handle incrementing)
		"RipHitCount INTEGER, "			 //Optional time address was hit
		"Mnemonic    TEXT NOT NULL, "	 //Required mnemonic
		"Opcode      TEXT NOT NULL, "	 //Required opcode
		"TimeStampC  TEXT NOT NULL DEFAULT(strftime('%Y-%m-%d %H:%M:%f', 'now')), "
		"TimeStampU  TEXT NOT NULL DEFAULT(strftime('%Y-%m-%d %H:%M:%f', 'now')), "
		"Metadata    TEXT, "
		"UNIQUE(ResultId, BinaryId, ThreadNum, RipOffset, Mnemonic, Opcode)"
		")";

	static inline std::string Sqlite_InsertTable_MapThreads =
		"INSERT INTO MapThreads "
		"("
		"ResultId,"
		"BinaryId,"
		"ThreadId,"
		"ThreadNum,"
		"ThreadTraps,"
		"RipOffset,"
		"RipHitOrder,"
		"RipHitCount,"
		"Mnemonic,"
		"Opcode,"
		"TimeStampC,"
		"TimeStampU,"
		"Metadata"
		")"
		"VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?) "
		"ON CONFLICT(ResultId, BinaryId, ThreadNum, RipOffset, Mnemonic, Opcode) "
		"DO UPDATE SET RipHitCount = RipHitCount + 1,"		  //On-Conflict - Increment RipHitCount
		"TimeStampU = strftime('%Y-%m-%d %H:%M:%f', 'now'),"  //On-Conflict - Update Timestamp
		"ThreadTraps = excluded.ThreadTraps;";				  //On-Conflict - ThreadTraps updates allowed with latest value

	static inline std::string Sqlite_DropTable_MapThreads =
		"DROP TABLE IF EXISTS MapThreads;";

	static inline std::string Sqlite_ReadAllRecords_MapThreads =
		"SELECT * FROM MapThreads;";

	static inline std::string Sqlite_GetCount_MapThreads =
		"SELECT COUNT(*) FROM MapThreads";

	static inline std::string Sqlite_GetUniqueThreadNumbers_MapThreads =
		"SELECT DISTINCT ThreadNum FROM MapThreads;";

	static inline std::string Sqlite_GetUniqueThreadIds_MapThreads =
		"SELECT DISTINCT ThreadId FROM MapThreads;";

	static inline std::string Sqlite_GetTotalRipHitCount_MapThreads =
		"SELECT SUM(RipHitCount) FROM MapThreads;";

#pragma endregion

		//-------------------------------------------------------------------
		//RegSnap Summary: 
		// 	  Tracks snaphots without unique contraints. Data can be correlated with MapThreads
		//-------------------------------------------------------------------
#pragma region REG_SNAPSHOT

		static inline std::string Sqlite_CreateTable_RegSnap =
		"CREATE TABLE IF NOT EXISTS RegisterSnapshot "
		"("
		"Id          INTEGER PRIMARY KEY AUTOINCREMENT," //PK
		"ResultId    INTEGER NOT NULL REFERENCES Results(ResultId) ON DELETE CASCADE, "	 //FK
		"BinaryId    INTEGER NOT NULL REFERENCES Binaries(BinaryId) ON DELETE CASCADE, " //FK
		"ThreadNum   INTEGER NOT NULL, " //Required Thread Number (Tracked by app)
		"RipOffset   INTEGER NOT NULL, " //Required offset
		"RegSnapSize INTEGER NOT NULL, " //Required size
		"RegSnap     BLOB NOT NULL, " //Required snapshot blob
		"Mnemonic    TEXT, "		  //Optional mnemonic
		"Opcode      TEXT, "		  //Optional opcode
		"TimeStampC  TEXT NOT NULL DEFAULT(strftime('%Y-%m-%d %H:%M:%f', 'now')) "
		");";

	static inline std::string Sqlite_InsertTable_RegSnap =
		"INSERT INTO RegisterSnapshot "
		"("
		"ResultId,"
		"BinaryId,"
		"ThreadNum,"
		"RipOffset,"
		"RegSnapSize,"
		"RegSnap,"
		"Mnemonic,"
		"Opcode,"
		"TimeStampC"
		")"
		"VALUES(?,?,?,?,?,?,?,?,?);";

	static inline std::string Sqlite_DropTable_RegSnap =
		"DROP TABLE IF EXISTS RegisterSnapshot;";

	static inline std::string Sqlite_ReadAllRecords_RegSnap =
		"SELECT * FROM RegisterSnapshot;";

	static inline std::string Sqlite_GetCount_RegSnap =
		"SELECT COUNT(*) FROM RegisterSnapshot";
#pragma endregion

#pragma region THREAD_METADATA

	static inline std::string Sqlite_CreateTable_ThreadMetadata =
		"CREATE TABLE IF NOT EXISTS ThreadMetadata "
		"("
		"Id						INTEGER PRIMARY KEY AUTOINCREMENT," //PK
		"ResultId				INTEGER NOT NULL REFERENCES Results(ResultId) ON DELETE CASCADE, "	 //FK
		"ThreadId				INTEGER, "
		"ThreadNum				INTEGER, "
		"ThreadBase				INTEGER, "
		"ThreadBaseOffet		INTEGER, "
		"ThreadStartAddr		INTEGER, "
		"ThreadStartAddrOffset	INTEGER, "
		"ThreadStartBinaryId    INTEGER, " //FKish
		"Teb					BLOB, "
		"TimeStampC				TEXT NOT NULL DEFAULT(strftime('%Y-%m-%d %H:%M:%f', 'now')) "
		");";

	static inline std::string Sqlite_InsertTable_ThreadMetadata =
		"INSERT INTO ThreadMetadata "
		"("
		"ResultId,"
		"ThreadId,"
		"ThreadNum,"
		"ThreadBase,"
		"ThreadBaseOffet,"
		"ThreadStartAddr,"
		"ThreadStartAddrOffset,"
		"ThreadStartBinaryId,"
		"Teb,"
		"TimeStampC"
		")"
		"VALUES(?,?,?,?,?,?,?,?,?,?);";

	static inline std::string Sqlite_DropTable_ThreadMetadata =
		"DROP TABLE IF EXISTS ThreadMetadata;";

	static inline std::string Sqlite_ReadAllRecords_ThreadMetadata =
		"SELECT * FROM ThreadMetadata;";

	static inline std::string Sqlite_GetCount_ThreadMetadata =
		"SELECT COUNT(*) FROM ThreadMetadata";
#pragma endregion

#pragma region PROCESS_METADATA

#pragma endregion

#pragma region WINDOWS_METADATA

	static inline std::string Sqlite_CreateTable_WindowsDataStructures =
		"CREATE TABLE IF NOT EXISTS WindowsDataStructures "
		"("
		"Id					INTEGER PRIMARY KEY AUTOINCREMENT," //PK
		"ResultId			INTEGER NOT NULL REFERENCES Results(ResultId) ON DELETE CASCADE, "	 //FK
		"Address			INTEGER NOT NULL, "	//Address
		"DataStructureSize  INTEGER NOT NULL, "	//Required size
		"DataStructure		BLOB NOT NULL, "			//Required ds blob
		"Name				TEXT, "					//Required name
		"TimeStampC			TEXT NOT NULL DEFAULT(strftime('%Y-%m-%d %H:%M:%f', 'now')) "
		");";

	static inline std::string Sqlite_InsertTable_WindowsDataStructures =
		"INSERT INTO WindowsDataStructures "
		"("
		"ResultId,"
		"Address,"
		"DataStructureSize,"
		"DataStructure,"
		"Name,"
		"TimeStampC"
		")"
		"VALUES(?,?,?,?,?,?);";

	static inline std::string Sqlite_DropTable_WindowsDataStructures =
		"DROP TABLE IF EXISTS WindowsDataStructures;";

	static inline std::string Sqlite_ReadAllRecords_WindowsDataStructures =
		"SELECT * FROM WindowsDataStructures;";

	static inline std::string Sqlite_GetCount_WindowsDataStructures =
		"SELECT COUNT(*) FROM WindowsDataStructures";

#pragma endregion
};


#endif