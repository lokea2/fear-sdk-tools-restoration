// The manager of the database: categories that exist only in the database. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditUndo.h"
#include "GDBEdit.h"
#include "ltstrutils.h"

// Calls a function for each part of a path (our name)
static void EnumeratePath(const wchar_t* szPath, wchar_t cSeparator, bool (*pFn)(const wchar_t* szPart, void* pUser), void* pUser)
{
	uint32 nPos = 0;
	std::wstring sPart;
	while (szPath[nPos])
	{
		const wchar_t* szEnd = wcschr(&szPath[nPos], cSeparator);
		if (szEnd)
		{
			uint32 nLength = szEnd - &szPath[nPos];
			sPart.assign(&szPath[nPos], nLength);
			nPos += nLength + 1;
		}
		else
		{
			sPart = &szPath[nPos];
			nPos += sPart.length();
		}
		if (!pFn(sPart.c_str(), pUser))
			return;
	}
}

CGDBEditCategory* CGDBEditMgr::GetSystemCategory(CGDBEditCategory* pCategory)
{
	while (pCategory)
	{
		if (pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM)
			return pCategory;
		pCategory = pCategory->m_pParent;
	}
	return NULL;
}

CGDBEditCategory* CGDBEditMgr::CreateVirtualRelativeCategory(CGDBEditCategory* pParent, const wchar_t* szName)
{
#line 66
	LTASSERT(pParent, "CGDBEditMgr::CreateVirtualRelativeCategory");
	if (!pParent)
		return NULL;
	std::wstring sName(szName);
	GetUniqueCategoryName(pParent, sName);
	CGDBEditCategory* pCategory = new CGDBEditCategory(sName.c_str(), pParent->GetHelpText(), pParent->GetComment(), pParent, pParent->GetSchema(), false);
	if (!pCategory)
		return NULL;
	pCategory->AddRef();
	pParent->AddCategory(pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED, pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_CREATED, pCategory);
	return pCategory;
}

bool CGDBEditMgr::GetVirtualRelativeCategoryOffset(CGDBEditRecord* pRecord, std::wstring& sPath)
{
#line 155
	LTASSERT(pRecord, "CGDBEditMgr::GetVirtualRelativeCategoryOffset");
	if (!pRecord)
		return false;
	sPath.resize(0);
	TCategoryList aCategories;
	CGDBEditCategory* pCategory = pRecord->m_pParent;
	while (pCategory)
	{
		if (pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM)
			break;
		aCategories.push_back(pCategory);
		pCategory = pCategory->m_pParent;
	}
	for (int i = (int)aCategories.size() - 1; i >= 0; --i)
	{
		sPath += aCategories[i]->GetName();
		if (i)
			sPath += L"/";
	}
	return true;
}

bool CGDBEditMgr::DeleteVirtualRelativeCategory(CGDBEditCategory* pCategory, bool bAsk)
{
#line 203
	LTASSERT(pCategory, "CGDBEditMgr::DeleteVirtualRelativeCategory");
	if (!pCategory)
		return false;
	Notify(GDBEDIT_NOTIFY_CATEGORY_DELETING, pCategory);
	if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().CanCategoryBeCheckedOut(pCategory) || !theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(pCategory))
			return false;
	}
	CGDBEditCategory* pParent = pCategory->m_pParent;
	TCategoryList aCategories;
	CGDBEditRecord::TRecordList aRecords;
	for (int i = (int)pCategory->m_aRecords.size() - 1; i >= 0; --i)
	{
		aRecords.push_back(pCategory->m_aRecords[i]);
		MoveRecord(pParent, pCategory->m_aRecords[i], false);
	}
	for (int i = (int)pCategory->m_aCategories.size() - 1; i >= 0; --i)
	{
		aCategories.push_back(pCategory->m_aCategories[i]);
		MoveCategory(pParent, pCategory->m_aCategories[i]);
	}
	if (!pParent->RemoveCategory(pCategory))
		return false;
	for (uint32 i = 0; i < aRecords.size(); ++i)
		SaveRecord(aRecords[i], false);
	for (uint32 i = 0; i < aCategories.size(); ++i)
		SaveChildRecordsAsModified(aCategories[i]);
	Notify(GDBEDIT_NOTIFY_CATEGORY_DELETED, pCategory);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategory(pCategory, UNDO_DELETE));
	if (!pCategory->GetSpecialID())
		pCategory->Release();
	return true;
}

static bool AddPathPart(const wchar_t* szPart, void* pUser)
{
	((std::vector<std::wstring>*)pUser)->push_back(szPart);
	return true;
}

CGDBEditCategory* CGDBEditMgr::GetVirtualRelativeCategory(CGDBEditCategory* pParent, const wchar_t* szPath)
{
#line 104
	LTASSERT(pParent, "CGDBEditMgr::GetVirtualRelativeCategory");
	if (!pParent)
		return NULL;
	if (!pParent->TestFlag(CATEGORY_FLAG_SYSTEM))
	{
#line 111
		LTASSERT(pParent->TestFlag(CATEGORY_FLAG_SYSTEM), "CGDBEditMgr::GetVirtualRelativeCategory");
		return NULL;
	}
	CString sPath(szPath);
	sPath.Replace(L'\\', L'/');
	std::vector<std::wstring> aParts;
	EnumeratePath(sPath, L'/', AddPathPart, &aParts);
	CGDBEditCategory* pVirtualRelativeCategory = pParent;
	for (uint32 i = 0; i < aParts.size(); ++i)
	{
		uint32 nNumCategories = pVirtualRelativeCategory->m_aCategories.size();
		uint32 j;
		for (j = 0; j < nNumCategories; ++j)
		{
			if (LTStrIEquals(pVirtualRelativeCategory->m_aCategories[j]->GetName(), aParts[i].c_str()) && !pVirtualRelativeCategory->m_aCategories[j]->TestFlag(CATEGORY_FLAG_SYSTEM))
			{
				pVirtualRelativeCategory = pVirtualRelativeCategory->m_aCategories[j];
				break;
			}
		}
		if (j == nNumCategories)
		{
			pVirtualRelativeCategory = CreateVirtualRelativeCategory(pVirtualRelativeCategory, aParts[i].c_str());
			if (!pVirtualRelativeCategory)
			{
#line 143
				LTASSERT(pVirtualRelativeCategory, "CGDBEditMgr::GetVirtualRelativeCategory");
				return pParent;
			}
		}
	}
	return pVirtualRelativeCategory;
}
