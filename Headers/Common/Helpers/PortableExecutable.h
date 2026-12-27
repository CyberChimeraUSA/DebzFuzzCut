#ifndef PORTABLE_EXECUTABLE_HELPERS
#define PORTABLE_EXECUTABLE_HELPERS

#include "InputFileHelper.h"
#include "../Data/PortableExecutableData.h"

#include <string>
#include <map>
#include <fstream>

class PortableExecutable
{
public:
	PortableExecutable(std::string path);
	~PortableExecutable() noexcept;
#if 1
	const PortableExecutableData::ComTableFull GetComTable();
	const PortableExecutableData::DelayLoadTableFull GetDelayedImportTable();
	const PortableExecutableData::ExportTableFull GetExportTable();
	const PortableExecutableData::ImportTableFull GetImportTable();
	const PortableExecutableData::ImportAddressTableFull GetImportAddressTable();
	const PortableExecutableData::ResourceTableFull GetResourceTable();
	const PortableExecutableData::ExceptionTableFull GetExceptionTable();
	const PortableExecutableData::LoadConfigTableFull GetLoadConfigTable();
	const PortableExecutableData::BaseRelocationTableFull GetBaseRelocationTable();
	const PortableExecutableData::TlsTableFull GetTlsTable();
	const PortableExecutableData::DebugTableFull GetDebugTable();
	const PortableExecutableData::ImageOptionalHeader64 GetImageOptionalHeader64();
	const uint32_t GetImageOptionalHeader64StartAddress();

protected:

private:
	bool m_bIsPePlus;
	uint16_t m_u16peType;

	std::ifstream m_streamInput;

	InputFileHelper m_helperInputFile;
	PortableExecutableData m_dataPortableExecutable;

	//Headers
	PortableExecutableData::ImageCoffHeader m_dataCoffHeader;
	PortableExecutableData::ImageOptionalHeader64 m_dataOptionalHeader64;
	PortableExecutableData::ImageOptionalHeader32 m_dataOptionalHeader32;
	std::vector<PortableExecutableData::SectionHeaderFull> m_vecSectionHeadersFull;
	std::map<uint32_t, PortableExecutableData::SectionHeaderFull> m_mapSectionHeaders;
	std::vector<PortableExecutableData::DirectoryFull> m_vecDirectoriesFull;


	//Directories
	PortableExecutableData::ImageDirectories m_dataDirectories; 

	//Directory Tables
	PortableExecutableData::ExportTableFull m_dataExportTableFull; //.edata
	PortableExecutableData::ImportTableFull m_dataImportTableFull; //.idata
	PortableExecutableData::ImportAddressTableFull m_dataImportAddressTableFull; //.idata
	PortableExecutableData::ExceptionTableFull m_dataExceptionTableFull;//.pdata
	PortableExecutableData::ResourceTableFull m_dataResourceTableFull;//.rsrc
	PortableExecutableData::LoadConfigTableFull m_dataLoadConfigTableFull; //.rdata
	PortableExecutableData::BaseRelocationTableFull m_dataBaseRelocationTableFull;  //.reloc
	PortableExecutableData::ComTableFull m_dataComTableFull; //.text
	PortableExecutableData::TlsTableFull m_dataTlsTableFull; //.rdata
	PortableExecutableData::DebugTableFull m_dataDebugTableFull; //.rdata
	PortableExecutableData::DelayLoadTableFull m_dataDelayLoadTableFull; //.didat

	//Table Entries
	std::vector<PortableExecutableData::ImportTableEntryFull> m_vecImportTableEntryFull; //.idata
	std::vector<PortableExecutableData::ImportAddressTableEntryFull> m_vecImportAddressTableEntryFull; //.idata
	std::vector<PortableExecutableData::ExceptionTableEntryFull> m_vecExceptionTableEntryFull; //.pdata
	std::vector<PortableExecutableData::ChainedExceptionTableEntryFull> m_vecChainedExceptionTableEntryFull;//.pdata
	std::vector<PortableExecutableData::ImageRuntimeFunction> m_vecChainedExceptions; //.pdata
	std::vector<PortableExecutableData::ResourceTableEntryFull> m_vecResourceEntryFull; //.rsrc
	std::vector<PortableExecutableData::BaseRelocationTableEntryFull> m_vecBaseRelocationBlocksFull; //.reloc
	std::vector<PortableExecutableData::DebugTableEntryFull> m_vecDebugFull; //.rdata
	std::vector<PortableExecutableData::DelayLoadEntryFull> m_vecDelayedLoadFull; //.didat

	void CheckPeValid();

	void ReadPeHeaders(uint32_t& rollingOffect);
	void ReadPeDirectories();

	void ReadPeCoffHeader(uint32_t offset);
	void ReadPeType(uint32_t offset);
	void ReadOptionalHeader(uint32_t offset);
	void ReadDataDirectories(uint32_t offset);
	void ReadSectionHeaders(uint32_t offset);
	void ReadDirectoryImportTable64();
	void ReadDirectoryImportAddressTable64();
	void ReadDirectoryExportTable();
	void ReadDirectoryExceptionTable();
	void ReadDirectoryResourceTable();
	void ReadDirectoryLoadConfigTable();
	void ReadDirectoryBaseRelocationTable();
	void ReadDirectoryComTable();
	void ReadDirectoryTlsTable();
	void ReadDirectoryDebugTable();
	void ReadDelayImports();

	void ValidateSupportedPeType();
	void ValidateSupportedMachineType();
	
	std::string ParseStringViaOffset(uint32_t offset);
	std::vector<PortableExecutableData::ImportTableThunkData64Full> IterateThunksImportTable64(uint32_t offsetFirstThunk);
	void IterateImportAddressTable64();

	void ParseResourceDirectory(uint32_t baseOfResourceRva, uint32_t baseOfResourceOffset, uint32_t dirOffset, uint32_t depth = 0);
	void ParseChainedExceptions();
	void ParseChainedExceptions(PortableExecutableData::ImageRuntimeFunction runtime, uint32_t beginOffset, uint32_t endOffset, uint32_t unwindInfo, uint32_t nestedLevel = 0);
	void ParseTLSCallbacks(uint64_t callbacksRva);

	void ResolveDirectorySections();

	PortableExecutableData::SectionHeaderFull FindSectionViaRVA(uint32_t rva);
	uint32_t FindFileOffsetViaRVA(uint32_t rva);

#endif
};

#endif