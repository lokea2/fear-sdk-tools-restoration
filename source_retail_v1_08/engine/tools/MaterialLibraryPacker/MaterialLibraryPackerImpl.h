#ifndef __MATERIALLIBRARYPACKERIMPL_H__
#define __MATERIALLIBRARYPACKERIMPL_H__

#include "IPackerImpl.h"
#include "ltbasedefs.h"
#include "ltvector.h"
#include "StringTable.h"
#include <windows.h>
#include <string>
#include <vector>

class CProjectDirInfo;
class ILTOutConverter;

typedef CStringTableTemplate<char, CStringTableHashCompare<char> > TStringTable;

class CMaterialLibraryPackerImpl : public IPackerImpl
{
public:
	CMaterialLibraryPackerImpl();
	virtual ~CMaterialLibraryPackerImpl();

	virtual bool GetPackerName(char* szBuffer, int nBufferSize);
	virtual bool RequestUserOptions(IPackerUI* pUI);
	virtual bool PropertyChanged(CPackerProperty* pProperty, CPackerPropList* pPropList, IPackerUI* pUI);
	virtual bool Process(const char* szFilename, CPackerPropList* pPropList, IPackerOutput* pOutput);

private:
	// Reconstructed names for private types, fields and routines, except the
	// two ImportMaterialInstance methods identified by their assertions.
	struct SMaterialParam
	{
		uint32 m_nParam;
		uint32 m_nValue;
	};

	struct SMaterialInstance
	{
		uint32 m_nInstanceName;
		uint32 m_nShaderName;
		std::vector<SMaterialParam> m_Params;
	};

	struct SParamInfo
	{
		SParamInfo(uint32 nType, const char* szName) :
			m_nType(nType), m_sName(szName)
		{
		}

		uint32 m_nType;
		std::string m_sName;
		uint32 m_nOffset;
	};

	struct SFloat3
	{
		LTVector m_vValue;
		uint32 m_nOffset;
	};

	struct SFloat4
	{
		LTVector4 m_vValue;
		uint32 m_nOffset;
	};

	struct CCompareInstances
	{
		TStringTable* m_pStrings;
		bool operator()(const SMaterialInstance& Left, const SMaterialInstance& Right) const
		{
			return LTStrICmp(m_pStrings->GetString(Left.m_nInstanceName),
				m_pStrings->GetString(Right.m_nInstanceName)) < 0;
		}
	};

	typedef std::vector<SMaterialInstance> TMaterialInstances;

	bool LocateProject(const char* szFilename);
	uint8 PackLibrary(const char* szFilename, const char* szPlatform);
	void Free();
	bool ImportMaterialInstancesInFolder(const char* szPath);
	bool ImportMaterialInstance(const char* szInstance);
	void ImportQueuedFiles(uint32& nNextFile);
	static unsigned int __cdecl ImportThread(void* pData);
	uint32 AddParam(const char* szName, uint32 nType);
	uint32 AddFloat3(const float* pValue);
	uint32 AddFloat4(const float* pValue);
	bool WriteDataTable(std::vector<uint8>& Data, const char* szPlatform);
	bool WriteLibrary(ILTOutConverter& OutFile, const char* szPlatform);

	CProjectDirInfo* m_pProjectDir;
	TMaterialInstances m_Instances;
	uint32 m_nParams;
	uint32 m_nDataSize;
	TStringTable* m_pStrings;
	std::vector<SParamInfo> m_ParamInfo;
	// Element type inferred. The retail packer initializes and frees this
	// vector but the remaining reachable code never populates it.
	std::vector<uint32> m_ScalarData;
	std::vector<SFloat3> m_Float3Data;
	std::vector<SFloat4> m_Float4Data;
	std::vector<std::string> m_Files;
	CRITICAL_SECTION m_FileLock;
	HANDLE m_hFileQueued;
	HANDLE m_hScanComplete;
	std::string m_sPlatform;
	uint32 m_nFilesFound;
	uint32 m_nFailures;
};

#endif
