// The manager of the open database. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include <shlobj.h>
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditFindItem.h"
#include "GDBEdit.h"
#include "ltstrutils.h"

int TermStringIDs();	// of the string ID type (our name)

bool CGDBEditMgr::MatchText(const wchar_t* szText, const wchar_t* szFind, uint32 dwFlags)
{
	if (dwFlags & FIND_MATCH_CASE)
	{
		CString sText(szText);
		CString sFind(szFind);
		int nPos = sText.Find(sFind);
		if (nPos == -1)
			return false;
		if (dwFlags & FIND_WHOLE_WORD)
		{
			if (nPos != 0 && sText[nPos - 1] != L' ')
				return false;
			int nEnd = nPos + sFind.GetLength();
			if (nEnd < sText.GetLength() && sText[nEnd] != L' ')
				return false;
		}
	}
	else
	{
		CString sText(szText);
		CString sFind(szFind);
		sText.MakeLower();
		sFind.MakeLower();
		int nPos = sText.Find(sFind);
		if (nPos == -1)
			return false;
		if (dwFlags & FIND_WHOLE_WORD)
		{
			if (nPos != 0 && sText[nPos - 1] != L' ')
				return false;
			int nEnd = nPos + sFind.GetLength();
			if (nEnd < sText.GetLength() && sText[nEnd] != L' ')
				return false;
		}
	}
	return true;
}

static int OnAppNotify(uint32 nMsg, void* pData, void* pUser)
{
	switch (nMsg)
	{
	case 1:
		return 0;
	case 2:
		return 0;
	case 3:
		((CGDBEditMgr*)pUser)->LoadBuild();
		break;
	}
	return 0;
}

CGDBEditMgr::CGDBEditMgr()
{
	theApp.AddNotify(OnAppNotify, this);
	m_bModified = false;

	wchar_t szFile[1024];
	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	::GetModuleFileName(::GetModuleHandle(NULL), szFile, LTARRAYSIZE(szFile));
	_wsplitpath(szFile, szDrive, szDir, NULL, NULL);
	m_sToolsDir += szDrive;
	m_sToolsDir += szDir;
}

CGDBEditMgr::~CGDBEditMgr()
{
	Close();
	theApp.RemoveNotify(OnAppNotify, this);
	TermStringIDs();
}

uint32 CGDBEditMgr::GetBuildNumber(const wchar_t* szGameServer)
{
	std::wstring sFile;
	if (!szGameServer)
		sFile = m_ProjectDirInfo.GetGameServer();
	else
		sFile = szGameServer;
	if (sFile.empty() || !sFile[0])
		return 0;
	HMODULE hModule = ::LoadLibrary(sFile.c_str());
	if (!hModule)
		return 0;
	typedef uint32 (*GetBuildNumberFn)();
	GetBuildNumberFn pfnGetBuildNumber = (GetBuildNumberFn)::GetProcAddress(hModule, "GetBuildNumber");
	if (!pfnGetBuildNumber)
		return 0;
	uint32 nBuild = pfnGetBuildNumber();
	::FreeLibrary(hModule);
	return nBuild;
}

int CGDBEditMgr::SetBuild(uint32 nBuild)
{
	uint32 nOldBuild = m_nBuild;
	m_nBuild = nBuild;
	if (nOldBuild != nBuild)
		return Notify(GDBEDIT_NOTIFY_BUILD_CHANGED, NULL);
	return nOldBuild;
}

bool CGDBEditMgr::LoadBuild()
{
	if ((uint32)m_Settings.ReadInteger(L"Database", L"Version") >= m_nVersion)
	{
		if (m_Settings.IsKey(L"Database", L"Active.Build"))
			SetBuild(m_Settings.ReadInteger(L"Database", L"Active.Build"));
	}
	return true;
}

bool CGDBEditMgr::GetVirtualRecordPath(CGDBEditRecord* pRecord, std::wstring& sPath)
{
	if (!pRecord)
	{
		sPath = L"<Invalid Record>";
		return false;
	}
	sPath = pRecord->GetName();
	for (CGDBEditCategory* pCategory = pRecord->m_pParent; pCategory; pCategory = pCategory->m_pParent)
	{
		if (pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM)
			sPath = std::wstring(pCategory->GetName()) + std::wstring(L"/") + sPath;
	}
	return true;
}

bool CGDBEditMgr::GetRecordPath(CGDBEditRecord* pRecord, std::wstring& sPath)
{
	if (!pRecord)
	{
		sPath = L"<Invalid Record>";
		return false;
	}
	sPath = pRecord->GetName();
	for (CGDBEditCategory* pCategory = pRecord->m_pParent; pCategory; pCategory = pCategory->m_pParent)
		sPath = std::wstring(pCategory->GetName()) + std::wstring(L"/") + sPath;
	return true;
}

bool CGDBEditMgr::GetCategoryPath(CGDBEditCategory* pCategory, std::wstring& sPath)
{
	if (!pCategory)
	{
		sPath = L"<Invalid Category>";
		return false;
	}
	sPath = pCategory->GetName();
	for (CGDBEditCategory* pParent = pCategory->m_pParent; pParent; pParent = pParent->m_pParent)
		sPath = std::wstring(pParent->GetName()) + std::wstring(L"/") + sPath;
	return true;
}

bool CGDBEditMgr::GetSettingsFileName(std::wstring& sFileName)
{
	wchar_t szPath[1024];
	if (::SHGetFolderPath(AfxGetMainWnd()->GetSafeHwnd(), CSIDL_APPDATA | CSIDL_FLAG_CREATE, NULL, 0, szPath) != S_OK)
		return false;
	std::wstring sName(m_sDatabaseID.c_str());
	if (!sName[0])
		return false;
	sFileName = szPath;
	sFileName += L"\\Monolith Productions\\FEAR\\GDBEdit\\";
	sFileName += sName;
	sFileName += L".ini";
	return true;
}

bool CGDBEditMgr::LoadSettings()
{
	std::wstring sFileName;
	if (!GetSettingsFileName(sFileName))
		return false;
	return m_Settings.Import(sFileName.c_str());
}

bool CGDBEditMgr::SaveSettings()
{
	std::wstring sFileName;
	if (!GetSettingsFileName(sFileName))
		return false;
	return m_Settings.Export(sFileName.c_str(), 1);
}

bool CGDBEditMgr::IsAttributeAvailableForBuild(CGDBEditAttrib* pAttrib, uint32 nBuild)
{
#line 887
	LTASSERT(pAttrib, "CGDBEditMgr::IsAttributeAvailableForBuild");
	if (!pAttrib)
		return false;
	if (!pAttrib->m_pAttribData)
		return false;
	int nFirst;
	int nLast;
	pAttrib->GetBuildRange(nFirst, nLast);
	if ((uint32)nFirst <= nBuild && (nLast == -1 || (uint32)nLast >= nBuild) && !pAttrib->m_pAttribData->IsDeferred())
		return true;
	return false;
}

bool CGDBEditMgr::IsAttributeModifiedForBuild(CGDBEditAttrib* pAttrib, uint32 nBuild)
{
#line 907
	LTASSERT(pAttrib, "CGDBEditMgr::IsAttributeModifiedForBuild");
	if (!pAttrib)
		return false;
	if (IsAttributeAvailableForBuild(pAttrib, nBuild) != true)
	{
		int nFirst;
		int nLast;
		pAttrib->GetBuildRange(nFirst, nLast);
		if ((uint32)nFirst <= nBuild && pAttrib->IsModified())
			return true;
	}
	return false;
}

CGDBEditRecord* CGDBEditMgr::FindRecordInCategory(const wchar_t* szName, CGDBEditCategory* pCategory)
{
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (LTStrIEquals(pCategory->m_aRecords[i]->GetName(), szName))
			return pCategory->m_aRecords[i];
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!(pCategory->m_aCategories[i]->m_dwFlags & CATEGORY_FLAG_SYSTEM))
		{
			CGDBEditRecord* pRecord = FindRecordInCategory(szName, pCategory->m_aCategories[i]);
			if (pRecord)
				return pRecord;
		}
	}
	return NULL;
}

CGDBEditRecord* CGDBEditMgr::FindRecord(const wchar_t* szPath, CGDBEditCategory* pParent)
{
	bool bLast = false;
	std::wstring sName;
	const wchar_t* szSlash = wcschr(szPath, L'/');
	if (!szSlash)
	{
		bLast = true;
		sName = szPath;
	}
	else
		sName.assign(szPath, szSlash - szPath);
	if (!pParent)
	{
		if (bLast)
			return NULL;
		for (uint32 i = 0; i < m_aCategories.size(); ++i)
		{
			const wchar_t* szCategory = m_aCategories[i]->GetName();
			if (LTStrICmp(szCategory, sName.c_str()) == 0)
			{
				sName.resize(0);
				return FindRecord(szSlash + 1, m_aCategories[i]);
			}
		}
	}
	else
	{
		if (bLast)
			return FindRecordInCategory(sName.c_str(), pParent);
		for (uint32 i = 0; i < pParent->m_aCategories.size(); ++i)
		{
			const wchar_t* szCategory = pParent->m_aCategories[i]->GetName();
			if (LTStrICmp(szCategory, sName.c_str()) == 0)
			{
				sName.resize(0);
				return FindRecord(szSlash + 1, pParent->m_aCategories[i]);
			}
		}
	}
	return NULL;
}

CGDBEditCategory* CGDBEditMgr::FindCategory(const wchar_t* szPath, CGDBEditCategory* pParent)
{
	bool bLast = false;
	std::wstring sName;
	const wchar_t* szSlash = wcschr(szPath, L'/');
	if (!szSlash)
	{
		bLast = true;
		sName = szPath;
	}
	else
		sName.assign(szPath, szSlash - szPath);
	TCategoryList* pCategories = &m_aCategories;
	if (pParent)
		pCategories = &pParent->m_aCategories;
	for (uint32 i = 0; i < pCategories->size(); ++i)
	{
		const wchar_t* szCategory = (*pCategories)[i]->GetName();
		if (LTStrICmp(szCategory, sName.c_str()) == 0)
		{
			if (bLast)
				return (*pCategories)[i];
			sName.resize(0);
			return FindCategory(szSlash + 1, (*pCategories)[i]);
		}
	}
	return NULL;
}

CGDBEditSchema* CGDBEditMgr::FindSchema(const wchar_t* szName)
{
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (LTStrIEquals(m_aSchemas[i]->GetName(), szName))
			return m_aSchemas[i];
	}
	return NULL;
}

bool CGDBEditMgr::IsUniqueRecordNameInCategory(CGDBEditCategory* pCategory, const wchar_t* szName, CGDBEditRecord* pIgnore)
{
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (LTStrIEquals(pCategory->m_aRecords[i]->GetName(), szName))
		{
			if (pIgnore != pCategory->m_aRecords[i])
				return false;
			break;
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!(pCategory->m_aCategories[i]->m_dwFlags & CATEGORY_FLAG_SYSTEM) && !IsUniqueRecordNameInCategory(pCategory->m_aCategories[i], szName, NULL))
			return false;
	}
	return true;
}

bool CGDBEditMgr::IsUniqueCategoryName(CGDBEditCategory* pParent, const wchar_t* szName)
{
	if (!pParent)
	{
		for (uint32 i = 0; i < m_aCategories.size(); ++i)
		{
			const wchar_t* szCategory = m_aCategories[i]->GetName();
			if (LTStrICmp(szCategory, szName) == 0)
				return false;
		}
	}
	else
	{
		for (uint32 i = 0; i < pParent->m_aCategories.size(); ++i)
		{
			const wchar_t* szCategory = pParent->m_aCategories[i]->GetName();
			if (LTStrICmp(szCategory, szName) == 0)
				return false;
		}
	}
	return true;
}

bool CGDBEditMgr::FindInCategory(CGDBEditCategory* pCategory, const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser)
{
	if (dwFlags & FIND_CATEGORIES)
	{
		if (MatchText(pCategory->GetName(), szText, dwFlags))
			pFn(CGDBEditFindItem(pCategory, 0), pUser);
		if (dwFlags & FIND_COMMENTS)
		{
			if (MatchText(pCategory->GetComment(), szText, dwFlags))
				pFn(CGDBEditFindItem(pCategory, 2), pUser);
		}
		if (dwFlags & FIND_HELP_TEXT)
		{
			if (MatchText(pCategory->GetHelpText(), szText, dwFlags))
				pFn(CGDBEditFindItem(pCategory, 3), pUser);
		}
	}
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		CGDBEditRecord* pRecord = pCategory->m_aRecords[i];
		if (dwFlags & FIND_RECORDS)
		{
			if (MatchText(pRecord->GetName(), szText, dwFlags))
				pFn(CGDBEditFindItem(pRecord, 0), pUser);
			if (dwFlags & FIND_COMMENTS)
			{
				if (MatchText(pRecord->GetComment(), szText, dwFlags))
					pFn(CGDBEditFindItem(pRecord, 2), pUser);
			}
		}
		for (uint32 j = 0; j < pRecord->m_aAttributes.size(); ++j)
			pRecord->m_aAttributes[j]->Find(szText, dwFlags, pFn, pUser);
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!FindInCategory(pCategory->m_aCategories[i], szText, dwFlags, pFn, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::ChangeAttributeBuild(CGDBEditCategory* pCategory, CGDBEditSchema* pSchema, CGDBEditAttrib* pAttrib, int nOldBuild, int nNewBuild)
{
	if (pCategory->m_pSchema == pSchema)
	{
		for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
		{
			CGDBEditRecord* pRecord = pCategory->m_aRecords[i];
			CGDBEditAttrib* pFound = NULL;
			uint32 j;
			for (j = 0; j < pRecord->m_aAttributes.size(); ++j)
			{
				pFound = pRecord->m_aAttributes[j];
				if (LTStrIEquals(pFound->GetName(), pAttrib->GetName()) && pFound->m_nBuild == nOldBuild)
					break;
			}
			if (j != pRecord->m_aAttributes.size() && pFound)
			{
				pFound->m_nBuild = nNewBuild;
				theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED, pRecord);
			}
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		ChangeAttributeBuild(pCategory->m_aCategories[i], pSchema, pAttrib, nOldBuild, nNewBuild);
	return true;
}

bool CGDBEditMgr::MarkAttributeAsModified(CGDBEditAttrib* pAttrib)
{
#line 929
	LTASSERT(pAttrib, "CGDBEditMgr::MarkAttributeAsModified");
	if (!pAttrib)
		return false;
	CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
	if (!pRecord)
		return false;
	int nIndex = pRecord->FindAttribute(pAttrib);
	if (nIndex == -1)
		return false;
	if (nIndex != 0)
	{
		CGDBEditAttrib* pPrev = pRecord->m_aAttributes[nIndex - 1];
		if (pPrev)
		{
			const wchar_t* szName = pAttrib->GetName();
			if (LTStrIEquals(pPrev->GetName(), szName))
			{
				pAttrib->SetModified(true);
				pRecord->SetModified(true);
			}
		}
	}
	return true;
}

bool CGDBEditMgr::IsUniqueRecordName(CGDBEditCategory* pParent, const wchar_t* szName, CGDBEditRecord* pIgnore)
{
	CGDBEditCategory* pCategory = pParent;
	while (pCategory && !(pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM))
		pCategory = pCategory->m_pParent;
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (LTStrIEquals(pCategory->m_aRecords[i]->GetName(), szName) && pIgnore != pCategory->m_aRecords[i])
			return false;
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!(pCategory->m_aCategories[i]->m_dwFlags & CATEGORY_FLAG_SYSTEM) && !IsUniqueRecordNameInCategory(pCategory->m_aCategories[i], szName, NULL))
			return false;
	}
	return true;
}

void CGDBEditMgr::GetUniqueCategoryName(CGDBEditCategory* pParent, std::wstring& sName)
{
	CString sUnique(sName.c_str());
	int nIndex = 2;
	while (!IsUniqueCategoryName(pParent, sUnique))
		sUnique.Format(L"%s (%d)", sName.c_str(), nIndex++);
	sName = sUnique;
}

bool CGDBEditMgr::FindAll(const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser)
{
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
	{
		if (!FindInCategory(m_aCategories[i], szText, dwFlags, pFn, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::ChangeAttributeBuild(CGDBEditSchema* pSchema, CGDBEditAttrib* pAttrib, int nOldBuild, int nNewBuild)
{
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		ChangeAttributeBuild(m_aCategories[i], pSchema, pAttrib, nOldBuild, nNewBuild);
	return true;
}

void CGDBEditMgr::GetUniqueRecordName(CGDBEditCategory* pParent, std::wstring& sName, CGDBEditRecord* pIgnore)
{
	CString sUnique(sName.c_str());
	int nIndex = 2;
	while (!IsUniqueRecordName(pParent, sUnique, pIgnore))
		sUnique.Format(L"%s (%d)", sName.c_str(), nIndex++);
	sName = sUnique;
}

struct SStep
{
	GUID	m_ID;
	int		m_nValue;
};

bool CGDBEditMgr::FindSymmetricAttribute(CGDBEditRecord* pRecordFrom, CGDBEditAttrib* pAttribFrom, CGDBEditRecord* pRecordTo, CGDBEditAttrib** ppAttribTo)
{
#line 962
	LTASSERT(pRecordFrom, "CGDBEditMgr::FindSymmetricAttribute");
	LTASSERT(pAttribFrom, "CGDBEditMgr::FindSymmetricAttribute");
	LTASSERT(pRecordTo, "CGDBEditMgr::FindSymmetricAttribute");
	if (!pRecordFrom || !pAttribFrom || !pRecordTo)
		return false;

	std::vector<SStep> aSteps;
	CGDBEditAttrib* pAttrib = pAttribFrom;
	CGDBEditAttrib* pParent = pAttrib->m_pParentAttrib;
	while (pParent)
	{
		int idxValue = -1;
		int idxAttrib = pParent->FindChild(pAttrib, &idxValue);
#line 981
		LTASSERT(idxValue != -1, "CGDBEditMgr::FindSymmetricAttribute");
		LTASSERT(idxAttrib != -1, "CGDBEditMgr::FindSymmetricAttribute");
		if (idxAttrib == -1 || idxValue == -1)
			return false;
		SStep Step;
		Step.m_ID = pAttrib->GetID();
		Step.m_nValue = idxValue;
		aSteps.push_back(Step);
		pAttrib = pParent;
		pParent = pParent->m_pParentAttrib;
	}

	uint32 i;
	for (i = 0; i < pRecordTo->m_aAttributes.size(); ++i)
	{
		GUID ID = pAttrib->GetID();
		if (pRecordTo->m_aAttributes[i]->GetID() == ID)
		{
			pAttrib = pRecordTo->m_aAttributes[i];
			break;
		}
	}
	if (i == pRecordTo->m_aAttributes.size())
		return false;

	for (int j = aSteps.size() - 1; j >= 0; --j)
	{
		SStep& Step = aSteps[j];
		int nValue = Step.m_nValue;
		pAttrib = pAttrib->GetChildByID(nValue, Step.m_ID);
		if (!pAttrib)
			return false;
	}
	*ppAttribTo = pAttrib;
	return true;
}

bool CGDBEditMgr::AddNewAttribute(CGDBEditAttrib* pAttrib)
{
	CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
	if (!pRecord)
		return false;
	int nIndex = pRecord->FindAttribute(pAttrib);
	if (nIndex == -1)
		return false;
	if (nIndex < (int)pRecord->m_aAttributes.size() - 1)
	{
		CGDBEditAttrib* pNext = pRecord->m_aAttributes[nIndex + 1];
		if (LTStrIEquals(pNext->GetName(), pAttrib->GetName()))
		{
			CGDBEditValueArray* pNextValues = &pNext->GetValueArray();
			CGDBEditValueArray* pValues = &pAttrib->GetValueArray();
			pValues->m_aValues = pNextValues->m_aValues;
		}
	}
	return true;
}

bool CGDBEditMgr::UpdateSchemaRecords(CGDBEditCategory* pCategory, CGDBEditSchema* pSchema, bool bSave)
{
	if (pCategory->GetSchema() == pSchema)
	{
		CGDBEditRecord* pTemplate = pSchema->m_pTemplateRecord;
		for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
		{
			CGDBEditRecord* pRecord = pCategory->m_aRecords[i];
			for (int j = (int)pRecord->m_aAttributes.size() - 1; j >= 0; --j)
			{
				uint32 k;
				for (k = 0; k < pTemplate->m_aAttributes.size(); ++k)
				{
					if (pRecord->m_aAttributes[j]->IsSame(pTemplate->m_aAttributes[k]))
						break;
				}
				if (k == pTemplate->m_aAttributes.size())
				{
					CGDBEditType* pAttrib = pRecord->m_aAttributes[j];
					pRecord->m_aAttributes.erase(pRecord->m_aAttributes.begin() + j);
					pAttrib->Release();
				}
			}
			for (uint32 j = 0; j < pTemplate->m_aAttributes.size(); ++j)
			{
				if (pRecord->m_aAttributes.size() <= j || !pTemplate->m_aAttributes[j]->IsSame(pRecord->m_aAttributes[j]))
				{
					CGDBEditType* pType = pTemplate->m_aAttributes[j];
					if (pType)
					{
						CGDBEditType* pAttrib = pType->Clone(pRecord);
						if (pAttrib)
						{
							pRecord->m_aAttributes.insert(pRecord->m_aAttributes.begin() + j, pAttrib);
							AddNewAttribute(pAttrib);
						}
					}
				}
			}
			theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED, pRecord);
			if (bSave)
				theApp.m_GDBEditMgr.SaveRecord(pRecord, false);
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		UpdateSchemaRecords(pCategory->m_aCategories[i], pSchema, bSave);
	return true;
}

bool CGDBEditMgr::UpdateSchemaRecords(CGDBEditSchema* pSchema, bool bSave)
{
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		UpdateSchemaRecords(m_aCategories[i], pSchema, bSave);
	return true;
}

struct SFindCategory
{
	std::wstring		m_sFileName;
	CGDBEditCategory*	m_pCategory;
};

static bool FindCategoryByFileCallback(CGDBEditCategory* pCategory, void* pUser)
{
	SFindCategory* pFind = (SFindCategory*)pUser;
	if (LTStrIEquals(pFind->m_sFileName.c_str(), pCategory->GetFileName()))
	{
		pFind->m_pCategory = pCategory;
		return false;
	}
	return true;
}

CGDBEditCategory* CGDBEditMgr::FindCategoryByFile(const wchar_t* szFileName)
{
	SFindCategory Find;
	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	wchar_t szFile[1024];
	_wsplitpath(szFileName, szDrive, szDir, NULL, NULL);
	_wmakepath(szFile, szDrive, szDir, L"gdb", L"category");
	Find.m_sFileName = szFile;
	Find.m_pCategory = NULL;
	EnumerateCategories(FindCategoryByFileCallback, &Find);
	return Find.m_pCategory;
}

bool CGDBEditMgr::OnOpening1()
{
	return true;
}

bool CGDBEditMgr::OnOpening2()
{
	return true;
}
