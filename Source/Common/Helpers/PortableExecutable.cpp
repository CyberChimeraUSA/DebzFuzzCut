#include "../../../Headers/Common/Helpers/PortableExecutable.h"
#include "../../../Headers/Common/Helpers/BytesHelper.h"

#include <algorithm>
#include <stdexcept>
#include <iostream>

//-------------------------------------------
/// <summary>
/// Constructor
/// - Opens Stream
/// </summary>
/// <param name="path"></param>
//-------------------------------------------
PortableExecutable::PortableExecutable(std::string path)
{
#if 1
	this->m_streamInput = this->m_helperInputFile.OpenStreamAsBinary(path);

	if (!this->m_streamInput.is_open())
	{
		throw std::runtime_error("PortableExecutable: Failed to open file");
	}

	uint32_t rollingIterator = 0;
	this->CheckPeValid();
	this->ReadPeHeaders(rollingIterator);
	this->ReadPeDirectories();

	//TODO: Close Stream?
	bool isClosed = this->m_helperInputFile.CloseStream(this->m_streamInput);
	if (!isClosed)
	{
		throw std::runtime_error("PortableExecutable: Failed to close file");
	}
#endif
}

//-------------------------------------------
/// <summary>
/// Destructor
/// </summary>
//-------------------------------------------
PortableExecutable::~PortableExecutable()
{
#if 0
	bool isClosed = this->m_helperInputFile.CloseStream(this->m_streamInput);

	if (!isClosed)
	{
		std::cerr << "PortableExecutable: Failed to close file" << std::endl;
	}
#endif
}

#if 1

//-------------------------------------------
/// <summary>
/// Checks PE validity
/// - Checks MZ magic string
/// - Checks PE magic string
/// </summary>
//-------------------------------------------
void PortableExecutable::CheckPeValid()
{
	//Read in 'MZ'
	{
		auto mzBytes = this->m_helperInputFile.ReadBytes<std::uint8_t>(
			this->m_streamInput,					   //Stream
			this->m_dataPortableExecutable.u8MzOffset, //Offset
			this->m_dataPortableExecutable.u8MzSize    //Number of Bytes
		);

		for (int i = 0; i < mzBytes.size(); i++)
		{
			if (this->m_dataPortableExecutable.u8MagicM != mzBytes[0])
				throw std::runtime_error("CheckPeValid: Magic 'M' not found");

			if (this->m_dataPortableExecutable.u8MagicZ != mzBytes[1])
				throw std::runtime_error("CheckPeValid: Magic 'Z' not found");
		}
	}

	//Read in 'PE'
	{
		//Get offset of PE magic values offset
		auto peSigAddOffsetBE = this->m_helperInputFile.ReadBytes<std::uint8_t>(
			this->m_streamInput,							//Stream
			this->m_dataPortableExecutable.u8CoffSigOffset, //Offset
			this->m_dataPortableExecutable.u8CoffSigSize    //Bytes
		);

		//Swap bytes order (0xe0 0x0 0x0 0x0) -> (0x0 0x0 0x0 0xe0)
		auto peSigAddOffsetLE = BytesHelper::BytesToUInt32LE(peSigAddOffsetBE);
		if (!std::get<1>(peSigAddOffsetLE))
			throw std::runtime_error("CheckPeValid: Failed to convert PE sig offset");

		//Read the values at the offset
		auto peSigBytes = this->m_helperInputFile.ReadBytes<std::uint8_t>(
			this->m_streamInput,						  //Stream
			std::get<0>(peSigAddOffsetLE),                //Offset
			this->m_dataPortableExecutable.u8CoffSigSize  //Bytes
		);

		for (int i = 0; i < peSigBytes.size(); i++)
		{
			if (m_dataPortableExecutable.u8MagicP != peSigBytes[0])
				throw std::runtime_error("CheckPeValid: Magic 'P' not found");

			if (m_dataPortableExecutable.u8MagicE != peSigBytes[1])
				throw std::runtime_error("CheckPeValid: Magic 'E' not found");

			if (0 != peSigBytes[2])
				throw std::runtime_error("CheckPeValid: Expected '0' not found");

			if (0 != peSigBytes[3])
				throw std::runtime_error("CheckPeValid: Expected '0' not found");
		}
	}
}

//-------------------------------------------
/// <summary>
/// Find file offset given an RVA
/// </summary>
/// <param name="rva"></param>
/// <returns></returns>
//-------------------------------------------
uint32_t PortableExecutable::FindFileOffsetViaRVA(uint32_t rva)
{
	auto sec = this->FindSectionViaRVA(rva);

	return (rva - sec.dataSctionHeader.u32VirtualAddress) + sec.dataSctionHeader.u32PointerToRawData;
}

//-------------------------------------------
/// <summary>
/// Find section given an RVA
/// </summary>
/// <param name="rva"></param>
/// <returns></returns>
//-------------------------------------------
PortableExecutableData::SectionHeaderFull PortableExecutable::FindSectionViaRVA(uint32_t rva)
{
	auto it = this->m_mapSectionHeaders.upper_bound(rva);
	if (it == this->m_mapSectionHeaders.begin())
	{
		PortableExecutableData::SectionHeaderFull empty;
		return empty;
	}
	--it;

	return it->second;
}

//-------------------------------------------
/// <summary>
/// Get base relocation table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::BaseRelocationTableFull PortableExecutable::GetBaseRelocationTable()
{
	return this->m_dataBaseRelocationTableFull;
}

//-------------------------------------------
/// <summary>
/// Get COM table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::ComTableFull PortableExecutable::GetComTable()
{
	return this->m_dataComTableFull;
}

//-------------------------------------------
/// <summary>
/// Get Debug table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::DebugTableFull PortableExecutable::GetDebugTable()
{
	return this->m_dataDebugTableFull;
}

//-------------------------------------------
/// <summary>
/// Gets delayed import table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::DelayLoadTableFull PortableExecutable::GetDelayedImportTable()
{
	return this->m_dataDelayLoadTableFull;
}

//-------------------------------------------
/// <summary>
/// Gets delayed exception table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::ExceptionTableFull PortableExecutable::GetExceptionTable()
{
	return this->m_dataExceptionTableFull;
}

//-------------------------------------------
/// <summary>
/// Gets export table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::ExportTableFull PortableExecutable::GetExportTable()
{
	return this->m_dataExportTableFull;
}

const PortableExecutableData::ImageOptionalHeader64 PortableExecutable::GetImageOptionalHeader64()
{
	return this->m_dataOptionalHeader64;
}

const uint32_t PortableExecutable::GetImageOptionalHeader64StartAddress()
{
	return this->m_dataOptionalHeader64.u32AddressOfEntryPoint;
}


//-------------------------------------------
/// <summary>
/// Gets import address table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::ImportAddressTableFull PortableExecutable::GetImportAddressTable()
{
	return this->m_dataImportAddressTableFull;
}

//-------------------------------------------
/// <summary>
/// Gets import table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::ImportTableFull PortableExecutable::GetImportTable()
{
	return this->m_dataImportTableFull;
}

//-------------------------------------------
/// <summary>
/// Gets load config table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::LoadConfigTableFull PortableExecutable::GetLoadConfigTable()
{
	return this->m_dataLoadConfigTableFull;
}

//-------------------------------------------
/// <summary>
/// Get resource table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::ResourceTableFull PortableExecutable::GetResourceTable()
{
	return this->m_dataResourceTableFull;
}

//-------------------------------------------
/// <summary>
/// Get TLS table
/// </summary>
/// <returns></returns>
//-------------------------------------------
const PortableExecutableData::TlsTableFull PortableExecutable::GetTlsTable()
{
	return this->m_dataTlsTableFull;
}

//-------------------------------------------
/// <summary>
/// Parse import address table 64-bit
/// </summary>
/// <param name="rvaFirstEntity"></param>
/// <param name="offsetFirstEntity"></param>
/// <param name="tableSize"></param>
//-------------------------------------------
void PortableExecutable::IterateImportAddressTable64()
{
	//Get Import Address Table's RVA
	auto importAddressTableRva = this->m_dataDirectories.dataImportAddress;
	if (importAddressTableRva.u32VirtualAddress == 0 && importAddressTableRva.u32Size == 0)
		return;

	//Get file offset
	auto importAddressTableOffset = this->FindFileOffsetViaRVA(importAddressTableRva.u32VirtualAddress);

	//Get total entities in table
	uint32_t totalEntities = importAddressTableRva.u32Size / sizeof(uint64_t);
	
	//Get starting point in file
	uint32_t rollingFilePointerIterator = importAddressTableOffset;
	
	//Get relative starting point
	uint32_t rollingRvaIterator = importAddressTableRva.u32VirtualAddress;

	//Read entities from file
	for (uint32_t i = 0; i < totalEntities; i++)
	{
		auto importAddressOffsetFromIAT = this->m_helperInputFile.ReadArray<uint64_t>(
			this->m_streamInput,		//Stream
			rollingFilePointerIterator, //Offset
			1);							//Single Entry

		//If we have at least (and only) 1 entity and that entity is not 0
		if (!importAddressOffsetFromIAT.empty() && importAddressOffsetFromIAT[0] != 0)
		{
			//Allocate out iterator
			std::vector <PortableExecutableData::ImportTableThunkData64Full>::const_iterator it;

			//Import directories are organized by DLL, so we loop through each
			for (const auto entry : this->m_vecImportTableEntryFull)
			{
				//Looking for our thunk
				it = std::find_if(
					entry.dataThunks.begin(),
					entry.dataThunks.end(),
					[&](const PortableExecutableData::ImportTableThunkData64Full& item)
					{
						//Looking for function offset
						return item.dataThunkRva.union64.u64Function == importAddressOffsetFromIAT[0];
					});

				//If we found something, add to our table
				if (it != entry.dataThunks.end())
				{
					PortableExecutableData::ImportAddressTableEntryFull data(rollingRvaIterator, rollingFilePointerIterator, entry.dataMetadata.strDllName, *it);
					this->m_vecImportAddressTableEntryFull.push_back(data);
					break;
				}
				else
				{
					//Check if we have an ordinal flag
					if (importAddressOffsetFromIAT[0] & PortableExecutableData::u64OrdinalFlag)
					{
						//Looking for our thunk
						auto it = std::find_if(
							entry.dataThunks.begin(),
							entry.dataThunks.end(),
							[&](const PortableExecutableData::ImportTableThunkData64Full& item)
							{
								if (item.dataMetadata.strFunctionName == "")
									return item.dataMetadata.u64FunctionOrdinal == importAddressOffsetFromIAT[0];
								else
									return false;
							});

						//If not at end, we have an Ordinal
						if (it != entry.dataThunks.end())
						{
							PortableExecutableData::ImportAddressTableEntryFull data(rollingRvaIterator, rollingFilePointerIterator, entry.dataMetadata.strDllName, *it);
							m_vecImportAddressTableEntryFull.push_back(data);
							break;
						}
					}
				}
			}
		}
		rollingRvaIterator += sizeof(uint64_t);
		rollingFilePointerIterator += sizeof(uint64_t);
	}

	this->m_dataImportAddressTableFull.m_vecEntries = m_vecImportAddressTableEntryFull;
}

//-------------------------------------------
/// <summary>
/// Parse import table 64-bit
/// </summary>
/// <param name="offsetFirstThunk"></param>
/// <param name="dllName"></param>
//-------------------------------------------
std::vector<PortableExecutableData::ImportTableThunkData64Full> PortableExecutable::IterateThunksImportTable64(uint32_t offsetFirstThunk)
{
	std::vector<PortableExecutableData::ImportTableThunkData64Full> thunks;
	bool iterate = true;

	uint32_t firstThunk = offsetFirstThunk;
	uint32_t rollingIterator = offsetFirstThunk;

	while (iterate)
	{
		PortableExecutableData::ImageImportTableThunkData64 thunkData;

		thunkData = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageImportTableThunkData64>(
			this->m_streamInput,//Stream 
			rollingIterator);   //Offset

		//Check if 'only' an ordinal
		if (thunkData.union64.u64Ordinal & PortableExecutableData::u64OrdinalFlag)
		{
			PortableExecutableData::ImportTableThunkData64Full importTableMetadata("", thunkData.union64.u64Ordinal, thunkData, rollingIterator);
			rollingIterator += sizeof(PortableExecutableData::ImageImportTableThunkData64);
			thunks.push_back(importTableMetadata);
			continue;
		}

		//Check forwarder offset
		auto forwarderOffset = this->FindFileOffsetViaRVA(thunkData.union64.u64ForwarderString & 0xFFFFFFFF);
		if (!forwarderOffset)
			break;

		//Get ordinal
		auto ordinalArr = this->m_helperInputFile.ReadArray<uint16_t>(this->m_streamInput, forwarderOffset, 1);
		uint64_t ordinal64 = ordinalArr[0];

		//Get function name
		auto function = this->ParseStringViaOffset(forwarderOffset + 2);
		PortableExecutableData::ImportTableThunkData64Full importTableFull(function, ordinal64, thunkData, rollingIterator);
		rollingIterator += sizeof(PortableExecutableData::ImageImportTableThunkData64);
		thunks.push_back(importTableFull);
	}

	return thunks;
}

//-------------------------------------------
/// <summary>
/// Resovles chained exceptions
/// </summary>
//-------------------------------------------
void PortableExecutable::ParseChainedExceptions()
{
	for (auto& chainedEx : m_vecChainedExceptions)
	{
		uint32_t beginOffset = this->FindFileOffsetViaRVA(chainedEx.u32BeginAddr);
		uint32_t endOffset = this->FindFileOffsetViaRVA(chainedEx.u32EndAddr);
		uint32_t unwindOffset = this->FindFileOffsetViaRVA(chainedEx.u32UnwindInfo);

		// start recursion with nestedLevel = 0
		this->ParseChainedExceptions(chainedEx, beginOffset, endOffset, unwindOffset, 0);
	}
}

//-------------------------------------------
/// <summary>
/// Parse chained exceptions
/// Partial AI Slop - Needs reviewed
/// </summary>
/// <param name="runtime"></param>
/// <param name="beginOffset"></param>
/// <param name="endOffset"></param>
/// <param name="unwindOffset"></param>
/// <param name="nestedLevel"></param>
//-------------------------------------------
void PortableExecutable::ParseChainedExceptions(
	PortableExecutableData::ImageRuntimeFunction runtime, 
	uint32_t beginOffset, 
	uint32_t endOffset, 
	uint32_t unwindOffset, 
	uint32_t nestedLevel
)
{
	++nestedLevel;
	PortableExecutableData::ChainedExceptionTableEntryFull desc(runtime, beginOffset, endOffset, unwindOffset, nestedLevel);

	// If any offset is zero, nothing to parse for this entry
	if (beginOffset == 0 || endOffset == 0 || unwindOffset == 0)
	{
		m_vecChainedExceptionTableEntryFull.push_back(desc);
		return;
	}

	// Read UNWIND_INFO header
	auto unwindInfo = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageUnwindInfo>(
		this->m_streamInput, unwindOffset);

	PortableExecutableData::UnwindInfoFull unwindInfoFull;
	unwindInfoFull.dataUnwindInfo = unwindInfo;

	unwindInfoFull.dataMetadata.dataFrameRegister =
		static_cast<PortableExecutableData::FrameRegisters>(unwindInfo.u8FrameRegister);
	
	unwindInfoFull.dataMetadata.u16FrameOffsetScaled =
		static_cast<uint16_t>(unwindInfo.u8FrameOffset * 16);

	// Advance past the fixed UNWIND_INFO header
	unwindOffset += sizeof(PortableExecutableData::ImageUnwindInfo);

	// Parse UNWIND_CODE slots. CountOfCodes is the number of 2-byte slots.
	uint8_t slotIndex = 0;
	while (slotIndex < unwindInfo.u8CountOfCodes)
	{
		// Read the current slot
		auto slot = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageUnwindCode>(
			this->m_streamInput, unwindOffset);

		// push the primary slot
		unwindInfoFull.vecUnwindCode.push_back(slot);

		// Determine how many slots this opcode consumes
		uint8_t slotsUsed = 1;
		if (m_dataPortableExecutable.u8UnwindCodeAllocLarge == slot.u8UnwindOp)
		{
			// ALLOC_LARGE: OpInfo==0 -> 2 slots, OpInfo==1 -> 3 slots
			slotsUsed = (slot.u8OpInfo == 0) ? 2 : 3;
		}
		else if (m_dataPortableExecutable.u8UnwindCodeSaveNonVol == slot.u8UnwindOp)
		{
			slotsUsed = 2;
		}
		else if (m_dataPortableExecutable.u8UnwindCodeSaveNonVolFar == slot.u8UnwindOp)
		{
			slotsUsed = 3;
		}
		else if (m_dataPortableExecutable.u8UnwindCodeSaveXmm128 == slot.u8UnwindOp)
		{
			slotsUsed = 2;
		}
		else if (m_dataPortableExecutable.u8UnwindCodeSaveXmm128Far == slot.u8UnwindOp)
		{
			slotsUsed = 3;
		}
		else
		{
			slotsUsed = 1;
		}

		// If this op uses extra slots, read & store those extra slots as well
		for (uint8_t s = 1; s < slotsUsed; ++s)
		{
			uint32_t extraSlotOffset = unwindOffset + static_cast<uint32_t>(s) * sizeof(PortableExecutableData::ImageUnwindCode);
			auto extraSlot = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageUnwindCode>(
				this->m_streamInput, extraSlotOffset);
			unwindInfoFull.vecUnwindCode.push_back(extraSlot);
		}

		// Advance slot index and file offset by total slots consumed (each slot is sizeof(ImageUnwindCode))
		slotIndex += slotsUsed;
		unwindOffset += static_cast<uint32_t>(slotsUsed) * sizeof(PortableExecutableData::ImageUnwindCode);
	}

	// If any of the handler/chain flags are set, we must handle padding and the extra fields
	if (unwindInfo.u8Flags & (
		m_dataPortableExecutable.u8UnwindFlagEHandler |
		m_dataPortableExecutable.u8UnwindFlagUHandler |
		m_dataPortableExecutable.u8UnwindFlagChainInfo))
	{
		// Align to dword: if CountOfCodes is odd, there is 2 bytes padding before the next dword
		if (unwindInfo.u8CountOfCodes & 1)
		{
			unwindOffset += sizeof(uint16_t); // skip padding
		}

		// CHAININFO -> next data is a RuntimeFunction struct (chained)
		if (unwindInfo.u8Flags & m_dataPortableExecutable.u8UnwindFlagChainInfo)
		{
			PortableExecutableData::ImageRuntimeFunction chainedFunction =
				this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageRuntimeFunction>(
					this->m_streamInput, unwindOffset);

			// Advance past the chained RuntimeFunction we just read
			unwindOffset += sizeof(PortableExecutableData::ImageRuntimeFunction);

			// compute file offsets for chained function's fields
			uint32_t chainedBeginOffset = this->FindFileOffsetViaRVA(chainedFunction.u32BeginAddr);
			uint32_t chainedEndOffset = this->FindFileOffsetViaRVA(chainedFunction.u32EndAddr);
			uint32_t chainedUnwindOffset = this->FindFileOffsetViaRVA(chainedFunction.u32UnwindInfo);

			// store the runtime info in the unwind metadata
			unwindInfoFull.dataMetadata.dataRuntime = chainedFunction;

			// Recurse into the chained runtime function
			this->ParseChainedExceptions(chainedFunction, chainedBeginOffset, chainedEndOffset, chainedUnwindOffset, nestedLevel);
		}
		else
		{
			// EHANDLER / UHANDLER: read handler RVA and handler-data RVA (each a DWORD)
			uint32_t handlerRva = this->m_helperInputFile.ReadStruct<uint32_t>(this->m_streamInput, unwindOffset);
			unwindInfoFull.dataMetadata.u32Handler = handlerRva;
			unwindInfoFull.dataMetadata.u32HandlerOffset = this->FindFileOffsetViaRVA(handlerRva);
			unwindOffset += sizeof(uint32_t);

			uint32_t handlerDataRva = this->m_helperInputFile.ReadStruct<uint32_t>(this->m_streamInput, unwindOffset);
			unwindInfoFull.dataMetadata.u32HandlerData = handlerDataRva;
			unwindInfoFull.dataMetadata.u32HandlerDataOffset = this->FindFileOffsetViaRVA(handlerDataRva);
			unwindOffset += sizeof(uint32_t);

			// (Optional) parse the handler data block using handlerDataRva if you want FuncInfo/TryMap/etc.
		}
	}

	// finalize and store the parsed unwind info
	desc.dataUnwindInfoFull = unwindInfoFull;
	m_vecChainedExceptionTableEntryFull.push_back(desc);
}

//-------------------------------------------
/// <summary>
/// Parse a string given an rva
/// </summary>
/// <param name="offset"></param>
/// <returns></returns>
//-------------------------------------------
std::string PortableExecutable::ParseStringViaOffset(uint32_t offset)
{
	std::string name;

	auto val = this->m_helperInputFile.ReadBytes<std::uint8_t>(this->m_streamInput, offset, 1);
	if (val.at(0) != '\0')
	{
		name += val.at(0);
		offset++;
	}
	else
	{
		return name;
	}

	while (val.at(0) != '\0')
	{
		val = this->m_helperInputFile.ReadBytes<std::uint8_t>(this->m_streamInput, offset, 1);
		name += val.at(0);
		offset++;
	}

	return name;
}

//-------------------------------------------
/// <summary>
/// Recursively parse resource table
/// Partial AI Slop - Needs reviewed
/// </summary>
/// <param name="baseOfResourceRva"></param>
/// <param name="baseOfResourceOffset"></param>
/// <param name="dirOffset"></param>
/// <param name="depth"></param>
//-------------------------------------------
void PortableExecutable::ParseResourceDirectory(
	uint32_t baseOfResourceRva, 
	uint32_t baseOfResourceOffset, 
	uint32_t dirOffset, 
	uint32_t depth)
{

	PortableExecutableData::ResourceTableEntryFull data;
	data.u32Depth = depth;

	auto resourceDir = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageResourceTable>(
		this->m_streamInput,
		baseOfResourceOffset + dirOffset);

	data.m_dataResource = resourceDir;

	uint16_t totalEntries = resourceDir.u16NumberOfNamedEntries + resourceDir.u16NumberOfIdEntries;

	uint32_t entryOffset = dirOffset + sizeof(PortableExecutableData::ImageResourceTable);

	for (uint16_t i = 0; i < totalEntries; i++)
	{
		auto entry = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageResourceEntry>(
			this->m_streamInput,
			baseOfResourceOffset + entryOffset);

		data.m_vecResourceEntries.push_back(entry);

		entryOffset += sizeof(PortableExecutableData::ImageResourceEntry);

		bool isDirectory = (entry.u32OffsetToData & 0x80000000) != 0;
		uint32_t offset = entry.u32OffsetToData & 0x7FFFFFFF;

		if (isDirectory)
		{
			// Recurse into subdirectory
			ParseResourceDirectory(baseOfResourceRva, baseOfResourceOffset, offset, depth + 1);
		}
		else
		{
			// Read leaf data entry
			auto dataEntry = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageResourceDataEntry>(
				this->m_streamInput,
				baseOfResourceOffset + offset);

			data.m_vecResourceData.push_back(dataEntry);


			// Convert RVA  file offset
			uint32_t dataFileOffset = this->FindFileOffsetViaRVA(dataEntry.u32OffsetToData);
		}
	}

	this->m_vecResourceEntryFull.push_back(data);
}

//-------------------------------------------
/// <summary>
/// Parse through list
/// </summary>
/// <param name="callbacksRva"></param>
//-------------------------------------------
void PortableExecutable::ParseTLSCallbacks(uint64_t callbacksRva)
{
	if (callbacksRva == 0)
		return;

	uint32_t offset = this->FindFileOffsetViaRVA(static_cast<uint32_t>(callbacksRva));
	while (true)
	{
		uint64_t callback = 0;
		if (this->m_bIsPePlus)
			callback = this->m_helperInputFile.ReadStruct<uint64_t>(this->m_streamInput, offset);
		else
			callback = this->m_helperInputFile.ReadStruct<uint32_t>(this->m_streamInput, offset);

		if (callback == 0)
			break; // End of list

		this->m_dataTlsTableFull.m_vecTlsCallbacks.push_back(callback);
		//m_vecTlsCallbacks.push_back(callback);
		offset += this->m_bIsPePlus ? sizeof(uint64_t) : sizeof(uint32_t);
	}
}

//-------------------------------------------
/// <summary>
/// Read COFF header
/// </summary>
/// <param name="offset"></param>
//-------------------------------------------
void PortableExecutable::ReadPeCoffHeader(uint32_t offset)
{
	this->m_dataCoffHeader = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageCoffHeader>(this->m_streamInput, offset);
}

//-------------------------------------------
/// <summary>
/// Read directories
/// </summary>
/// <param name="offset"></param>
//-------------------------------------------
void PortableExecutable::ReadDataDirectories(uint32_t offset)
{
	this->m_dataDirectories = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageDirectories>(this->m_streamInput, offset);
}

//-------------------------------------------
/// <summary>
/// Read delayed import table (.didat)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDelayImports()
{
	auto delayDir = this->m_dataDirectories.dataDelayImport;
	if (delayDir.u32VirtualAddress == 0 || delayDir.u32Size == 0)
		return;

	uint32_t delayOffset = this->FindFileOffsetViaRVA(delayDir.u32VirtualAddress);

	while (true)
	{
		auto desc = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageDelayLoadDescriptor>(
			this->m_streamInput, delayOffset);

		if (desc.u32Attributes == 0 && desc.u32NameRVA == 0)
			break;

		uint32_t nameOffset = this->FindFileOffsetViaRVA(desc.u32NameRVA);
		std::string dllName = ParseStringViaOffset(nameOffset);

		uint32_t intOffset = this->FindFileOffsetViaRVA(desc.u32ImportNameTableRVA);
		uint32_t iatOffset = this->FindFileOffsetViaRVA(desc.u32ImportAddressTableRVA);

		PortableExecutableData::DelayLoadEntryFull data(dllName, desc);

		std::vector<std::string> imports;
		while (true)
		{

			uint64_t thunk = this->m_helperInputFile.ReadStruct<uint64_t>(this->m_streamInput, intOffset);
			if (thunk == 0)
				break;

			bool isOrdinal = thunk & 0x8000000000000000ull;
			if (isOrdinal)
			{
				uint16_t ordinal = static_cast<uint16_t>(thunk & 0xFFFF);
				PortableExecutableData::DelayLoadMetadata metadata("", ordinal);
				data.dataMetadata.push_back(metadata);
			}
			else
			{
				uint32_t hintNameRva = static_cast<uint32_t>(thunk & 0x7FFFFFFF);
				auto hintNameOffset = this->FindFileOffsetViaRVA(hintNameRva);
				uint16_t hint = this->m_helperInputFile.ReadStruct<uint16_t>(this->m_streamInput, hintNameOffset);
				std::string funcName = ParseStringViaOffset(hintNameOffset + sizeof(uint16_t));

				PortableExecutableData::DelayLoadMetadata metadata(funcName, hint);
				data.dataMetadata.push_back(metadata);
			}

			intOffset += sizeof(uint64_t);
		}

		m_vecDelayedLoadFull.push_back(data);

		delayOffset += sizeof(PortableExecutableData::ImageDelayLoadDescriptor);
	}

	this->m_dataDelayLoadTableFull.m_vecEntries = m_vecDelayedLoadFull;
}

//-------------------------------------------
/// <summary>
/// Read exception table (.reloc)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryBaseRelocationTable()
{
	auto baseRelocDir = this->m_dataDirectories.dataBaseLocation;
	if (baseRelocDir.u32VirtualAddress == 0 || baseRelocDir.u32Size == 0)
		return;

	uint32_t baseRelocOffset = this->FindFileOffsetViaRVA(baseRelocDir.u32VirtualAddress);
	uint32_t endOffset = baseRelocOffset + baseRelocDir.u32Size;

	while (baseRelocOffset < endOffset)
	{
		// Read block header
		auto relocBlock = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageBaseRelocationTable>(
			this->m_streamInput, baseRelocOffset);

		uint32_t numEntries = (relocBlock.u32SizeOfBlock - sizeof(PortableExecutableData::ImageBaseRelocationTable)) / sizeof(uint16_t);
		baseRelocOffset += sizeof(PortableExecutableData::ImageBaseRelocationTable);

		// Read all relocation entries
		std::vector<uint16_t> relocEntries(numEntries);
		std::vector<PortableExecutableData::BaseRelocationTableMetadata> relocEntriesResolved;
		for (uint32_t i = 0; i < numEntries; i++)
		{
			relocEntries[i] = this->m_helperInputFile.ReadStruct<uint16_t>(this->m_streamInput, baseRelocOffset);

			PortableExecutableData::BaseRelocationTableMetadata metadata;
			//Calculated but not stored
			metadata.m_u16Type = relocEntries[i] >> 12;
			metadata.m_u16Offset = relocEntries[i] & 0x0FFF;
			relocEntriesResolved.push_back(metadata);

			baseRelocOffset += sizeof(uint16_t);
		}

		// Store block and entries
		m_vecBaseRelocationBlocksFull.push_back({ relocBlock, relocEntries,relocEntriesResolved });
	}

	this->m_dataBaseRelocationTableFull.m_vecEntries = m_vecBaseRelocationBlocksFull;
}

//-------------------------------------------
/// <summary>
/// Read COM table (.text)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryComTable()
{
	auto comDir = this->m_dataDirectories.dataComDescriptor;
	if (comDir.u32VirtualAddress == 0 || comDir.u32Size == 0)
		return; // Not a managed assembly

	uint32_t comOffset = this->FindFileOffsetViaRVA(comDir.u32VirtualAddress);

	auto comHeader = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageCor20Header>(this->m_streamInput, comOffset);

	this->m_dataComTableFull.m_dataComHeader = comHeader;
}

//-------------------------------------------
/// <summary>
/// Read exception table (.rdata)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryDebugTable()
{
	auto debugDir = this->m_dataDirectories.dataDebug;
	if (debugDir.u32VirtualAddress == 0 || debugDir.u32Size == 0)
		return;

	uint32_t debugOffset = this->FindFileOffsetViaRVA(debugDir.u32VirtualAddress);
	uint32_t numEntries = debugDir.u32Size / sizeof(PortableExecutableData::ImageDebugDirectory);

	auto entries = this->m_helperInputFile.ReadArray<PortableExecutableData::ImageDebugDirectory>(
		this->m_streamInput, debugOffset, numEntries);

	for (auto& dbg : entries)
	{
		PortableExecutableData::DebugTableEntryFull data;
		data.dataDebug = dbg;
		m_vecDebugFull.push_back(data);

		//// Example: Parse CodeView PDB info if type matches
		//if (dbg.u32Type == m_dataPortableExecutable.u32DebugTypeCodeView)
		//{
		//	uint32_t pdbOffset = dbg.PointerToRawData;
		//	auto signature = this->m_helperInputFile.ReadStruct<uint32_t>(this->m_streamInput, pdbOffset);

		//	// "RSDS" signature (0x53445352)
		//	if (signature == 0x53445352)
		//	{
		//		pdbOffset += sizeof(uint32_t);
		//		struct CvInfoPDB70
		//		{
		//			uint8_t Guid[16];
		//			uint32_t Age;
		//			char PdbPath[260]; // null-terminated
		//		};
		//		auto pdbInfo = this->m_helperInputFile.ReadStruct<CvInfoPDB70>(this->m_streamInput, pdbOffset);
		//		m_vecCodeViewInfo.push_back(pdbInfo);
		//	}
		//}
	}

	this->m_dataDebugTableFull.m_vecEntries = m_vecDebugFull;
}

//-------------------------------------------
/// <summary>
/// Read exception table (.pdata)
//	 Needs reviewed
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryExceptionTable()
{
	//Get RVA for exception directory
	auto exceptionTableRva = this->m_dataDirectories.dataException;
	if (exceptionTableRva.u32VirtualAddress == 0 && exceptionTableRva.u32Size == 0)
		return;

	auto exceptionTableOffset = this->FindFileOffsetViaRVA(exceptionTableRva.u32VirtualAddress);

	// Read entire exception table
	auto exceptionTables = this->m_helperInputFile.ReadArray<PortableExecutableData::ImageExceptionTable>(
		this->m_streamInput,
		exceptionTableOffset,
		exceptionTableRva.u32Size / sizeof(PortableExecutableData::ImageExceptionTable)
	);

	//Iterate over exception tables
	for (auto& exceptionTable : exceptionTables)
	{
		auto beginOffset = this->FindFileOffsetViaRVA(exceptionTable.u32BeginAddr);
		auto endOffset = this->FindFileOffsetViaRVA(exceptionTable.u32EndAddr);
		auto unwindOffset = this->FindFileOffsetViaRVA(exceptionTable.u32UnwindInfo);

		PortableExecutableData::ExceptionTableEntryFull desc(exceptionTable, beginOffset, endOffset, unwindOffset);

		if (beginOffset != 0 && endOffset != 0 && unwindOffset != 0)
		{
			PortableExecutableData::UnwindInfoFull unwindInfoFull;

			auto unwindInfo = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageUnwindInfo>(
				this->m_streamInput, unwindOffset);

			unwindInfoFull.dataUnwindInfo = unwindInfo;
			unwindInfoFull.dataMetadata.dataFrameRegister =
				static_cast<PortableExecutableData::FrameRegisters>(unwindInfo.u8FrameRegister);
			unwindInfoFull.dataMetadata.u16FrameOffsetScaled = unwindInfo.u8FrameOffset * 16;

			unwindOffset += sizeof(PortableExecutableData::ImageUnwindInfo);

			for (uint8_t i = 0; i < unwindInfo.u8CountOfCodes; )
			{
				auto code = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageUnwindCode>(
					this->m_streamInput, unwindOffset);

				unwindInfoFull.vecUnwindCode.push_back(code);

				uint8_t slotsUsed = 1;

				if (m_dataPortableExecutable.u8UnwindCodeAllocLarge == code.u8UnwindOp)
				{
					slotsUsed = (code.u8OpInfo == 0) ? 2 : 3;
				}
				else if (m_dataPortableExecutable.u8UnwindCodeSaveNonVol == code.u8UnwindOp)
				{
					slotsUsed = 2;
				}
				else if (m_dataPortableExecutable.u8UnwindCodeSaveNonVolFar == code.u8UnwindOp)
				{
					slotsUsed = 3;
				}
				else if (m_dataPortableExecutable.u8UnwindCodeSaveXmm128 == code.u8UnwindOp)
				{
					slotsUsed = 2;
				}
				else if (m_dataPortableExecutable.u8UnwindCodeSaveXmm128Far == code.u8UnwindOp)
				{
					slotsUsed = 3;
				}

				i += slotsUsed;
				unwindOffset += slotsUsed * sizeof(PortableExecutableData::ImageUnwindCode);
			}

			if (unwindInfo.u8Flags & (
				m_dataPortableExecutable.u8UnwindFlagEHandler |
				m_dataPortableExecutable.u8UnwindFlagUHandler |
				m_dataPortableExecutable.u8UnwindFlagChainInfo))
			{
				// Align to 4-byte boundary if count is odd (2-byte pad)
				if (unwindInfo.u8CountOfCodes & 1)
				{
					unwindOffset += sizeof(uint16_t);
				}

				if (unwindInfo.u8Flags & m_dataPortableExecutable.u8UnwindFlagChainInfo)
				{
					// Chained function
					PortableExecutableData::ImageRuntimeFunction chainedFunction =
						this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageRuntimeFunction>(
							this->m_streamInput, unwindOffset);

					unwindInfoFull.dataMetadata.dataRuntime = chainedFunction;

					// Record for follow-up resolution
					m_vecChainedExceptions.push_back(chainedFunction);

					unwindOffset += sizeof(PortableExecutableData::ImageRuntimeFunction);
				}
				else
				{
					// Exception handler RVA
					uint32_t handlerRva = this->m_helperInputFile.ReadStruct<uint32_t>(
						this->m_streamInput, unwindOffset);

					unwindInfoFull.dataMetadata.u32Handler = handlerRva;
					unwindInfoFull.dataMetadata.u32HandlerOffset = this->FindFileOffsetViaRVA(handlerRva);

					unwindOffset += sizeof(uint32_t);

					// Handler-specific data (e.g. scope table)
					uint32_t handlerDataRva = this->m_helperInputFile.ReadStruct<uint32_t>(
						this->m_streamInput, unwindOffset);

					unwindInfoFull.dataMetadata.u32HandlerData = handlerDataRva;
					unwindInfoFull.dataMetadata.u32HandlerDataOffset = this->FindFileOffsetViaRVA(handlerDataRva);

					unwindOffset += sizeof(uint32_t);
				}
			}

			desc.dataUnwindInfoFull = unwindInfoFull;
		}

		m_vecExceptionTableEntryFull.push_back(desc);
	}

	this->ParseChainedExceptions();
	m_dataExceptionTableFull.m_vecChainedExceptionTableEntryFull = m_vecChainedExceptionTableEntryFull;
	m_dataExceptionTableFull.m_vecExceptionTableEntryFull = m_vecExceptionTableEntryFull;
	m_dataExceptionTableFull.m_vecChainedExceptions = m_vecChainedExceptions;
}

//-------------------------------------------
/// <summary>
/// Read export table (.rdata/.edata)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryExportTable()
{
	auto exportTableRva = this->m_dataDirectories.dataExport;
	if (exportTableRva.u32VirtualAddress == 0 && exportTableRva.u32Size == 0)
		return;

	std::vector<std::string> names;
	std::vector<uint32_t> nameOffsets;

	//Get starting point in file
	auto exportTableFilePointerOffset = this->FindFileOffsetViaRVA(exportTableRva.u32VirtualAddress);
	auto exportTable = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageExportTable>(
		this->m_streamInput,
		exportTableFilePointerOffset);

	//Get dll offset in file
	auto dllNameOffset = this->FindFileOffsetViaRVA(exportTable.u32NameRva);
	auto dllName = ParseStringViaOffset(dllNameOffset);

	//Read function RVAs
	std::vector<uint32_t> functionRVAs = this->m_helperInputFile.ReadArray<uint32_t>(
		this->m_streamInput, 
		this->FindFileOffsetViaRVA(exportTable.u32ExportAddressRva),
		exportTable.u32AddressTable);

	//Read function name RVAs
	std::vector<uint32_t> nameRVAs = this->m_helperInputFile.ReadArray<uint32_t>(
		this->m_streamInput, 
		this->FindFileOffsetViaRVA(exportTable.u32NamePointerRva),
		exportTable.u32NumNamePointers);

	//Read function ordinal RVAs
	std::vector<uint16_t> ordinals = this->m_helperInputFile.ReadArray<uint16_t>(
		this->m_streamInput, 
		this->FindFileOffsetViaRVA(exportTable.u32OrdinalTableRva),
		exportTable.u32NumNamePointers);
	
	//Pull out names and offsets
	for (auto nameRva : nameRVAs)
	{
		auto nameOffset = this->FindFileOffsetViaRVA(nameRva);
		nameOffsets.push_back(nameOffset);

		auto fxnName = ParseStringViaOffset(nameOffset);
		names.push_back(fxnName);
	}

	//Pull out function offsets
	std::vector<uint32_t> functionOffsets;
	for (auto functionRVA : functionRVAs)
	{
		auto functionOffset = this->FindFileOffsetViaRVA(functionRVA);
		functionOffsets.push_back(functionOffset);
	}

	//Pull out ordinal offsets
	std::vector<uint32_t> resolvedOrdinals;
	for (auto ordinal : ordinals)
	{
		auto resolvedOrdinal = ordinal + exportTable.u32OrdinalBase;
		resolvedOrdinals.push_back(resolvedOrdinal);
	}

	//Get file offsets
	auto adrOffset = this->FindFileOffsetViaRVA(exportTable.u32ExportAddressRva);
	auto nmeOffset = this->FindFileOffsetViaRVA(exportTable.u32NamePointerRva);
	auto ordOffset = this->FindFileOffsetViaRVA(exportTable.u32OrdinalTableRva);

	//Build table
	PortableExecutableData::ExportTableFull desc(dllName, exportTable, functionRVAs, nameRVAs, ordinals,
		names, resolvedOrdinals, functionOffsets, nameOffsets, adrOffset, nmeOffset, ordOffset);

	this->m_dataExportTableFull = desc;
}

//-------------------------------------------
/// <summary>
/// Read import address table (.idata)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryImportAddressTable64()
{
	this->IterateImportAddressTable64();
}

//-------------------------------------------
/// <summary>
/// Read import table (.idata)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryImportTable64()
{
	//Get RVA for import directory
	auto importTableRva = this->m_dataDirectories.dataImport;
	if (importTableRva.u32VirtualAddress == 0 && importTableRva.u32Size == 0)
		return;

	//Find location in file
	auto importTableRawOffset = this->FindFileOffsetViaRVA(importTableRva.u32VirtualAddress);

	//Read directory into vector of entries
	auto importTable = this->m_helperInputFile.ReadArray<PortableExecutableData::ImageImportTableEntry>(
		this->m_streamInput, //Stream
		importTableRawOffset,//Offset
		importTableRva.u32Size / sizeof(PortableExecutableData::ImageImportTableEntry)); //Array size

	//Loop through import table entries
	for (const auto& descriptor : importTable)
	{
		if (descriptor.u32Name == 0)
			continue;

		//Get DLL name offset and parse string
		auto dllNameOffset = this->FindFileOffsetViaRVA(descriptor.u32Name);
		auto name = ParseStringViaOffset(dllNameOffset);

		//Find location in file
		auto firstThunkRawOffset = this->FindFileOffsetViaRVA(descriptor.u32FirstThunk);

		auto thunks = this->IterateThunksImportTable64(firstThunkRawOffset);

		//Store 
		{
			PortableExecutableData::ImportTableEntryFull desc(name, descriptor, firstThunkRawOffset);
			desc.dataThunks = thunks;
			m_vecImportTableEntryFull.push_back(desc);
		}
	}

	this->m_dataImportTableFull.m_vecEntries = m_vecImportTableEntryFull;
}


//-------------------------------------------
/// <summary>
/// Read exception table (.rdata)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryLoadConfigTable()
{
	auto loadConfigDir = this->m_dataDirectories.dataLoadConfig;
	if (loadConfigDir.u32VirtualAddress == 0 || loadConfigDir.u32Size == 0)
		return;

	uint32_t loadConfigOffset = this->FindFileOffsetViaRVA(loadConfigDir.u32VirtualAddress);

	// Read the load config directory
	auto loadConfig = this->m_helperInputFile.ReadDynamicStruct<PortableExecutableData::ImageLoadConfigTable64>(
		this->m_streamInput, 
		loadConfigOffset, 
		loadConfigDir.u32Size);

	this->m_dataLoadConfigTableFull.m_dataLoadConfig64 = loadConfig;

	// Optional pointer tables
	//if (loadConfig.u64SEHandlerTable != 0 && loadConfig.u64SEHandlerCount != 0)
	//{
	//	uint32_t seOffset = this->FindFileOffsetViaRVA(loadConfig.u64SEHandlerTable);
	//	this->m_dataLoadConfigTableFull.m_vecSehHandlers.resize(loadConfig.u64SEHandlerCount);

	//	for (uint32_t i = 0; i < loadConfig.u64SEHandlerCount; i++)
	//	{
	//		this->m_dataLoadConfigTableFull.m_vecSehHandlers[i] = this->m_helperInputFile.ReadStruct<uint32_t>(this->m_streamInput, seOffset);
	//		seOffset += sizeof(uint32_t);
	//	}
	//}

	//if (loadConfig.u64GuardCFFunctionTable != 0 && loadConfig.u32GuardFlags != 0)
	//{
	//	uint32_t guardOffset = this->FindFileOffsetViaRVA(loadConfig.u64GuardCFFunctionTable);
	//	uint32_t count = loadConfig.u32GuardFlags & 0xFFFF; // GuardCFCount might be masked in flags
	//	this->m_dataLoadConfigTableFull.m_vecGuardFunctions.resize(count);

	//	for (uint32_t i = 0; i < count; i++)
	//	{
	//		this->m_dataLoadConfigTableFull.m_vecGuardFunctions[i] = this->m_helperInputFile.ReadStruct<uint32_t>(this->m_streamInput, guardOffset);
	//		guardOffset += sizeof(uint32_t);
	//	}
	//}
}

//-------------------------------------------
/// <summary>
/// Read exception table (.rsrc)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryResourceTable()
{
	auto resourceTableRva = this->m_dataDirectories.dataResource;
	if (resourceTableRva.u32VirtualAddress == 0 || resourceTableRva.u32Size == 0)
		return;

	auto resourceTableOffset = this->FindFileOffsetViaRVA(resourceTableRva.u32VirtualAddress);

	ParseResourceDirectory(resourceTableRva.u32VirtualAddress, resourceTableOffset, 0, 0);
	this->m_dataResourceTableFull.m_dataResources = this->m_vecResourceEntryFull;
}

//-------------------------------------------
/// <summary>
/// Read exception table (.rdata)
/// </summary>
//-------------------------------------------
void PortableExecutable::ReadDirectoryTlsTable()
{
	auto tlsDir = this->m_dataDirectories.dataThreadLocalStorage;
	if (tlsDir.u32VirtualAddress == 0 || tlsDir.u32Size == 0)
		return;

	uint32_t tlsOffset = this->FindFileOffsetViaRVA(tlsDir.u32VirtualAddress);

	if (this->m_bIsPePlus) // 64-bit
	{
		auto tls = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageTlsDirectory64>(this->m_streamInput, tlsOffset);
		//m_dataTls64 = tls;
		this->m_dataTlsTableFull.m_dataTls64 = tls;

		// Optionally parse callbacks
		ParseTLSCallbacks(tls.u64AddressOfCallBacks);
	}
	else
	{
		auto tls = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageTlsDirectory32>(this->m_streamInput, tlsOffset);
		//m_dataTls32 = tls;
		this->m_dataTlsTableFull.m_dataTls32 = tls;

		ParseTLSCallbacks(tls.u32AddressOfCallBacks);
	}
}

//-------------------------------------------
/// <summary>
/// Read optional header
/// </summary>
/// <param name="offset"></param>
//-------------------------------------------
void PortableExecutable::ReadOptionalHeader(uint32_t offset)
{
	switch (this->m_u16peType)
	{
	case PortableExecutableData::u16Standard:
		this->m_dataOptionalHeader32 = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageOptionalHeader32>(this->m_streamInput, offset);
		return;
	case PortableExecutableData::u16Plus:
		this->m_dataOptionalHeader64 = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageOptionalHeader64>(this->m_streamInput, offset);
		return;
	}
}

//-------------------------------------------
/// <summary>
/// Read PE directories
/// </summary>
/// <param name="rollingIterator"></param>
//-------------------------------------------
void PortableExecutable::ReadPeDirectories()
{
	this->ResolveDirectorySections();

	//Import Table
	switch (this->m_u16peType)
	{
	case PortableExecutableData::u16Standard:
		throw std::runtime_error("Not Implemented");
	case PortableExecutableData::u16Plus:
		this->ReadDirectoryImportTable64();//.idata
		this->ReadDirectoryImportAddressTable64();//.idata
	}

	//Export Table
	this->ReadDirectoryExportTable(); //.edata

	//Exception Table
	this->ReadDirectoryExceptionTable(); //.pdata

	//Resource Table
	this->ReadDirectoryResourceTable(); //.rsrc

	//Load Config Table
	this->ReadDirectoryLoadConfigTable(); //.rdata

	//Base Relocation Table
	this->ReadDirectoryBaseRelocationTable(); //.reloc

	//COM Descriptor Table
	this->ReadDirectoryComTable(); //.text

	//TLS Table
	this->ReadDirectoryTlsTable(); //.rdata

	//Debug Directory
	this->ReadDirectoryDebugTable(); //.rdata

	//Delay Imports Directory
	this->ReadDelayImports();
}

//-------------------------------------------
/// <summary>
/// Read PE headers
/// </summary>
/// <param name="rollingIterator"></param>
//-------------------------------------------
void PortableExecutable::ReadPeHeaders(uint32_t& rollingIterator)
{
	//Get offset of PE magic values offset, update iterator
	{
		auto peSigAddOffsetBE = this->m_helperInputFile.ReadBytes<std::uint8_t>(
			this->m_streamInput,							//Stream
			this->m_dataPortableExecutable.u8CoffSigOffset, //Offset
			this->m_dataPortableExecutable.u8CoffSigSize    //Bytes
		);

		auto peSigAddOffsetLE = BytesHelper::BytesToUInt32LE(peSigAddOffsetBE);

		if (!std::get<1>(peSigAddOffsetLE))
			throw std::runtime_error("CheckPeValid: Failed to convert PE sig offset");

		rollingIterator = std::get<0>(peSigAddOffsetLE);
	}

	//Read COFF header, validate machine type, update iterator
	{
		this->ReadPeCoffHeader(rollingIterator);
		this->ValidateSupportedMachineType();

		//Increment iterator (don't do in function)
		rollingIterator += sizeof(PortableExecutableData::ImageCoffHeader);
	}

	//Read PE type, validate
	// *Need to know this beforehand when reading in an optional header, size differs
	{
		this->ReadPeType(rollingIterator);
		this->ValidateSupportedPeType();
	}

	//Read optional header, store if PE 
	{
		this->ReadOptionalHeader(rollingIterator);

		switch (this->m_u16peType)
		{
		case PortableExecutableData::u16Standard:
			rollingIterator += sizeof(PortableExecutableData::ImageOptionalHeader32);
			m_bIsPePlus = false;
			break;
		case PortableExecutableData::u16Plus:
			rollingIterator += sizeof(PortableExecutableData::ImageOptionalHeader64);
			m_bIsPePlus = true;
			break;
		}
	}

	//Read complete directory tables
	{
		this->ReadDataDirectories(rollingIterator);
		rollingIterator += sizeof(PortableExecutableData::ImageDirectories);
	}

	//Read in all section headers
	{
		this->ReadSectionHeaders(rollingIterator);
		rollingIterator += (this->m_dataCoffHeader.u16NumberOfSections * sizeof(PortableExecutableData::ImageSectionHeader));
	}
}

//-------------------------------------------
/// <summary>
/// Read PE type
/// </summary>
/// <param name="offset"></param>
//-------------------------------------------
void PortableExecutable::ReadPeType(uint32_t offset)
{
	auto peTypeBytes = this->m_helperInputFile.ReadBytes<std::uint8_t>(this->m_streamInput, offset, 2);

	auto peType = BytesHelper::BytesToUInt16LE(peTypeBytes);
	if (!std::get<1>(peType))
		throw std::runtime_error("ReadPeType: Failed to convert PE type value");

	this->m_u16peType = std::get<0>(peType);
}

//-------------------------------------------
/// <summary>
/// Read section headers
/// </summary>
/// <param name="offset"></param>
//-------------------------------------------
void PortableExecutable::ReadSectionHeaders(uint32_t offset)
{
	//Iterate sections
	for (uint16_t i = 0; i < this->m_dataCoffHeader.u16NumberOfSections; i++)
	{
		PortableExecutableData::SectionHeaderFull data;

		//Read section header
		data.dataSctionHeader = this->m_helperInputFile.ReadStruct<PortableExecutableData::ImageSectionHeader>(this->m_streamInput, offset);

		//Populate metadata
		PortableExecutableData::SectionHeaderMetadata metaData(
			data.dataSctionHeader.u32VirtualSize,
			data.dataSctionHeader.u32VirtualAddress,
			data.dataSctionHeader.u32SizeOfRawData,
			data.dataSctionHeader.u32PointerToRawData);

		data.dataMetadata = metaData;
		data.dataMetadata.strSection = reinterpret_cast<char*>(data.dataSctionHeader.u8Name);
		this->m_vecSectionHeadersFull.push_back(data);

		//Store RVA->ImageSectionFull for quick lookups
		this->m_mapSectionHeaders[data.dataSctionHeader.u32VirtualAddress] = data;

		offset += sizeof(PortableExecutableData::ImageSectionHeader);
	}
}

//-------------------------------------------
/// <summary>
/// Resovles directories and sections they live
/// </summary>
//-------------------------------------------
void PortableExecutable::ResolveDirectorySections()
{
	{
		PortableExecutableData::DirectoryFull dirFull;
		auto exportDir = this->m_dataDirectories.dataExport;						//Copy directory
		auto section = this->FindSectionViaRVA(exportDir.u32VirtualAddress);		//Get associated section
		auto offset = this->FindFileOffsetViaRVA(exportDir.u32VirtualAddress);		//Get offset
		dirFull.dataDir = exportDir;												//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;          //Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strExportDir;  //Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;                      //Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto importDir = this->m_dataDirectories.dataImport;						 //Copy directory
		auto section = this->FindSectionViaRVA(importDir.u32VirtualAddress);         //Get associated section
		auto offset = this->FindFileOffsetViaRVA(importDir.u32VirtualAddress);       //Get offset
		dirFull.dataDir = importDir;                                                 //Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;           //Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strImportDir;   //Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;                       //Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto resourceDir = this->m_dataDirectories.dataResource;					 //Copy directory
		auto section = this->FindSectionViaRVA(resourceDir.u32VirtualAddress);		 //Get associated section
		auto offset = this->FindFileOffsetViaRVA(resourceDir.u32VirtualAddress);     //Get offset
		dirFull.dataDir = resourceDir;												 //Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;			 //Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strResourceDir; //Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;						 //Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto exceptionDir = this->m_dataDirectories.dataException;					 //Copy directory
		auto section = this->FindSectionViaRVA(exceptionDir.u32VirtualAddress);		 //Get associated section
		auto offset = this->FindFileOffsetViaRVA(exceptionDir.u32VirtualAddress);	 //Get offset
		dirFull.dataDir = exceptionDir;												 //Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;			 //Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strExceptionDir;//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;						 //Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto securityDir = this->m_dataDirectories.dataSecurity;					//Copy directory
		auto section = this->FindSectionViaRVA(securityDir.u32VirtualAddress);		//Get associated section
		auto offset = this->FindFileOffsetViaRVA(securityDir.u32VirtualAddress);	//Get offset
		dirFull.dataDir = securityDir;												//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;			//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strSecurityDir;//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;						//Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto baseRelocationDir = this->m_dataDirectories.dataBaseLocation;			    //Copy directory
		auto section = this->FindSectionViaRVA(baseRelocationDir.u32VirtualAddress);    //Get associated section
		auto offset = this->FindFileOffsetViaRVA(baseRelocationDir.u32VirtualAddress);  //Get offset
		dirFull.dataDir = baseRelocationDir;										    //Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;			    //Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strBaseLocationDir;//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;							//Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto debugDir = this->m_dataDirectories.dataDebug;								//Copy directory
		auto section = this->FindSectionViaRVA(debugDir.u32VirtualAddress);				//Get associated section
		auto offset = this->FindFileOffsetViaRVA(debugDir.u32VirtualAddress);			//Get offset
		dirFull.dataDir = debugDir;														//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;				//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strDebug;			//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;							//Store raw file offset
		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto archDir = this->m_dataDirectories.dataArchitecture;						//Copy directory
		auto section = this->FindSectionViaRVA(archDir.u32VirtualAddress);				//Get associated section
		auto offset = this->FindFileOffsetViaRVA(archDir.u32VirtualAddress);			//Get offset
		dirFull.dataDir = archDir;														//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;				//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strArchitecture;   //Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;							//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto globalPtrDir = this->m_dataDirectories.dataGlobalPtr;						//Copy directory
		auto section = this->FindSectionViaRVA(globalPtrDir.u32VirtualAddress);			//Get associated section
		auto offset = this->FindFileOffsetViaRVA(globalPtrDir.u32VirtualAddress);		//Get offset
		dirFull.dataDir = globalPtrDir;													//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;				//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strGlobalPtr;		//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;							//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto tlsDir = this->m_dataDirectories.dataThreadLocalStorage;						//Copy directory
		auto section = this->FindSectionViaRVA(tlsDir.u32VirtualAddress);					//Get associated section
		auto offset = this->FindFileOffsetViaRVA(tlsDir.u32VirtualAddress);					//Get offset
		dirFull.dataDir = tlsDir;															//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strThreadLocalStorage; //Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto loadConfigDir = this->m_dataDirectories.dataLoadConfig;						//Copy directory
		auto section = this->FindSectionViaRVA(loadConfigDir.u32VirtualAddress);			//Get associated section
		auto offset = this->FindFileOffsetViaRVA(loadConfigDir.u32VirtualAddress);			//Get offset
		dirFull.dataDir = loadConfigDir;													//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strLoadConfig;			//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto boudImportDir = this->m_dataDirectories.dataBoundImport;						//Copy directory
		auto section = this->FindSectionViaRVA(boudImportDir.u32VirtualAddress);			//Get associated section
		auto offset = this->FindFileOffsetViaRVA(boudImportDir.u32VirtualAddress);			//Get offset
		dirFull.dataDir = boudImportDir;													//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strBoundImport;		//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto importAddressDir = this->m_dataDirectories.dataImportAddress;					//Copy directory
		auto section = this->FindSectionViaRVA(importAddressDir.u32VirtualAddress);			//Get associated section
		auto offset = this->FindFileOffsetViaRVA(importAddressDir.u32VirtualAddress);		//Get offset
		dirFull.dataDir = importAddressDir;													//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strImportAddress;		//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto delayImportDir = this->m_dataDirectories.dataDelayImport;						//Copy directory
		auto section = this->FindSectionViaRVA(delayImportDir.u32VirtualAddress);			//Get associated section
		auto offset = this->FindFileOffsetViaRVA(delayImportDir.u32VirtualAddress);			//Get offset
		dirFull.dataDir = delayImportDir;													//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strDelayImport;		//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto comDescDir = this->m_dataDirectories.dataComDescriptor;						//Copy directory
		auto section = this->FindSectionViaRVA(comDescDir.u32VirtualAddress);				//Get associated section
		auto offset = this->FindFileOffsetViaRVA(comDescDir.u32VirtualAddress);				//Get offset
		dirFull.dataDir = comDescDir;														//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strComDescriptor;		//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}

	{
		PortableExecutableData::DirectoryFull dirFull;
		auto zeroDir = this->m_dataDirectories.dataReservedZeros;							//Copy directory
		auto section = this->FindSectionViaRVA(zeroDir.u32VirtualAddress);					//Get associated section
		auto offset = this->FindFileOffsetViaRVA(zeroDir.u32VirtualAddress);				//Get offset
		dirFull.dataDir = zeroDir;															//Store directory
		dirFull.dataMetadata.strSection = section.dataMetadata.strSection;					//Store section name
		dirFull.dataMetadata.strDirectory = m_dataPortableExecutable.strReservedZeros;		//Store directory name
		dirFull.dataMetadata.u32RawDataAddressOffset = offset;								//Store raw file offset

		this->m_vecDirectoriesFull.push_back(dirFull);
	}
}

//-------------------------------------------
/// <summary>
/// Validate Machine type
/// </summary>
//-------------------------------------------
void PortableExecutable::ValidateSupportedMachineType()
{
	switch (this->m_dataCoffHeader.u16Machine)
	{
	case PortableExecutableData::u16Machinex64:
		return;
	case PortableExecutableData::u16Machinex86:
		return;
	}

	throw std::runtime_error("ValidateSupportedMachineType: Unsupported type");
}

//-------------------------------------------s
/// <summary>
/// Validate PE type
/// </summary>
//-------------------------------------------
void PortableExecutable::ValidateSupportedPeType()
{
	switch (this->m_u16peType)
	{
	case PortableExecutableData::u16Standard:
		return;
	case PortableExecutableData::u16Plus:
		return;
	}

	throw std::runtime_error("ValidateSupportedPeType: Unsupported type");
}



#endif