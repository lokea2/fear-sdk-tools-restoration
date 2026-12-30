#include <afxwin.h>
#include "MaterialLibraryPackerImpl.h"
#include "IPackerUI.h"
#include "PackerProperty.h"
#include "resourceextensions.h"
#include "ltoutendianconverter.h"
#include "ltoutnullconverter.h"
#include "streamsim_fear.h"
#include <algorithm>
#include <string.h>

// The read-only WorldPacker overlay omits accessors used by the material
// packer. These declarations retain its layout and virtual interfaces.
// GetName on CMaterialFile and the additional typed accessors are inferred.
#ifndef __MATERIALINSTANCEPARAM_H__
#define __MATERIALINSTANCEPARAM_H__

#include "ltbasedefs.h"
#include "ltvector.h"
#include "ltmatrix.h"

class ILTInStream;
class ILTOutStream;

enum EMaterialInstanceParamType
{
	eMatParamType_Invalid = 0,
	eMatParamType_Texture = 1,
	eMatParamType_Float3  = 2,
	eMatParamType_Float4  = 3,
	eMatParamType_Int     = 4,
	eMatParamType_Float   = 5,
	eMatParamType_Bool    = 6,
	eMatParamType_Matrix  = 7,
};

class CMaterialInstanceParam
{
public:
	CMaterialInstanceParam();
	virtual ~CMaterialInstanceParam();

	virtual bool Load(ILTInStream& InStream) = 0;
	virtual bool Save(ILTOutStream& OutStream) const = 0;
	virtual EMaterialInstanceParamType GetType() const = 0;
	virtual CMaterialInstanceParam* Clone() const = 0;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther) = 0;

	bool Compare(const CMaterialInstanceParam* pOther) const;

	const char* GetName() const;
	void SetName(const char* pszName);
	void SetDescription(const char* pszDesc);

protected:
	CMaterialInstanceParam(const CMaterialInstanceParam& Other);

	char* m_pszName;
	char* m_pszDescription;
};

class CMaterialInstanceParam_Texture : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Texture();
	CMaterialInstanceParam_Texture(const CMaterialInstanceParam_Texture& Other);
	virtual ~CMaterialInstanceParam_Texture();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	void SetFilename(const char* pszFilename);
	const char* GetFilename() const;

	void SetMapping(uint32 nMapping);
	uint32 GetMapping() const;

	void SetTextureLayer(uint32 nLayer);
	void SetPreviewTexture(bool bPreview);

protected:
	char*  m_pszFilename;
	uint32 m_nMapping;
	uint32 m_nTextureLayer;
	bool   m_bPreviewTexture;
};

class CMaterialInstanceParam_Float3 : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Float3();
	CMaterialInstanceParam_Float3(const CMaterialInstanceParam_Float3& Other);
	virtual ~CMaterialInstanceParam_Float3();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_vValue.x; }
	const float* GetValuePtr() const { return &m_vValue.x; }

protected:
	LTVector m_vValue;
};

class CMaterialInstanceParam_Float4 : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Float4();
	CMaterialInstanceParam_Float4(const CMaterialInstanceParam_Float4& Other);
	virtual ~CMaterialInstanceParam_Float4();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_vValue.x; }
	const float* GetValuePtr() const { return &m_vValue.x; }

protected:
	LTVector4 m_vValue;
};

class CMaterialInstanceParam_Int : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Int();
	CMaterialInstanceParam_Int(const CMaterialInstanceParam_Int& Other);
	virtual ~CMaterialInstanceParam_Int();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	int32* GetValuePtr() { return &m_nValue; }
	int32 GetValue() const { return m_nValue; }

protected:
	int32 m_nValue;
};

class CMaterialInstanceParam_Float : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Float();
	CMaterialInstanceParam_Float(const CMaterialInstanceParam_Float& Other);
	virtual ~CMaterialInstanceParam_Float();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_fValue; }
	const float& GetValue() const { return m_fValue; }

protected:
	float m_fValue;
};

class CMaterialInstanceParam_Bool : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Bool();
	CMaterialInstanceParam_Bool(const CMaterialInstanceParam_Bool& Other);
	virtual ~CMaterialInstanceParam_Bool();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	void SetValue(bool bVal) { m_bValue = bVal; }
	bool GetValue() const { return m_bValue; }

protected:
	bool m_bValue;
};

class CMaterialInstanceParam_Matrix : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Matrix();
	CMaterialInstanceParam_Matrix(const CMaterialInstanceParam_Matrix& Other);
	virtual ~CMaterialInstanceParam_Matrix();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_mValue.m[0][0]; }

protected:
	LTMatrix m_mValue;
};

#endif

#ifndef __PACKMATERIAL_H__
#define __PACKMATERIAL_H__

#include "ltbasedefs.h"
#include <map>
#include <string>

class ILTInStream;
class CMaterialInstanceParam;
class CMaterialInfoMgr;
class CMaterialInfo;
struct SVertexDeclElement;

class CMaterialFile
{
public:
	CMaterialFile();
	virtual ~CMaterialFile();

	bool Load(ILTInStream& InFile, CMaterialInfoMgr& MaterialInfoMgr);
	const CMaterialInfo* GetMaterialInfo() const;
	const char* GetName() const;
	uint32 GetNumInstanceParams() const;
	const CMaterialInstanceParam* GetInstanceParam(uint32 nIndex) const;

private:
	void Free();
	bool SetMaterialInfo(const CMaterialInfo* pMaterialInfo, bool bPreserveValues);
	bool SetMaterial(const char* pszMaterial, CMaterialInfoMgr& MaterialInfoMgr, bool bPreserveValues);

	const CMaterialInfo* m_pMaterialInfo;
	CMaterialInstanceParam** m_ppInstanceParams;
	uint32 m_nInstanceParams;
	char* m_pszMaterialName;
};

class CPackMaterialMgr
{
public:
	static CPackMaterialMgr& GetSingleton();
	CMaterialFile* GetMaterial(const char* pszMaterial);

private:
	CPackMaterialMgr() {}
	~CPackMaterialMgr();

	typedef std::map<std::string, CMaterialFile*> TMaterialMap;
	TMaterialMap m_Materials;
};

#endif

#include "MaterialInfo.h"
#include "MaterialInfoMgr.h"

// Shared with the restored ProjectDirInfo.cpp.
class CProjectDirInfo
{
public:
	CProjectDirInfo();
	~CProjectDirInfo();

	bool LoadProjectFile(const char* pszProjectFile);
	bool MakeRelativePath(const char* pszSrc, char* pszDest, uint32 nDestLen) const;
	bool GetPlatformPath(const char* pszPlatform, const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetXenonPath(const char* pszPath, char* pszDest, uint32 nDestLen) const;
	const char* GetResourceRoot() const { return m_sResourceRoot.c_str(); }

private:
	void BuildProjectPath(const char* pszBaseDir, const char* pszPath, bool bDirectory, std::string& sResult) const;

public:
	std::string		m_sGame;
	std::string		m_sProjectFileDir;
	std::string		m_sResourceRoot;
	std::string		m_sToolsRoot;
	std::string		m_sPCDir;
	std::string		m_sXenonDir;
	std::string		m_sClientFx;
	std::string		m_sGameServer;
	std::string		m_sGameDatabase;
	std::string		m_sSourceControlProvider;
	std::string		m_sSourceControlDatabase;
	std::string		m_sPCBinary;
	std::string		m_sPCWorking;
	std::string		m_sXenonBinary;
	std::string		m_sXenonWorking;
};

bool LocateProject(const char* pszInputFile, CProjectDirInfo& ProjectDir, bool bFindProj00);
bool ConvertSourceToRuntimeFilename(const char* pszSource, char* pszDest, uint32 nDestLen);
void SetPackerOutput(IPackerOutput* pOutput);
bool CheckFileWriteable(const char* pszFilename);
void ActivateTask(const char* pszTaskName);
void ReportError(const char* pszMsg, ...);
void ReportWarning(const char* pszMsg, ...);
void ReportMessage(const char* pszMsg, ...);

// Reconstructed global name.
static CMaterialLibraryPackerImpl g_GlobalPacker;

#define PROPTAB_COMMON "Common"

ILTOutConverter* CreateOutConverter(const char* szPlatform, ILTOutStream* pStream)
{
	if (LTStrICmp(szPlatform, "PC") == 0)
		return new LTOutNullConverter(*pStream);
	if (LTStrICmp(szPlatform, "Xenon") == 0)
		return new LTOutEndianConverter(*pStream);
	return NULL;
}

CMaterialLibraryPackerImpl::CMaterialLibraryPackerImpl() :
	m_pProjectDir(NULL),
	m_pStrings(NULL)
{
	InitializeCriticalSectionAndSpinCount(&m_FileLock, 0x80000400);
	m_hFileQueued = CreateEvent(NULL, FALSE, FALSE, NULL);
	m_hScanComplete = CreateEvent(NULL, FALSE, FALSE, NULL);
}

CMaterialLibraryPackerImpl::~CMaterialLibraryPackerImpl()
{
	CloseHandle(m_hFileQueued);
	CloseHandle(m_hScanComplete);
	DeleteCriticalSection(&m_FileLock);
}

bool CMaterialLibraryPackerImpl::GetPackerName(char* szBuffer, int nBufferSize)
{
	LTStrCpy(szBuffer, "Material Library Packer", nBufferSize);
	return true;
}

bool CMaterialLibraryPackerImpl::PropertyChanged(CPackerProperty*, CPackerPropList*, IPackerUI*)
{
	return true;
}

bool CMaterialLibraryPackerImpl::RequestUserOptions(IPackerUI* pUI)
{
	pUI->CreateProperty(CPackerInterfaceProperty("Platform Settings", CPackerInterfaceProperty::TEXT_LEFT), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerInterfaceProperty("Separator", CPackerInterfaceProperty::SEPARATOR), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerBoolProperty("PC", true, "Packs the material library for the PC platform"), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerBoolProperty("Xenon", false, "Packs the material library for the Xenon platform"), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerInterfaceProperty("Material Settings", CPackerInterfaceProperty::TEXT_LEFT), PROPTAB_COMMON);
	pUI->CreateReference("Separator", PROPTAB_COMMON);
	return true;
}

extern "C" __declspec(dllexport) IPackerImpl* AssociatePacker(const char* szFilename)
{
	if (CResExtUtil::IsFileOfType(szFilename, RESEXT_MATERIAL_LIBRARY_SOURCE))
		return &g_GlobalPacker;
	return NULL;
}

bool CMaterialLibraryPackerImpl::LocateProject(const char* szFilename)
{
	CProjectDirInfo* pProjectDir = new CProjectDirInfo;
	if (!pProjectDir)
		return false;

	bool bResult = true;
	if (!::LocateProject(szFilename, *pProjectDir, true))
	{
		delete pProjectDir;
		pProjectDir = NULL;
		if (m_pProjectDir)
		{
			delete m_pProjectDir;
			m_pProjectDir = NULL;
		}
		bResult = false;
	}
	m_pProjectDir = pProjectDir;
	return bResult;
}

// Reconstructed helper name.
template <class T>
void FreeVector(std::vector<T>& Values)
{
	std::vector<T> Empty;
	Values.swap(Empty);
}

void CMaterialLibraryPackerImpl::Free()
{
	FreeVector(m_Instances);
	FreeVector(m_ParamInfo);
	FreeVector(m_ScalarData);
	FreeVector(m_Float3Data);
	FreeVector(m_Float4Data);
	FreeVector(m_Files);
	if (m_pStrings)
	{
		delete m_pStrings;
		m_pStrings = NULL;
	}
	if (m_pProjectDir)
	{
		delete m_pProjectDir;
		m_pProjectDir = NULL;
	}
}

bool CMaterialLibraryPackerImpl::ImportMaterialInstancesInFolder(const char* szPath)
{
#line 387 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\MaterialLibraryPacker\\MaterialLibraryPackerImpl.cpp"
	LTASSERT(szPath, "Invalid folder path");
#line 428 "MaterialLibraryPackerImpl.cpp"
	if (!szPath)
		return false;

	std::string sSearch(szPath);
	sSearch += "*.*";
	WIN32_FIND_DATA FindData = { 0 };
	HANDLE hFind = FindFirstFile(sSearch.c_str(), &FindData);
	if (hFind == INVALID_HANDLE_VALUE)
		return false;

	do
	{
		if (FindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			if (LTStrICmp(FindData.cFileName, ".") == 0 ||
				LTStrICmp(FindData.cFileName, "..") == 0)
				continue;

			std::string sFolder(szPath);
			sFolder += FindData.cFileName;
			sFolder += "\\";
			ImportMaterialInstancesInFolder(sFolder.c_str());
		}

		if (CResExtUtil::IsFileOfType(FindData.cFileName, RESEXT_MATERIAL))
		{
			std::string sFile(szPath);
			sFile += FindData.cFileName;

			EnterCriticalSection(&m_FileLock);
			m_Files.push_back(sFile);
			++m_nFilesFound;
			SetEvent(m_hFileQueued);
			LeaveCriticalSection(&m_FileLock);
		}
	}
	while (FindNextFile(hFind, &FindData));

	FindClose(hFind);
	return true;
}

void CMaterialLibraryPackerImpl::ImportQueuedFiles(uint32& nNextFile)
{
	for (;;)
	{
		char szFilename[512];
		szFilename[0] = '\0';
		EnterCriticalSection(&m_FileLock);
		if (nNextFile < m_Files.size())
			LTStrCpy(szFilename, m_Files[nNextFile].c_str(), LTARRAYSIZE(szFilename));
		LeaveCriticalSection(&m_FileLock);

		if (!szFilename[0])
			break;

		++nNextFile;
		if (!ImportMaterialInstance(szFilename))
			++m_nFailures;
	}
}

unsigned int __cdecl CMaterialLibraryPackerImpl::ImportThread(void* pData)
{
	CMaterialLibraryPackerImpl* pPacker = static_cast<CMaterialLibraryPackerImpl*>(pData);
	unsigned int nResult = 0;
	if (!pPacker)
		return -1;

	HANDLE hEvents[2] = { pPacker->m_hScanComplete, pPacker->m_hFileQueued };
	uint32 nNextFile = 0;
	for (;;)
	{
		switch (WaitForMultipleObjects(LTARRAYSIZE(hEvents), hEvents, FALSE, INFINITE))
		{
			case WAIT_OBJECT_0 + 1:
				pPacker->ImportQueuedFiles(nNextFile);
				continue;
			case WAIT_OBJECT_0:
				break;
			default:
				nResult = -1;
		}
		break;
	}
	pPacker->ImportQueuedFiles(nNextFile);

	ReportMessage("Tried to imported %d materials", nNextFile);
	ReportMessage("Failed to import %d materials", pPacker->m_nFailures);
	ReportMessage("Successfully imported %d materials", nNextFile - pPacker->m_nFailures);
	return nResult;
}

// Reconstructed helper name.
static inline uint32 AlignStringSize(uint32 nBytes)
{
	uint32 nRemainder = nBytes % 4;
	return nRemainder ? nBytes + 4 - nRemainder : nBytes;
}

uint32 CMaterialLibraryPackerImpl::AddParam(const char* szName, uint32 nType)
{
	for (uint32 nParam = 0; nParam < m_ParamInfo.size(); ++nParam)
	{
		const SParamInfo* pParam = &m_ParamInfo[nParam];
		const char* szParamName = pParam->m_sName.c_str();
		if (LTStrICmp(szParamName, szName) == 0 && pParam->m_nType == nType)
			return nParam;
	}

	uint32 nIndex = m_ParamInfo.size();
	m_ParamInfo.push_back(SParamInfo(nType, szName));
	uint32 nNameSize = AlignStringSize(LTStrLen(szName) + 1);
	m_nDataSize += nNameSize + sizeof(uint32);
	return nIndex;
}

uint32 CMaterialLibraryPackerImpl::AddFloat3(const float* pValue)
{
	for (uint32 nValue = 0; nValue < m_Float3Data.size(); ++nValue)
	{
		const SFloat3& Value = m_Float3Data[nValue];
		if (pValue[0] == Value.m_vValue.x && pValue[1] == Value.m_vValue.y && pValue[2] == Value.m_vValue.z)
			return nValue;
	}

	uint32 nIndex = m_Float3Data.size();
	SFloat3 Value = { LTVector(pValue[0], pValue[1], pValue[2]), 0 };
	m_Float3Data.push_back(Value);
	return nIndex;
}

uint32 CMaterialLibraryPackerImpl::AddFloat4(const float* pValue)
{
	for (uint32 nValue = 0; nValue < m_Float4Data.size(); ++nValue)
	{
		const SFloat4& Value = m_Float4Data[nValue];
		if (pValue[0] == Value.m_vValue.x && pValue[1] == Value.m_vValue.y &&
			pValue[2] == Value.m_vValue.z && pValue[3] == Value.m_vValue.w)
			return nValue;
	}

	uint32 nIndex = m_Float4Data.size();
	SFloat4 Value = { LTVector4(pValue[0], pValue[1], pValue[2], pValue[3]), 0 };
	m_Float4Data.push_back(Value);
	return nIndex;
}

bool CMaterialLibraryPackerImpl::ImportMaterialInstance(const char* szInstance)
{
#line 517 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\MaterialLibraryPacker\\MaterialLibraryPackerImpl.cpp"
	LTASSERT(szInstance, "Invalid material instance path");
#line 580 "MaterialLibraryPackerImpl.cpp"
	if (!szInstance)
	{
		ReportWarning("Invalid material instance path");
		return false;
	}

	ILTInStream* pInFile = OpenInFile(szInstance);
	if (!pInFile)
	{
		ReportWarning("Failed to open '%s' for reading! The material instance could be locked.", szInstance);
		return false;
	}

	CMaterialFile Material;
	if (!Material.Load(*pInFile, CMaterialInfoMgr::GetSingleton()))
	{
		ReportWarning("Failed to load the following material instance. %s", szInstance);
		pInFile->Release();
		return false;
	}
	pInFile->Release();

	if (!Material.GetName())
	{
		ReportWarning("Invalid material instance.  The instance has no name. %s", szInstance);
		return false;
	}
	const CMaterialInfo* pInfo = Material.GetMaterialInfo();
	if (!pInfo)
	{
		ReportWarning("Invalid material instance.  The instance has no material information. %s", szInstance);
		return false;
	}
	if (!pInfo->GetFilename())
	{
		ReportWarning("Invalid material info.  The material has no shader. %s", szInstance);
		return false;
	}

	char szRuntimeName[256];
	char szRelativePath[256];
	m_pProjectDir->MakeRelativePath(szInstance, szRelativePath, sizeof(szRelativePath));
	ConvertSourceToRuntimeFilename(szRelativePath, szRuntimeName, sizeof(szRuntimeName));
	uint32 nInstanceName = m_pStrings->AddString(szRuntimeName);
	ConvertSourceToRuntimeFilename(pInfo->GetFilename(), szRuntimeName, sizeof(szRuntimeName));
	uint32 nShaderName = m_pStrings->AddString(szRuntimeName);

	{
		SMaterialInstance Instance = { nInstanceName, nShaderName };
		m_Instances.push_back(Instance);
	}
	SMaterialInstance& Instance = m_Instances[m_Instances.size() - 1];

	for (uint32 nParam = 0; nParam < Material.GetNumInstanceParams(); ++nParam)
	{
		const CMaterialInstanceParam* pParam = Material.GetInstanceParam(nParam);
		if (!pParam)
		{
			ReportWarning("Invalid parameter detected. Shader: %s, Instance: %s, Parameter: %d",
				pInfo->GetFilename(), Material.GetName(), nParam);
			return false;
		}

		uint32 nParamIndex = AddParam(pParam->GetName(), pParam->GetType());
		uint32 nValue;
		switch (pParam->GetType())
		{
			case eMatParamType_Texture:
			{
				const CMaterialInstanceParam_Texture* pTexture =
					static_cast<const CMaterialInstanceParam_Texture*>(pParam);
				if (!pTexture->GetFilename())
					continue;

				ConvertSourceToRuntimeFilename(pTexture->GetFilename(), szRuntimeName, sizeof(szRuntimeName));
				nValue = m_pStrings->AddString(szRuntimeName);
				break;
			}
			case eMatParamType_Float3:
				nValue = AddFloat3(static_cast<const CMaterialInstanceParam_Float3*>(pParam)->GetValuePtr());
				break;
			case eMatParamType_Float4:
				nValue = AddFloat4(static_cast<const CMaterialInstanceParam_Float4*>(pParam)->GetValuePtr());
				break;
			case eMatParamType_Int:
				nValue = static_cast<const CMaterialInstanceParam_Int*>(pParam)->GetValue();
				break;
			case eMatParamType_Float:
			{
				const float& fValue = static_cast<const CMaterialInstanceParam_Float*>(pParam)->GetValue();
				memcpy(&nValue, &fValue, sizeof(nValue));
				break;
			}
			case eMatParamType_Bool:
				nValue = static_cast<const CMaterialInstanceParam_Bool*>(pParam)->GetValue();
				break;
			case eMatParamType_Matrix:
				ReportWarning("Matrix parameters are obsolete. Shader: %s, Instance: %s, Parameter: %s",
					pInfo->GetFilename(), Material.GetName(), pParam->GetName());
				return false;
			default:
				ReportWarning("Unknown parameter type.  Type: %d, Shader: %s, Instance: %s, Parameter: %s",
					pParam->GetType(), pInfo->GetFilename(), Material.GetName(), pParam->GetName());
				return false;
		}

		SMaterialParam Param = { nParamIndex, nValue };
		Instance.m_Params.push_back(Param);
		++m_nParams;
	}
	return true;
}

const char* CMaterialFile::GetName() const
{
	return m_pszMaterialName;
}

bool CMaterialLibraryPackerImpl::WriteDataTable(std::vector<uint8>& Data, const char* szPlatform)
{
	ILTOutStream* pStream = OpenOutMemoryStream(Data);
	if (!pStream)
	{
		ReportError("Failed to create memory data table stream!");
		return false;
	}

	ILTOutConverter* pOut = CreateOutConverter("PC", pStream);
	if (!pOut)
	{
		ReportError("Unable to create conversion stream for data table. Failed packing.");
		pStream->Release();
		return false;
	}

	for (uint32 nData = 0; nData < m_Float3Data.size(); ++nData)
	{
		m_Float3Data[nData].m_nOffset = static_cast<uint32>(pOut->GetPos());
		*pOut << m_Float3Data[nData].m_vValue.x;
		*pOut << m_Float3Data[nData].m_vValue.y;
		*pOut << m_Float3Data[nData].m_vValue.z;
	}
	for (uint32 nData = 0; nData < m_Float4Data.size(); ++nData)
	{
		m_Float4Data[nData].m_nOffset = static_cast<uint32>(pOut->GetPos());
		*pOut << m_Float4Data[nData].m_vValue.x;
		*pOut << m_Float4Data[nData].m_vValue.y;
		*pOut << m_Float4Data[nData].m_vValue.z;
		*pOut << m_Float4Data[nData].m_vValue.w;
	}
	pOut->Release();
	return true;
}

bool CMaterialLibraryPackerImpl::WriteLibrary(ILTOutConverter& OutFile, const char* szPlatform)
{
	OutFile << LTMakeFourCC('M', 'T', 'L', 'B');
	OutFile << uint32(1);
	OutFile << m_nParams;
	OutFile << uint32(m_Instances.size());

	const TStringTable& StringTable = *m_pStrings;
	uint32 nStringSize;
	const char* pStrings;
	StringTable.GetData(nStringSize, pStrings);
	std::vector<uint8> Data;
	if (!WriteDataTable(Data, szPlatform))
		return false;

	uint32 nDataSize = Data.size();
	OutFile << nStringSize + nDataSize + m_nDataSize;
	uint32 nTableStart = static_cast<uint32>(OutFile.GetPos());

	if (nStringSize && !OutFile.WriteDataRaw(pStrings, nStringSize))
	{
		ReportError("Failed to write the string table to file");
		return false;
	}

	if (!Data.empty() && !OutFile.WriteDataRaw(&Data[0], nDataSize))
	{
		ReportError("Failed to write the data table to file");
		return false;
	}

	if (!m_ParamInfo.empty())
	{
		for (uint32 nParam = 0; nParam < m_ParamInfo.size(); ++nParam)
		{
			m_ParamInfo[nParam].m_nOffset = static_cast<uint32>(OutFile.GetPos()) - nTableStart;
			OutFile << m_ParamInfo[nParam].m_nType;

			uint32 nNameSize = LTStrLen(m_ParamInfo[nParam].m_sName.c_str()) + 1;
			OutFile.WriteDataRaw(m_ParamInfo[nParam].m_sName.c_str(), nNameSize);
			switch (AlignStringSize(nNameSize) - nNameSize)
			{
				case 3: OutFile << int8(0); // fall through
				case 2: OutFile << int8(0); // fall through
				case 1: OutFile << int8(0);
			}
		}
	}

	CCompareInstances Compare = { m_pStrings };
	std::sort(m_Instances.begin(), m_Instances.end(), Compare);
	for (uint32 nInstance = 0; nInstance < m_Instances.size(); ++nInstance)
	{
		OutFile << m_Instances[nInstance].m_nInstanceName;
		OutFile << m_Instances[nInstance].m_nShaderName;
		OutFile << uint32(m_Instances[nInstance].m_Params.size());

		for (uint32 nParam = 0; nParam < m_Instances[nInstance].m_Params.size(); ++nParam)
		{
			OutFile << m_ParamInfo[m_Instances[nInstance].m_Params[nParam].m_nParam].m_nOffset;

			switch (m_ParamInfo[m_Instances[nInstance].m_Params[nParam].m_nParam].m_nType)
			{
				case eMatParamType_Float3:
					OutFile << nStringSize + m_Float3Data[m_Instances[nInstance].m_Params[nParam].m_nValue].m_nOffset;
					break;
				case eMatParamType_Float4:
					OutFile << nStringSize + m_Float4Data[m_Instances[nInstance].m_Params[nParam].m_nValue].m_nOffset;
					break;
				default:
					OutFile << m_Instances[nInstance].m_Params[nParam].m_nValue;
					break;
			}
		}
	}
	return true;
}

uint8 CMaterialLibraryPackerImpl::PackLibrary(const char* szFilename, const char* szPlatform)
{
	if (LTStrICmp(szPlatform, "PC") != 0 && LTStrICmp(szPlatform, "Xenon") != 0)
		return true;

	Free();
	m_sPlatform = szPlatform;
	m_nParams = 0;
	m_nDataSize = 0;

	std::string sTask("Packing Material Library for ");
	sTask += szPlatform;
	ActivateTask(sTask.c_str());

	if (!LocateProject(szFilename) || !m_pProjectDir)
	{
		ReportError("Failed to locate project locator file for resource!");
		return false;
	}

	m_pStrings = new TStringTable;
	if (!m_pStrings)
	{
		ReportError("Out of memory!");
		return false;
	}

	CMaterialInfoMgr::GetSingleton().SetBasePath(m_pProjectDir->GetResourceRoot());
	m_nFailures = 0;

	CWinThread* pThread = AfxBeginThread(ImportThread, this, THREAD_PRIORITY_NORMAL, CREATE_SUSPENDED);
	if (!pThread)
	{
		ReportError("Failed to create file parse thread");
		return false;
	}

	pThread->m_bAutoDelete = FALSE;
	ResumeThread(pThread->m_hThread);
	m_nFilesFound = 0;
	if (!ImportMaterialInstancesInFolder(m_pProjectDir->GetResourceRoot()))
		return false;

	ReportMessage("Found %d materials", m_nFilesFound);
	SetEvent(m_hScanComplete);
	WaitForSingleObject(pThread->m_hThread, INFINITE);

	DWORD nExitCode;
	GetExitCodeThread(pThread->m_hThread, &nExitCode);
	pThread->m_bAutoDelete = TRUE;
	pThread->Delete();
	if (nExitCode == DWORD(-1))
	{
		ReportError("The worker thread has exited with error code: %d.  Packing has been aborted.", nExitCode);
		return false;
	}

	std::string sOutput(szFilename);
	CResExtUtil::SetFileExtension(sOutput, RESEXT_MATERIAL_LIBRARY_PACKED);
	char szRelativePath[512];
	char szOutput[512];
	m_pProjectDir->MakeRelativePath(sOutput.c_str(), szRelativePath, sizeof(szRelativePath));
	m_pProjectDir->GetPlatformPath(szPlatform, szRelativePath, szOutput, sizeof(szOutput));
	sOutput = szOutput;
	ReportMessage("Output: %s", sOutput.c_str());

	if (!CheckFileWriteable(sOutput.c_str()))
	{
		ReportError("Unable to open destination file for writing '%s'. Failed packing.", sOutput.c_str());
		return false;
	}

	ILTOutStream* pOutStream = OpenOutFile(sOutput.c_str());
	if (!pOutStream)
	{
		ReportError("Unable to open destination file for writing '%s'. Failed packing.", sOutput.c_str());
		return false;
	}

	ILTOutConverter* pOut = CreateOutConverter("PC", pOutStream);
	if (!pOut)
	{
		ReportError("Unable to create conversion stream for file '%s'. Failed packing.", sOutput.c_str());
		LTSafeRelease(pOutStream);
		return false;
	}

	if (!WriteLibrary(*pOut, szPlatform))
	{
		LTSafeRelease(pOut);
		return false;
	}
	LTSafeRelease(pOut);
	return true;
}

bool CMaterialLibraryPackerImpl::Process(const char* szFilename, CPackerPropList*, IPackerOutput* pOutput)
{
	SetPackerOutput(pOutput);
	uint8 nResult = PackLibrary(szFilename, "PC");
	Free();
	return nResult;
}
