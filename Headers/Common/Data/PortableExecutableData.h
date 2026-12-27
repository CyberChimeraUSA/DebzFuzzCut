#ifndef PORTABLE_EXECUTABLE_DATA
#define PORTABLE_EXECUTABLE_DATA

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

class PortableExecutableData
{
public:

	static const uint32_t u32OrdinalFlag = 0x80000000;
	static const uint64_t u64OrdinalFlag = 0x8000000000000000;
	static const std::uint16_t u16Machinex64 = 0x8664;
	static const std::uint16_t u16Machinex86 = 0x14C;
	static const std::uint16_t u16Standard = 0x10B;
	static const std::uint16_t u16Plus = 0x20B;
	const std::uint8_t u8MagicM = 0x4D;
	const std::uint8_t u8MagicZ = 0x5A;
	const std::uint8_t u8MagicP = 0x50;
	const std::uint8_t u8MagicE = 0x45;

	const std::uint8_t u8CoffSigOffset = 0x3C;
	const std::uint8_t u8MzOffset = 0x0;

	const std::uint8_t u8MzSize = 0x2;
	const std::uint8_t u8CoffSigSize = 0x4;

	const std::uint8_t u8UnwindFlagNHandler = 0x0; // no exception or unwind handler
	const std::uint8_t u8UnwindFlagEHandler = 0x1; // has an exception handler
	const std::uint8_t u8UnwindFlagUHandler = 0x2; // has a termination (unwind) handler
	const std::uint8_t u8UnwindFlagChainInfo = 0x4; // UNWIND_INFO is a function fragment, chained

	const std::uint8_t u8UnwindCodePushNonVol = 0x0; // Push a nonvolatile integer register
	const std::uint8_t u8UnwindCodeAllocLarge = 0x1; // Allocate a large stack frame
	const std::uint8_t u8UnwindCodeAllocSmall = 0x2; // Allocate a small stack frame
	const std::uint8_t u8UnwindCodeSetFpReg = 0x3; // Establish frame pointer register
	const std::uint8_t u8UnwindCodeSaveNonVol = 0x4; // Save a nonvolatile register on the stack (small offset)
	const std::uint8_t u8UnwindCodeSaveNonVolFar = 0x5; // Save a nonvolatile register on the stack (full offset)
	const std::uint8_t u8UnwindCodeSaveXmm128 = 0x8; // Save an XMM register on the stack (small offset)
	const std::uint8_t u8UnwindCodeSaveXmm128Far = 0x9; // Save an XMM register on the stack (full offset)
	const std::uint8_t u8UnwindCodePushMachFrame = 0xA; // Push a machine frame (e.g. exception dispatch)


	const std::string strExportDir = "Export";
	const std::string strImportDir = "Import";
	const std::string strResourceDir = "Resource";
	const std::string strExceptionDir = "Exception";
	const std::string strSecurityDir = "Security";
	const std::string strBaseLocationDir = "BaseLocation";
	const std::string strDebug = "Debug";
	const std::string strArchitecture = "Architecture";
	const std::string strGlobalPtr = "GlobalPtr";
	const std::string strThreadLocalStorage = "ThreadLocalStorage";
	const std::string strLoadConfig = "LoadConfig";
	const std::string strBoundImport = "BoundImport";
	const std::string strImportAddress = "ImportAddress";
	const std::string strDelayImport = "DelayImport";
	const std::string strComDescriptor = "ComDescriptor";
	const std::string strReservedZeros = "ReservedZeros";

	enum class FrameRegisters
	{
		RAX = 0,
		RCX = 1,
		RDX = 2,
		RBX = 3,
		RSP = 4,
		RBP = 5,
		RSI = 6,
		RDI = 7,
		R8 = 8,
		R9 = 9,
		R10 = 10,
		R11 = 11,
		R12 = 12,
		R13 = 13,
		R14 = 14,
		R15 = 15,
		NONE = 255
	};

#pragma pack(push, 1)

	struct ImageDosHeader
	{
		uint16_t u16magic = 0;
		uint16_t u16cblp = 0;
		uint16_t u16cp = 0;
		uint16_t u16crlc = 0;
		uint16_t u16cparhdr = 0;
		uint16_t u16minalloc = 0;
		uint16_t u16maxalloc = 0;
		uint16_t u16ss = 0;
		uint16_t u16sp = 0;
		uint16_t u16csum = 0;
		uint16_t u16ip = 0;
		uint16_t u16cs = 0;
		uint16_t u16lfarlc = 0;
		uint16_t u16ovno = 0;
		uint16_t u16res[4];
		uint16_t u16oemid = 0;
		uint16_t u16oeminfo = 0;
		uint16_t u16res2[10];
		uint32_t u32lfanew = 0;
	};

	struct ImageSectionHeader
	{
		uint8_t  u8Name[8];
		uint32_t u32VirtualSize = 0;
		uint32_t u32VirtualAddress = 0;
		uint32_t u32SizeOfRawData = 0;
		uint32_t u32PointerToRawData = 0;
		uint32_t u32PointerToRelocations = 0;
		uint32_t u32PointerToLinenumbers = 0;
		uint16_t u16NumberOfRelocations = 0;
		uint16_t u16NumberOfLinenumbers = 0;
		uint32_t u32Characteristics = 0;
		ImageSectionHeader()
		{
			std::memset(u8Name, 0, 8);
		}
	};

	struct ImageCoffHeader
	{
		uint32_t u32Magic = 0;
		uint16_t u16Machine = 0;
		uint16_t u16NumberOfSections = 0;
		uint32_t u32TimeDateStamp = 0;
		uint32_t u32PointerToSymbolTable = 0;
		uint32_t u32NumberOfSymbols = 0;
		uint16_t u16SizeOfOptionalHeader = 0;
		uint16_t u16Characteristics = 0;
	};

	struct ImageOptionalHeader32
	{
		uint16_t u16Magic = 0;
		uint8_t  u8MajorLinkerVersion = 0;
		uint8_t  u8MinorLinkerVersion = 0;
		uint32_t u32SizeOfCode = 0;
		uint32_t u32SizeOfInitializedData = 0;
		uint32_t u32SizeOfUninitializedData = 0;
		uint32_t u32AddressOfEntryPoint = 0;
		uint32_t u32BaseOfCode = 0;
		uint32_t u32BaseOfData = 0;
		uint32_t u32ImageBase = 0;
		uint32_t u32SectionAlignment = 0;
		uint32_t u32FileAlignment = 0;
		uint16_t u16MajorOperatingSystemVersion = 0;
		uint16_t u16MinorOperatingSystemVersion = 0;
		uint16_t u16MajorImageVersion = 0;
		uint16_t u16MinorImageVersion = 0;
		uint16_t u16MajorSubsystemVersion = 0;
		uint16_t u16MinorSubsystemVersion = 0;
		uint32_t u32Win32VersionValue = 0;
		uint32_t u32SizeOfImage = 0;
		uint32_t u32SizeOfHeaders = 0;
		uint32_t u32CheckSum = 0;
		uint16_t u16Subsystem = 0;
		uint16_t u16DllCharacteristics = 0;
		uint32_t u32SizeOfStackReserve = 0;
		uint32_t u32SizeOfStackCommit = 0;
		uint32_t u32SizeOfHeapReserve = 0;
		uint32_t u32SizeOfHeapCommit = 0;
		uint32_t u32LoaderFlags = 0;
		uint32_t u32NumberOfRvaAndSizes = 0;
	};

	struct ImageOptionalHeader64
	{
		uint16_t u16Magic = 0;
		uint8_t  u8MajorLinkerVersion = 0;
		uint8_t  u8MinorLinkerVersion = 0;
		uint32_t u32SizeOfCode = 0;
		uint32_t u32SizeOfInitializedData = 0;
		uint32_t u32SizeOfUninitializedData = 0;
		uint32_t u32AddressOfEntryPoint = 0;
		uint32_t u32BaseOfCode = 0;
		uint64_t u64ImageBase = 0;
		uint32_t u32SectionAlignment = 0;
		uint32_t u32FileAlignment = 0;
		uint16_t u16MajorOperatingSystemVersion = 0;
		uint16_t u16MinorOperatingSystemVersion = 0;
		uint16_t u16MajorImageVersion = 0;
		uint16_t u16MinorImageVersion = 0;
		uint16_t u16MajorSubsystemVersion = 0;
		uint16_t u16MinorSubsystemVersion = 0;
		uint32_t u32Win32VersionValue = 0;
		uint32_t u32SizeOfImage = 0;
		uint32_t u32SizeOfHeaders = 0;
		uint32_t u32CheckSum = 0;
		uint16_t u16Subsystem = 0;
		uint16_t u16DllCharacteristics = 0;
		uint64_t u64SizeOfStackReserve = 0;
		uint64_t u64SizeOfStackCommit = 0;
		uint64_t u64SizeOfHeapReserve = 0;
		uint64_t u64SizeOfHeapCommit = 0;
		uint32_t u32LoaderFlags = 0;
		uint32_t u32NumberOfRvaAndSizes = 0;
	};

	struct ImageDirectory
	{
		uint32_t u32VirtualAddress = 0;
		uint32_t u32Size = 0;
	};

	struct ImageDirectories
	{
		ImageDirectory dataExport;
		ImageDirectory dataImport;
		ImageDirectory dataResource;
		ImageDirectory dataException;
		ImageDirectory dataSecurity;
		ImageDirectory dataBaseLocation;
		ImageDirectory dataDebug;
		ImageDirectory dataArchitecture;
		ImageDirectory dataGlobalPtr;
		ImageDirectory dataThreadLocalStorage;
		ImageDirectory dataLoadConfig;
		ImageDirectory dataBoundImport;
		ImageDirectory dataImportAddress;
		ImageDirectory dataDelayImport;
		ImageDirectory dataComDescriptor;
		ImageDirectory dataReservedZeros;
	};

	struct ImageImportTableEntry
	{
		uint32_t u32Characteristics = 0;
		uint32_t u32TimeDateStamp = 0;
		uint32_t u32ForwarderChain = 0;
		uint32_t u32Name = 0;
		uint32_t u32FirstThunk = 0;
	};

	struct ImageExportTable
	{
		uint32_t u32ExportFlags = 0;
		uint32_t u32TimeDateStamp = 0;
		uint16_t u16MajorVersion = 0;
		uint16_t u16MinorVersion = 0;
		uint32_t u32NameRva = 0;
		uint32_t u32OrdinalBase = 0;
		uint32_t u32AddressTable = 0;
		uint32_t u32NumNamePointers = 0;
		uint32_t u32ExportAddressRva = 0;
		uint32_t u32NamePointerRva = 0;
		uint32_t u32OrdinalTableRva = 0;
	};

	struct ImageExceptionTable
	{
		uint32_t u32BeginAddr = 0;
		uint32_t u32EndAddr = 0;
		uint32_t u32UnwindInfo = 0;
	};

	struct ImageThunkData32
	{
		union
		{
			uint32_t u32ForwarderString = 0;
			uint32_t u32Function;
			uint32_t u32Ordinal;
		} union32;
	};

	struct ImageImportTableThunkData64
	{
		union {
			uint64_t u64ForwarderString = 0;
			uint64_t u64Function;
			uint64_t u64Ordinal;
		} union64;
	};

	struct ImageUnwindCode
	{
		uint8_t u8CodeOffset = 0;
		uint8_t u8UnwindOp : 4 = 0;
		uint8_t u8OpInfo : 4 = 0;
	};

	struct ImageUnwindInfo {
		uint8_t u8Version : 3 = 0;
		uint8_t u8Flags : 5 = 0;
		uint8_t u8SizeOfProlog = 0;
		uint8_t u8CountOfCodes = 0;
		uint8_t u8FrameRegister : 4 = 0;
		uint8_t u8FrameOffset : 4 = 0;
	};

	struct ImageRuntimeFunction
	{
		uint32_t u32BeginAddr = 0;
		uint32_t u32EndAddr = 0;
		uint32_t u32UnwindInfo = 0;
	};

	struct ImageResourceTable {
		uint32_t u32Characteristics = 0;
		uint32_t u32TimeDateStamp = 0;
		uint16_t u16MajorVersion = 0;
		uint16_t u16MinorVersion = 0;
		uint16_t u16NumberOfNamedEntries = 0;
		uint16_t u16NumberOfIdEntries = 0;
	};

	struct ImageResourceEntry {
		union {
			struct {
				uint32_t u32NameOffset : 31;
				uint32_t u32NameIsString : 1;
			};
			uint32_t u32Name = 0;
			uint16_t u16Id;
		};
		union {
			uint32_t u32OffsetToData = 0;
			struct {
				uint32_t u32OffsetToDirectory : 31;
				uint32_t u32DataIsDirectory : 1;
			};
		};
	};

	struct ImageResourceDataEntry {
		uint32_t u32OffsetToData = 0;
		uint32_t u32Size = 0;
		uint32_t u32CodePage = 0;
		uint32_t u32Reserved = 0;
	};

	struct ImageLoadConfigTable64
	{
		uint32_t u32Size = 0;
		uint32_t u32TimeDateStamp = 0;
		uint16_t u16MajorVersion = 0;;
		uint16_t u16MinorVersion = 0;
		uint32_t u32GlobalFlagsClear = 0;
		uint32_t u32GlobalFlagsSet = 0;
		uint32_t u32CriticalSectionDefaultTimeout = 0;
		uint64_t u64DeCommitFreeBlockThreshold = 0;
		uint64_t u64DeCommitTotalFreeThreshold = 0;
		uint64_t u64LockPrefixTable = 0;
		uint64_t u64MaximumAllocationSize = 0;
		uint64_t u64VirtualMemoryThreshold = 0;
		uint64_t u64ProcessAffinityMask = 0;
		uint32_t u32ProcessHeapFlags = 0;
		uint16_t u16CSDVersion = 0;
		uint16_t u16DependentLoadFlags = 0;
		uint64_t u64EditList = 0;
		uint64_t u64SecurityCookie = 0;
		uint64_t u64SEHandlerTable = 0;
		uint64_t u64SEHandlerCount = 0;
		uint64_t u64GuardCFCheckFunctionPointer = 0;
		uint64_t u64GuardCFDispatchFunctionPointer = 0;
		uint64_t u64GuardCFFunctionTable = 0;
		uint64_t u64GuardCFFunctionCount = 0;
		uint32_t u32GuardFlags = 0;

		struct
		{
			uint16_t u16Flags = 0;
			uint16_t u16Catalog = 0;
			uint32_t u32CatalogOffset = 0;
			uint32_t u32Reserved = 0;
		} CodeIntegrity;

		uint64_t u64GuardAddressTakenIatEntryTable = 0;
		uint64_t u64GuardAddressTakenIatEntryCount = 0;
		uint64_t u64GuardLongJumpTargetTable = 0;
		uint64_t u64GuardLongJumpTargetCount = 0;
		uint64_t u64DynamicValueRelocTable = 0;
		uint64_t u64CHPEMetadataPointer = 0;
		uint64_t u64GuardRFFailureRoutine = 0;
		uint64_t u64GuardRFFailureRoutineFunctionPointer = 0;
		uint32_t u32DynamicValueRelocTableOffset = 0;
		uint16_t u16DynamicValueRelocTableSection = 0;
		uint16_t u16Reserved2 = 0;
		uint64_t u64GuardRFVerifyStackPointerFunctionPointer = 0;
		uint32_t u32HotPatchTableOffset = 0;
		uint32_t u32Reserved3 = 0;
		uint64_t u64EnclaveConfigurationPointer = 0;
		uint64_t u64VolatileMetadataPointer = 0;
		uint64_t u64GuardEHContinuationTable = 0;
		uint64_t u64GuardEHContinuationCount = 0;
		uint64_t u64GuardXFGCheckFunctionPointer = 0;
		uint64_t u64GuardXFGDispatchFunctionPointer = 0;
		uint64_t u64GuardXFGTableDispatchFunctionPointer = 0;
		uint64_t u64CastGuardOsDeterminedFailureMode = 0;
		uint64_t u64GuardMemcpyFunctionPointer = 0;
		uint64_t u64UmaFunctionPointers = 0;
	};

	struct ImageBaseRelocationTable
	{
		uint32_t u32VirtualAddress = 0;
		uint32_t u32SizeOfBlock = 0;
	};

	struct ImageCor20Header
	{
		uint32_t u32cb = 0;
		uint16_t u16MajorRuntimeVersion = 0;
		uint16_t u16MinorRuntimeVersion = 0;
		uint32_t u32MetaDataRVA = 0;
		uint32_t u32MetaDataSize = 0;
		uint32_t u32Flags = 0;
		uint32_t u32EntryPointToken = 0;
		uint32_t u32ResourcesRVA = 0;
		uint32_t u32ResourcesSize = 0;
		uint32_t u32StrongNameSignatureRVA = 0;
		uint32_t u32StrongNameSignatureSize = 0;
		uint32_t u32CodeManagerTableRVA = 0;
		uint32_t u32CodeManagerTableSize = 0;
		uint32_t u32VTableFixupsRVA = 0;
		uint32_t u32VTableFixupsSize = 0;
		uint32_t u32ExportAddressTableJumpsRVA = 0;
		uint32_t u32ExportAddressTableJumpsSize = 0;
		uint32_t u32ManagedNativeHeaderRVA = 0;
		uint32_t u32ManagedNativeHeaderSize = 0;
	};

	struct ImageTlsDirectory32
	{
		uint32_t u32StartAddressOfRawData = 0;
		uint32_t u32EndAddressOfRawData = 0;
		uint32_t u32AddressOfIndex = 0;
		uint32_t u32AddressOfCallBacks = 0;
		uint32_t u32SizeOfZeroFill = 0;
		uint32_t u32Characteristics = 0;
	};

	struct ImageTlsDirectory64
	{
		uint64_t u64StartAddressOfRawData = 0;
		uint64_t u64EndAddressOfRawData = 0;
		uint64_t u64AddressOfIndex = 0;
		uint64_t u64AddressOfCallBacks = 0;
		uint32_t u32SizeOfZeroFill = 0;
		uint32_t u32Characteristics = 0;
	};

	struct ImageDebugDirectory
	{
		uint32_t u32Characteristics = 0;
		uint32_t u32TimeDateStamp = 0;
		uint16_t u16MajorVersion = 0;
		uint16_t u16MinorVersion = 0;
		uint32_t u32Type = 0;
		uint32_t u32SizeOfData = 0;
		uint32_t u32AddressOfRawData = 0;
		uint32_t u32PointerToRawData = 0;
	};

	struct ImageDelayLoadDescriptor
	{
		uint32_t u32Attributes = 0;
		uint32_t u32NameRVA = 0;
		uint32_t u32ModuleHandleRVA = 0;
		uint32_t u32ImportAddressTableRVA = 0;
		uint32_t u32ImportNameTableRVA = 0;
		uint32_t u32BoundImportAddressTableRVA = 0;
		uint32_t u32UnloadInformationTableRVA = 0;
		uint32_t u32TimeDateStamp = 0;
	};
#pragma pack(pop)

	//////////////////////////////////////////////
	/// <summary>
	/// Metadata for ImageSectionHeader data objects
	/// - Stores section name as string
	/// - Stores end of section (both virtual and file pointer)
	/// </summary>
	//////////////////////////////////////////////
	struct SectionHeaderMetadata
	{
		std::string strSection = "";         //NiceName
		uint32_t u32VirtualAddressEnd = 0;   //Calculated
		uint32_t u32RawDataAddressEnd = 0;   //Calculated

		SectionHeaderMetadata() = default;
		SectionHeaderMetadata(
			uint32_t virtSize, //Virtual Size
			uint32_t virtStart,//Virtual Start
			uint32_t rawSize,  //Raw Size
			uint32_t rawStart) //Raw Start
		{
			u32VirtualAddressEnd = virtStart + virtSize;
			u32RawDataAddressEnd = rawStart + rawSize;
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Metadata for Directory data objects
	/// - Stores directory name as string
	/// - Stores section name as string
	/// </summary>
	//////////////////////////////////////////////
	struct DirectoryMetadata
	{
		std::string strDirectory = ""; //NiceName Directory
		std::string strSection = "";   //NiceName Section
		uint32_t u32RawDataAddressOffset = 0; 

		DirectoryMetadata() = default;
	};

	//////////////////////////////////////////////s
	/// <summary>
	/// Metadata for ThunkData64 data objects
	/// - Stores function name as string
	/// - Stores function ordinal
	/// - Stores function offset (file pointer)
	/// </summary>
	//////////////////////////////////////////////
	struct ImportTableThunkData64Metadata
	{
		std::string strFunctionName;
		uint64_t u64FunctionOrdinal = 0;
		uint64_t u64RawDataOffset = 0;

		ImportTableThunkData64Metadata() = default;
		ImportTableThunkData64Metadata(const std::string fxn, uint64_t fxnOrdinal, uint64_t thunkOffset)
			:strFunctionName(fxn), u64FunctionOrdinal(fxnOrdinal), u64RawDataOffset(thunkOffset)
		{

		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Metadata for ImportDirectory data objects
	/// - Stores first thunk (file pointer)
	/// - Stores dll name as string
	/// </summary>
	//////////////////////////////////////////////
	struct ImportTableEntryMetadata
	{
		uint32_t u32RawDataFirstThunk = 0;
		std::string strDllName = "";

		ImportTableEntryMetadata() = default;
		ImportTableEntryMetadata(uint32_t offset, std::string dll)
			:u32RawDataFirstThunk(offset), strDllName(dll)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Metadata for ImportAddressTable data objects
	/// - Stores function offset (both virtual and file pointer)
	/// - Stores dll name as string (quick lookup rather than transversing Import Table)
	/// </summary>
	//////////////////////////////////////////////
	struct ImportAddressTableEntryMetadata
	{
		uint32_t u32FunctionRva; //Function Address offset in memory (base of executable + u32FunctionRva = absolute function address)
		uint32_t u32FunctionRawDataOffset;
		std::string strDll;

		ImportAddressTableEntryMetadata() = default;
		ImportAddressTableEntryMetadata(uint32_t rva, uint32_t offset, std::string dll)
			:u32FunctionRva(rva), u32FunctionRawDataOffset(offset), strDll(dll)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Metadata for ExportTable data objects
	/// </summary>
	//////////////////////////////////////////////
	struct ExportTableMetadata
	{
		std::string strDllName;

		uint32_t u32ExportAddressRawDataOffset = 0;
		uint32_t u32NamePointerRawDataOffset = 0;
		uint32_t u32OrdinalTableRawDataOffset = 0;
		std::vector<uint32_t> vecFunctionRvas;
		std::vector<uint32_t> vecFunctionRawDataOffsets;
		std::vector<uint32_t> vecFunctionNamesRvas;
		std::vector<uint32_t> vecFunctionNamesRawDataOffsets;
		std::vector<uint16_t> vecFunctionNamesOrdinals;
		std::vector<std::string> vecFunctionNamesResolved;
		std::vector<uint32_t> vecFunctionOrdinalsResolved;

		ExportTableMetadata() = default;
		ExportTableMetadata(std::vector<uint32_t>& fxnRvas,
			std::vector<uint32_t>& fxnNameRvas, std::vector<uint16_t>& fxnOrdinals,
			std::vector<std::string>& fxnNamesResolved, std::vector<uint32_t>& fxnOrdinalsResolved,
			std::vector<std::uint32_t>& fxnOffsets, std::vector<uint32_t>& fxnNameOffsets,
			uint32_t addrOffset, uint32_t nameOffset, uint32_t ordinalOffset, std::string dllName)
			:vecFunctionRvas(fxnRvas), vecFunctionNamesRvas(fxnNameRvas), vecFunctionNamesOrdinals(fxnOrdinals),
			vecFunctionNamesResolved(fxnNamesResolved), vecFunctionOrdinalsResolved(fxnOrdinalsResolved),
			vecFunctionRawDataOffsets(fxnOffsets), vecFunctionNamesRawDataOffsets(fxnNameOffsets),
			u32ExportAddressRawDataOffset(addrOffset), u32NamePointerRawDataOffset(nameOffset), u32OrdinalTableRawDataOffset(ordinalOffset),
			strDllName(dllName)
		{

		}
	};

	//////////////////////////////////////////////
	/// <summary>
	///  Metadata for ExceptionTable data objects
	/// </summary>
	//////////////////////////////////////////////
	struct ExceptionTableEntryMetadata
	{
		uint32_t u32BeginAddrOffset = 0;
		uint32_t u32EndAddrOffset = 0;
		uint32_t u32UnwindInfoOffset = 0;

		ExceptionTableEntryMetadata() = default;
		ExceptionTableEntryMetadata(uint32_t begin, uint32_t end, uint32_t unwind)
			:u32BeginAddrOffset(begin), u32EndAddrOffset(end), u32UnwindInfoOffset(unwind)
		{

		}
	};

	//////////////////////////////////////////////
	/// <summary>
	///  Metadata for UnwindInfo data objects
	/// </summary>
	//////////////////////////////////////////////
	struct UnwindInfoMetadata
	{
		PortableExecutableData::ImageRuntimeFunction dataRuntime;
		uint32_t u32Handler = 0;
		uint32_t u32HandlerData = 0;
		uint32_t u32HandlerOffset = 0;
		uint32_t u32HandlerDataOffset = 0;
		FrameRegisters dataFrameRegister = FrameRegisters::NONE;
		uint16_t u16FrameOffsetScaled = 0;

		UnwindInfoMetadata() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	///  Metadata for BaseRelocation data objects
	/// </summary>
	//////////////////////////////////////////////
	struct BaseRelocationTableMetadata
	{
		uint16_t m_u16Type = 0;
		uint16_t m_u16Offset = 0;
		BaseRelocationTableMetadata() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	///  Metadata for DelayLoad data objects
	/// </summary>
	//////////////////////////////////////////////
	struct DelayLoadMetadata
	{
		std::string strFunctionName;
		uint64_t u64FunctionOrdinal = 0;

		DelayLoadMetadata(const std::string fxn, const uint64_t ordinal)
			:strFunctionName(fxn), u64FunctionOrdinal(ordinal)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImageSectionHeader
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct SectionHeaderFull
	{
		ImageSectionHeader dataSctionHeader;  //Section Header (From File)
		SectionHeaderMetadata dataMetadata; //Additional Metadata
		
		SectionHeaderFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImageDirectory
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct DirectoryFull
	{
		ImageDirectory dataDir; //Directory Info (From File)
		DirectoryMetadata dataMetadata; //Additional Metadata
		
		DirectoryFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImageImportTableThunkData64
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct ImportTableThunkData64Full
	{
		ImageImportTableThunkData64 dataThunkRva;
		ImportTableThunkData64Metadata dataMetadata;

		ImportTableThunkData64Full() = default;
		ImportTableThunkData64Full(const std::string fxn,
			uint64_t fxnOrdinal, ImageImportTableThunkData64 thunkRva, uint64_t thunkOffset)
			:dataMetadata(fxn, fxnOrdinal, thunkOffset), dataThunkRva(thunkRva)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImageImportTableEntry
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct ImportTableEntryFull
	{
		ImageImportTableEntry dataImportDesc;
		ImportTableEntryMetadata dataMetadata;
		std::vector<ImportTableThunkData64Full> dataThunks;

		ImportTableEntryFull() = default;
		ImportTableEntryFull(const std::string& dll, const ImageImportTableEntry& importDesc, uint32_t offset)
			:dataImportDesc(importDesc),
			dataMetadata(offset, dll)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImportTable
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct ImportTableFull
	{
		std::vector<ImportTableEntryFull> m_vecEntries;
		ImportTableFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImportAddressTableEntry
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct ImportAddressTableEntryFull
	{
		ImportTableThunkData64Full dataImportTable;
		ImportAddressTableEntryMetadata dataMetadata;

		ImportAddressTableEntryFull() = default;
		ImportAddressTableEntryFull(uint32_t rva, uint32_t offset,std::string dll, const ImportTableThunkData64Full& importData)
			:dataMetadata(rva, offset, dll), dataImportTable(importData)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImportAddressTable
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct ImportAddressTableFull
	{
		std::vector< ImportAddressTableEntryFull> m_vecEntries;
		ImportAddressTableFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ImageDirectory
	/// - Stores data from file format
	/// - Store additional metadata
	/// </summary>
	//////////////////////////////////////////////
	struct ExportTableFull
	{
		ImageExportTable dataExportDesc;
		ExportTableMetadata dataMetadata;

		ExportTableFull() = default;
		ExportTableFull(const std::string& dll, const ImageExportTable& exportDesc, std::vector<uint32_t>& fxnRvas,
			std::vector<uint32_t>& fxnNameRvas, std::vector<uint16_t>& fxnOrdinals,
			std::vector<std::string>& fxnNamesResolved, std::vector<uint32_t>& fxnOrdinalsResolved,
			std::vector<std::uint32_t>& fxnOffsets, std::vector<uint32_t>& fxnNameOffsets,
			uint32_t addrOffset, uint32_t nameOffset, uint32_t ordinalOffset)
			:dataExportDesc(exportDesc), dataMetadata(fxnRvas, fxnNameRvas, fxnOrdinals, fxnNamesResolved, fxnOrdinalsResolved,
				fxnOffsets, fxnNameOffsets, addrOffset, nameOffset, ordinalOffset, dll)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for UnwindInfo
	/// </summary>
	//////////////////////////////////////////////
	struct UnwindInfoFull
	{
		ImageUnwindInfo dataUnwindInfo;
		UnwindInfoMetadata dataMetadata;
		std::vector<ImageUnwindCode> vecUnwindCode;
		UnwindInfoFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ExceptionTableEntry
	/// </summary>
	//////////////////////////////////////////////
	struct ExceptionTableEntryFull
	{
		ImageExceptionTable dataExceptionDesc;
		ExceptionTableEntryMetadata dataMetadata;
		UnwindInfoFull dataUnwindInfoFull;

		ExceptionTableEntryFull() = default;
		ExceptionTableEntryFull(const ImageExceptionTable& exceptionDesc, uint32_t begin, uint32_t end, uint32_t unwind)
			:dataExceptionDesc(exceptionDesc),
			dataMetadata(begin, end, unwind)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ChainedExceptionTableEntry
	/// </summary>
	//////////////////////////////////////////////
	struct ChainedExceptionTableEntryFull
	{
		ImageRuntimeFunction dataExceptionDesc;
		ExceptionTableEntryMetadata dataMetadata;
		UnwindInfoFull dataUnwindInfoFull;
		uint32_t u32NestedCallLevel;

		ChainedExceptionTableEntryFull() = default;
		ChainedExceptionTableEntryFull(const ImageRuntimeFunction& exceptionDesc, uint32_t begin, uint32_t end, uint32_t unwind, uint32_t nestedLevel)
			:dataExceptionDesc(exceptionDesc),
			u32NestedCallLevel(nestedLevel),
			dataMetadata(begin, end, unwind)
		{
		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for  ExceptionTable
	/// </summary>
	//////////////////////////////////////////////
	struct ExceptionTableFull
	{
		std::vector<PortableExecutableData::ExceptionTableEntryFull> m_vecExceptionTableEntryFull;
		std::vector<PortableExecutableData::ChainedExceptionTableEntryFull> m_vecChainedExceptionTableEntryFull;
		std::vector<PortableExecutableData::ImageRuntimeFunction> m_vecChainedExceptions;
		ExceptionTableFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ResourceTableEntry
	/// </summary>
	//////////////////////////////////////////////
	struct ResourceTableEntryFull
	{
		PortableExecutableData::ImageResourceTable m_dataResource;
		std::vector<PortableExecutableData::ImageResourceEntry> m_vecResourceEntries;
		std::vector<PortableExecutableData::ImageResourceDataEntry> m_vecResourceData;
		uint32_t u32Depth = 0;
		ResourceTableEntryFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ResourceTable
	/// </summary>
	//////////////////////////////////////////////
	struct ResourceTableFull
	{
		std::vector<ResourceTableEntryFull> m_dataResources;
		ResourceTableFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for LoadConfigTable
	/// </summary>
	//////////////////////////////////////////////
	struct LoadConfigTableFull
	{
		ImageLoadConfigTable64 m_dataLoadConfig64;
		std::vector<uint32_t> m_vecSehHandlers;
		std::vector<uint32_t> m_vecGuardFunctions;
		LoadConfigTableFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for BaseRelocationEntry
	/// </summary>
	//////////////////////////////////////////////
	struct BaseRelocationTableEntryFull
	{
		ImageBaseRelocationTable m_dataBaseRelocation;
		std::vector<uint16_t> m_vecRelocationEntries;
		std::vector<BaseRelocationTableMetadata> m_vecMetaData;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for BaseRelocationTable
	/// </summary>
	//////////////////////////////////////////////
	struct BaseRelocationTableFull
	{
		std::vector<BaseRelocationTableEntryFull> m_vecEntries;
		BaseRelocationTableFull() = default;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for ComTable
	/// </summary>
	//////////////////////////////////////////////
	struct ComTableFull
	{
		ImageCor20Header m_dataComHeader;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for TlsTable
	/// </summary>
	//////////////////////////////////////////////
	struct TlsTableFull
	{
		ImageTlsDirectory32 m_dataTls32;
		ImageTlsDirectory64 m_dataTls64;
		std::vector<uint64_t> m_vecTlsCallbacks;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for DebugTableEntry
	/// </summary>
	//////////////////////////////////////////////
	struct DebugTableEntryFull
	{
		ImageDebugDirectory dataDebug;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for DebugTable
	/// </summary>
	//////////////////////////////////////////////
	struct DebugTableFull
	{
		std::vector<DebugTableEntryFull> m_vecEntries;
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for DelayLoadEntry
	/// </summary>
	//////////////////////////////////////////////
	struct DelayLoadEntryFull
	{
		std::string strDllName;
		ImageDelayLoadDescriptor dataDelayLoad;
		std::vector<DelayLoadMetadata> dataMetadata;

		DelayLoadEntryFull(const std::string& dll, const ImageDelayLoadDescriptor dataDesc)
			:dataDelayLoad(dataDesc), strDllName(dll)
		{

		}
	};

	//////////////////////////////////////////////
	/// <summary>
	/// Full object for DelayLoadTable
	/// </summary>
	//////////////////////////////////////////////
	struct DelayLoadTableFull
	{
		std::vector < DelayLoadEntryFull> m_vecEntries;
	};

protected:

private:

};

#endif