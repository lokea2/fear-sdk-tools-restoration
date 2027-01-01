// The schema data of the value type Struct and the .struct files. See GDBEditTypeStructData.h about the names.
#include "stdafx.h"
#include "GDBEditTypeStructData.h"
#include "GDBEditTypeStruct.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditFindMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "UnicodeFileParse.h"
#include "resourceextensions.h"
#include "ltstrutils.h"
#include <algorithm>

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_STRUCT, CGDBEditTypeStructData::Create);

// All loaded .struct files
class CGDBEditStructFileList : public std::vector<CGDBEditStructFile*>
{
public:
	~CGDBEditStructFileList()
	{
		for (uint32 i = 0; i < size(); ++i)
			(*this)[i]->Term();
		for (uint32 i = 0; i < size(); ++i)
			(*this)[i]->Release();
		resize(0);
	}
};

static CGDBEditStructFileList* s_pStructFiles = NULL;

static CGDBEditStructFileList* GetStructFiles()
{
	if (!s_pStructFiles)
		s_pStructFiles = new CGDBEditStructFileList;
	return s_pStructFiles;
}

struct SFindStructFile
{
	SFindStructFile(const wchar_t* szFileName) { m_sFileName = szFileName; }
	bool operator()(CGDBEditStructFile* pFile) const { return LTStrIEquals(pFile->m_sStructFile.c_str(), m_sFileName.c_str()); }

	std::wstring m_sFileName;
};

void EnumerateStructFiles(GDBEditSourceControlFileFn pFn, void* pUser)
{
	for (uint32 i = 0; i < GetStructFiles()->size(); ++i)
		pFn((*GetStructFiles())[i], pUser);
}

static void SaveStructFiles()
{
	for (uint32 i = 0; i < GetStructFiles()->size(); ++i)
		(*GetStructFiles())[i]->Save();
}

static void CheckInStructFiles()
{
	for (uint32 i = 0; i < GetStructFiles()->size(); ++i)
		(*GetStructFiles())[i]->SaveAndCheckIn();
}

static void UndoStructFiles()
{
	for (uint32 i = 0; i < GetStructFiles()->size(); ++i)
		(*GetStructFiles())[i]->UndoIfCheckedOut();
}

static void RefreshStructFiles()
{
	for (uint32 i = 0; i < GetStructFiles()->size(); ++i)
		(*GetStructFiles())[i]->Refresh();
}

static int OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser)
{
	switch (nMsg)
	{
	case GDBEDIT_NOTIFY_ENUMERATE_FILES:
		{
			struct SParams
			{
				GDBEditSourceControlFileFn	m_pFn;
				void*						m_pUser;
			};
			SParams* pParams = (SParams*)pData;
			EnumerateStructFiles(pParams->m_pFn, pParams->m_pUser);
		}
		break;
	case GDBEDIT_NOTIFY_SAVE_DONE:
		SaveStructFiles();
		break;
	case GDBEDIT_NOTIFY_CHECK_IN_FILES:
		CheckInStructFiles();
		break;
	case GDBEDIT_NOTIFY_UNDO_FILES:
		UndoStructFiles();
		break;
	case GDBEDIT_NOTIFY_REFRESHED:
		RefreshStructFiles();
		break;
	case GDBEDIT_NOTIFY_CLOSED:
		if (s_pStructFiles)
		{
			delete s_pStructFiles;
			s_pStructFiles = NULL;
		}
		break;
	}
	return 0;
}

bool CGDBEditTypeStructData::s_bRegistered = false;

CGDBEditTypeStructData::CGDBEditTypeStructData(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params), m_pStructFile(NULL)
{
	if (s_bRegistered != true)	// nobody sets it, the manager ignores the repetitions
		theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify, NULL);

	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	wchar_t szPath[1024];
	_wsplitpath(Params.m_szFileName, szDrive, szDir, NULL, NULL);
	_wmakepath(szPath, szDrive, szDir, NULL, NULL);
	std::wstring sFile(szPath);
	sFile += Params.m_szData;
	std::wstring sFullPath;
	const wchar_t* szFile = sFile.c_str();
	theApp.m_GDBEditMgr.ResolvePath(szFile, sFullPath);
	std::vector<CGDBEditStructFile*>::iterator it = std::find_if(GetStructFiles()->begin(), GetStructFiles()->end(), SFindStructFile(sFullPath.c_str()));
	if (it != GetStructFiles()->end())
	{
		m_pStructFile = *it;
		return;
	}
	m_pStructFile = new CGDBEditStructFile;
	if (!m_pStructFile)
		return;
	m_pStructFile->AddRef();
	if (!m_pStructFile->LoadStruct(Params))
	{
#line 88
		LTERROR("CGDBEditTypeStructData::CGDBEditTypeStructData");
		delete m_pStructFile;
		m_pStructFile = NULL;
		return;
	}
	GetStructFiles()->push_back(m_pStructFile);
}

CGDBEditSchemaAttribData* CGDBEditTypeStructData::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditTypeStructData* pData = new CGDBEditTypeStructData(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditTypeStructData::Clone() const
{
	CGDBEditTypeStructData* pData = new CGDBEditTypeStructData;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

int CGDBEditTypeStructData::FindSameAttribute(const CGDBEditAttrib* pAttrib) const
{
	if (!m_pStructFile)
		return -1;
	for (int i = 0; i < (int)m_pStructFile->m_aAttributes.size(); ++i)
	{
		if (m_pStructFile->m_aAttributes[i]->IsSame(pAttrib))
			return i;
	}
	return -1;
}

bool CGDBEditTypeStructData::SynchronizeStructAttributes()
{
#line 230
	LTASSERT(m_pStructFile, "CGDBEditTypeStructData::SynchronizeStructAttributes");
	if (!m_pStructFile)
		return false;
	return m_pStructFile->SynchronizeStructs();
}

void CGDBEditStructFile::Term()
{
	for (uint32 i = 0; i < m_aAttribData.size(); ++i)
		m_aAttribData[i]->Release();
	m_aAttribData.resize(0);
	for (int i = m_aAttributes.size() - 1; i >= 0; --i)
		m_aAttributes[i]->Release();
	m_aAttributes.resize(0);
}

bool CGDBEditStructFile::AddStructAttribute(const wchar_t* szName, const wchar_t* szType, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	CGDBEditType* pType = CGDEditTypeMgr::CreateType(szType, szDefault, pSchemaData, NULL);
	if (!pType)
		return false;
	pType->SetName(szName);
	m_aAttributes.push_back(pType);
	return true;
}

bool CGDBEditStructFile::LoadStruct(const wchar_t* szFileName)
{
	CUnicodeFileParse_ReadOnly File;
	bool bImported = File.Import(szFileName);
	if (!bImported)
	{
		switch (::GetLastError())
		{
		case ERROR_INVALID_DATA:
		{
			CString sText;
			sText.Format(L"The following struct file is not in Unicode format and cannot be parsed:\n\n%s", szFileName);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Struct File Format", MB_ICONERROR);
		}
		break;
		default:
		{
			CString sText;
			sText.Format(L"An unexpected error occurred when parsing the following struct file:\n\n%s", szFileName);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Unexpected Struct File Error", MB_ICONERROR);
		}
		break;
		}
		return false;
	}

	wchar_t szPrefix[] = L"Attrib.";
	m_sStructFile = szFileName;
	CGDBEditSchema::SortAttributes(File.GetSections(), m_sStructFile.c_str());
	std::wstring sName;
	GetName(sName);
	std::wstring sHelp;
	std::wstring sType;
	std::wstring sData;
	std::wstring sDefault;
	std::wstring sUnicode;
	std::wstring sDeleted;
	std::wstring sInherit;
	for (uint32 i = 0; i < File.GetSections().size(); ++i)
	{
		if (_wcsnicmp(File.GetSections()[i].GetName(), szPrefix, LTARRAYSIZE(szPrefix) - 1) != 0)
			continue;
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Type", sType))
			continue;
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Data", sData))
			sData.resize(0);
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Default", sDefault))
			sDefault.resize(0);
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Deleted", sDeleted))
			sDeleted.resize(0);
		bool bDeleted = LTStrIEquals(sDeleted.c_str(), L"True");
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Unicode", sUnicode))
			sUnicode.resize(0);
		bool bUnicode = LTStrIEquals(sUnicode.c_str(), L"True");
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Inherit", sInherit))
			sInherit.resize(0);
		bool bInherit = !LTStrIEquals(sInherit.c_str(), L"False");
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Help", sHelp))
			sHelp.resize(0);
		int nValues = File.ReadInteger(File.GetSections()[i].GetName(), L"Values");
		if (nValues == 0)
			nValues = 1;
		int nBuild = GetAttributeBuild(File.GetSections()[i].GetName());
		std::wstring sAttribute;
		GetAttributeName(File.GetSections()[i].GetName(), sAttribute);

		const wchar_t* szHelp = sHelp.c_str();
		const wchar_t* szData = sData.c_str();
		const wchar_t* szName = sAttribute.c_str();
		SGDBEditSchemaAttribParams Params;
		Params.m_szName = szName;
		Params.m_szData = szData;
		Params.m_szHelpText = szHelp;
		Params.m_szFileName = szFileName;
		Params.m_nNumValues = nValues;
		Params.m_bUnicode = bUnicode;
		Params.m_nBuild = nBuild;
		Params.m_bDeferred = bDeleted;
		Params.m_bInherit = bInherit;
		Params.m_pSchema = NULL;
		CGDBEditSchemaAttribData* pSchemaData = GDBEditSchemaAttribDataMgr::CreateAttribData(sType.c_str(), Params);
		if (!pSchemaData)
		{
			CString sText;
			const wchar_t* szStruct = sName.c_str();
			const wchar_t* szType = sType.c_str();
			sText.Format(L"Failed to create attribute of type '%s' in struct '%s'.  The attribute type may be invalid.\n\n%s", szType, szStruct, szFileName);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Attribute", MB_ICONERROR);
			continue;
		}
		m_aAttribData.push_back(pSchemaData);
		AddStructAttribute(sAttribute.c_str(), sType.c_str(), sDefault.c_str(), pSchemaData);
	}
	uint32 nFileTime;
	if (CGDBEditSourceControlFile::GetFileTime(&nFileTime))
		CGDBEditSourceControlFile::m_nFileTime = nFileTime;
	return true;
}

bool CGDBEditStructFile::UndoCheckOut()
{
	bool bResult = CGDBEditSourceControlFile::UndoCheckOut();
	Reload();
	return bResult;
}

bool CGDBEditStructFile::LoadStruct(const SGDBEditSchemaAttribParams& Params)
{
	if (!CResExtUtil::IsFileOfType(Params.m_szData, L"struct"))
	{
		CString sText;
		sText.Format(L"The data field of the following 'Struct' attribute is invalid.\n\nAttribute:\t %s\nData:\t %s\nSchema:\t %s", Params.m_szName, Params.m_szData, Params.m_szFileName);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Data Field", MB_ICONERROR);
		return false;
	}
	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	wchar_t szPath[1024];
	_wsplitpath(Params.m_szFileName, szDrive, szDir, NULL, NULL);
	_wmakepath(szPath, szDrive, szDir, NULL, NULL);
	std::wstring sFile(szPath);
	sFile += Params.m_szData;
	std::wstring sFullPath;
	const wchar_t* szFile = sFile.c_str();
	theApp.m_GDBEditMgr.ResolvePath(szFile, sFullPath);
	if (::GetFileAttributes(sFullPath.c_str()) == INVALID_FILE_ATTRIBUTES)
	{
		CString sText;
		sText.Format(L"Cannot locate the following struct file specified in schema '%s', attribute '%s':\n\n%s", Params.m_pSchema->GetName(), Params.m_szName, sFullPath.c_str());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Struct Path", MB_ICONERROR);
		return false;
	}
	return LoadStruct(sFullPath.c_str());
}

bool CGDBEditStructFile::Refresh()
{
	if (!CGDBEditSourceControlFile::Refresh())
		return false;
	Reload();
	return true;
}

bool CGDBEditStructFile::GetName(std::wstring& sName)
{
	wchar_t szName[256];
	_wsplitpath(m_sStructFile.c_str(), NULL, NULL, szName, NULL);
	sName = szName;
	return true;
}

// Gives all values the attributes that the file has now
bool CGDBEditStructFile::SynchronizeStructs()
{
	for (uint32 i = 0; i < m_aStructs.size(); ++i)
	{
		CGDBEditTypeStruct* pStruct = m_aStructs[i];
		if (!pStruct)
			continue;
		for (uint32 j = 0; j < pStruct->GetAttributePointerList().size(); ++j)
		{
			CGDBEditTypeStruct::TAttributeList* pList = pStruct->GetAttributePointerList()[j];
			for (int k = pList->size() - 1; k >= 0; --k)
			{
				uint32 n;
				for (n = 0; n < m_aAttributes.size(); ++n)
				{
					if (pList->at(k)->IsSame(m_aAttributes[n]))
						break;
				}
				if (n == m_aAttributes.size())
				{
					CGDBEditType* pAttrib = pList->at(k);
					pList->erase(pList->begin() + k);
					pAttrib->Release();
				}
			}
			for (uint32 n = 0; n < m_aAttributes.size(); ++n)
			{
				if (pList->size() <= n || !m_aAttributes[n]->IsSame(pList->at(n)))
				{
					CGDBEditType* pSource = m_aAttributes[n];
					if (pSource)
					{
						CGDBEditType* pAttrib = pSource->Clone(pStruct->GetParentRecord());
						if (pAttrib)
						{
							pList->insert(pList->begin() + n, pAttrib);
							pAttrib->SetParentAttrib(pStruct);
						}
					}
				}
			}
			theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED, pStruct->GetParentRecord());
		}
	}
	return true;
}

bool CGDBEditStructFile::Save()
{
	if (!IsModified())
		return true;
	if (!CheckOut())
		return false;
	CUnicodeFileParse_ReadWrite File;
	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
	{
		CGDBEditType* pAttrib = m_aAttributes[i];
		if (!pAttrib)
			continue;
		CGDBEditSchemaAttribData* pData = m_aAttribData[i];
		if (!pData)
			continue;
		CString sSection;
		int nBuild = pAttrib->m_nBuild;
		sSection.Format(L"Attrib.%s.%d", pAttrib->GetName(), nBuild);
		File.WriteString(sSection, L"Type", pAttrib->GetClassTypeName());
		File.WriteString(sSection, L"Data", pData->GetData());
		File.WriteString(sSection, L"Default", pAttrib->m_pDefault->GetValue(0));
		File.WriteBoolean(sSection, L"Unicode", pData->IsUnicode());
		File.WriteBoolean(sSection, L"Deleted", pData->IsDeferred());
		File.WriteInteger(sSection, L"Values", pData->GetNumValues());
		File.WriteString(sSection, L"Help", pData->GetHelpText());
	}
	const wchar_t* szFile = m_sStructFile.c_str();
	return File.Export(szFile, true);
}
