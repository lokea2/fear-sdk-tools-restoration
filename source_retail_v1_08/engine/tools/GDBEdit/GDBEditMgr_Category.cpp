// The manager of the database: categories. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "sys/win/mpstrconv.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditUndo.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"

bool CGDBEditMgr::MarkChildRecordsAsModified(CGDBEditCategory* pCategory)
{
#line 292
	LTASSERT(pCategory, "CGDBEditMgr::MarkChildRecordsAsModified");
	if (!pCategory)
		return false;
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
		pCategory->m_aRecords[i]->SetModified(true);
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		MarkChildRecordsAsModified(pCategory->m_aCategories[i]);
	return true;
}

bool CGDBEditMgr::SaveChildRecordsAsModified(CGDBEditCategory* pCategory)
{
#line 312
	LTASSERT(pCategory, "CGDBEditMgr::SaveChildRecordsAsModified");
	if (!pCategory)
		return false;
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
		SaveRecord(pCategory->m_aRecords[i], false);
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		SaveChildRecordsAsModified(pCategory->m_aCategories[i]);
	return true;
}

CGDBEditCategory* CGDBEditMgr::GetCategoryForRecord(CGDBEditRecord* pRecord)
{
#line 409
	LTASSERT(pRecord, "CGDBEditMgr::GetCategoryForRecord");
	if (!pRecord)
		return NULL;
	if (!pRecord->GetFileName() || !pRecord->GetFileName()[0])
		return pRecord->m_pParent;
	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	wchar_t szFile[1024];
	_wsplitpath(pRecord->GetFileName(), szDrive, szDir, NULL, NULL);
	_wmakepath(szFile, szDrive, szDir, L"gdb", L".category");
	return FindCategoryByFile(szFile);
}

bool CGDBEditMgr::DeleteCategory(CGDBEditCategory* pCategory, bool bAsk)
{
	if (theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING))
		bAsk = false;
	else
	{
		if (!(pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM))
		{
			theApp.m_dwFlags |= OPTION_MOVING;
			bool bResult = DeleteVirtualRelativeCategory(pCategory, bAsk);
			theApp.m_dwFlags &= ~OPTION_MOVING;
			return bResult;
		}
		if (bAsk)
		{
			CString sText;
			sText.LoadString(140);
			if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Delete System Category", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDNO)
				return false;
		}
	}
	Notify(GDBEDIT_NOTIFY_CATEGORY_DELETING, pCategory);
	if (!(theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING)))
	{
		if (pCategory->GetFileName()[0] && ::GetFileAttributes(MPW2CT(pCategory->GetFileName())) != INVALID_FILE_ATTRIBUTES)
		{
			{
				SHFILEOPSTRUCT FileOp = { 0 };
				uint32 nLength = LTStrLen(pCategory->GetFileName()) + 2;
				wchar_t* szFrom = new wchar_t[nLength];
				LTStrCpy(szFrom, MPW2CT(pCategory->GetFileName()), nLength);
				szFrom[nLength - 1] = 0;
				FileOp.hwnd = AfxGetMainWnd()->GetSafeHwnd();
				FileOp.wFunc = FO_DELETE;
				FileOp.pFrom = szFrom;
				FileOp.fFlags = FOF_ALLOWUNDO;
				if (::SHFileOperation(&FileOp) != 0)
				{
					delete[] szFrom;
					return false;
				}
				delete[] szFrom;
				bool bStillExists = (::GetFileAttributes(MPW2CT(pCategory->GetFileName())) != INVALID_FILE_ATTRIBUTES);
				if (bStillExists)
					return false;
			}
		}
	}
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
		DeleteRecord(pCategory->m_aRecords[i], bAsk);
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		DeleteCategory(pCategory->m_aCategories[i], bAsk);
	if (pCategory->m_pParent)
	{
		if (!pCategory->m_pParent->RemoveCategory(pCategory))
			return false;
	}
	else
	{
		TCategoryList::iterator it = std::find(m_aCategories.begin(), m_aCategories.end(), pCategory);
		if (it != m_aCategories.end())
			m_aCategories.erase(it);
	}
	Notify(GDBEDIT_NOTIFY_CATEGORY_DELETED, pCategory);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategory(pCategory, UNDO_DELETE));
	pCategory->GetSpecialID();
	if (!pCategory->GetSpecialID())
		pCategory->Release();
	return true;
}

bool CGDBEditMgr::RenameCategory(CGDBEditCategory* pCategory, const wchar_t* szName)
{
	std::wstring sOldName(pCategory->GetName());
	if (!(pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM))
	{
		if (!LTStrIEquals(sOldName.c_str(), szName) && (!pCategory->m_aCategories.empty() || !pCategory->m_aRecords.empty()))
		{
			CString sText;
			sText = L"In order to rename this virtual category all child records must be modified.\n\nDo you wish to continue with this rename operation?";
			if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Virtual Category Rename", MB_YESNO | MB_ICONQUESTION) == IDNO)
				return false;
			if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
			{
				if (!theApp.m_GDBEditMgr.GetSourceControl().CanCategoryBeCheckedOut(pCategory) || !theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(pCategory))
					return false;
			}
			MarkChildRecordsAsModified(pCategory);
		}
	}
	pCategory->m_sName = szName;
	SRenameCategory Rename(pCategory, sOldName.c_str(), szName);
	Notify(GDBEDIT_NOTIFY_CATEGORY_RENAMED, &Rename);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategoryRename(pCategory, UNDO_RENAME, sOldName.c_str()));
	return true;
}

bool CGDBEditMgr::RestoreCategory(CGDBEditCategory* pCategory)
{
	if (!pCategory->GetSpecialID())
		pCategory->AddRef();
	pCategory->GetSpecialID();
	if (pCategory->m_pParent)
		pCategory->m_pParent->AddCategory(pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED, pCategory);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategory(pCategory, UNDO_INSERT));
	return true;
}

CGDBEditCategory* CGDBEditMgr::LoadCategory(const wchar_t* szFileName, CGDBEditCategory* pParent)
{
	CGDBEditCategory* pCategory = CGDBEditCategory::CreateFromFile(szFileName, pParent);
	if (!pCategory)
		return NULL;
	if (pParent)
	{
		for (uint32 i = 0; i < pParent->m_aCategories.size(); ++i)
		{
			if (LTStrIEquals(pParent->m_aCategories[i]->GetName(), pCategory->GetName()))
			{
				pCategory->Release();
				return pParent->m_aCategories[i];
			}
		}
		pParent->AddCategory(pCategory);
	}
	else
	{
		for (uint32 i = 0; i < m_aCategories.size(); ++i)
		{
			if (LTStrIEquals(m_aCategories[i]->GetName(), pCategory->GetName()))
			{
				pCategory->Release();
				return m_aCategories[i];
			}
		}
		m_aCategories.push_back(pCategory);
	}
	Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED, pCategory);
	return pCategory;
}

CGDBEditCategory* CGDBEditMgr::InsertCategory(CGDBEditCategory* pParent, CGDBEditSchema* pSchema)
{
	std::wstring sName(L"New Category");
	GetUniqueCategoryName(pParent, sName);
	CGDBEditCategory* pCategory = new CGDBEditCategory(sName.c_str(), L"", L"", pParent, pSchema, false);
	pCategory->AddRef();
	pCategory->m_dwFlags |= CATEGORY_FLAG_SYSTEM;
	if (pParent)
		pParent->AddCategory(pCategory);
	else
		m_aCategories.push_back(pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED, pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_CREATED, pCategory);
	return pCategory;
}

bool CGDBEditMgr::MoveCategory(CGDBEditCategory* pDest, CGDBEditCategory* pCategory)
{
	if (pDest == pCategory || !pDest || !pCategory)
		return false;
	Notify(GDBEDIT_NOTIFY_CATEGORY_MOVING, pCategory);
	CGDBEditCategory* pOldParent = pCategory->m_pParent;
	if (pCategory->m_pParent)
		pCategory->m_pParent->RemoveCategory(pCategory);
	std::wstring sName(pCategory->GetName());
	GetUniqueCategoryName(pDest, sName);
	pCategory->m_sName = sName.c_str();
	pCategory->m_pParent = pDest;
	pDest->AddCategory(pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_MOVED, pCategory);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategoryMove(pCategory, UNDO_MOVE, pOldParent));
	return true;
}

CGDBEditCategory* CGDBEditMgr::CopyCategory_Clone(CGDBEditCategory* pParent, CGDBEditCategory* pSource, bool bRename)
{
#line 332
	LTASSERT(pParent, "CGDBEditMgr::CopyCategory_Clone");
	LTASSERT(pSource, "CGDBEditMgr::CopyCategory_Clone");
	CGDBEditCategory* pCategory = pSource->Clone();
	pCategory->m_pParent = pParent;
	pCategory->SetComment(L"");
	std::wstring sName;
	if (bRename)
		sName = L"Clone of ";
	sName += pSource->GetName();
	GetUniqueCategoryName(pParent, sName);
	pCategory->m_sName = sName.c_str();
	for (uint32 i = 0; i < pSource->m_aCategories.size(); ++i)
		CopyCategory_Clone(pCategory, pSource->m_aCategories[i], false);
	pParent->AddCategory(pCategory);
	for (uint32 i = 0; i < pSource->m_aRecords.size(); ++i)
		CopyRecord_Clone(pCategory, pSource->m_aRecords[i], false);
	Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED, pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_CREATED, pCategory);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategory(pCategory, UNDO_CLONE));
	return pCategory;
}

CGDBEditCategory* CGDBEditMgr::CopyCategory_Reference(CGDBEditCategory* pParent, CGDBEditCategory* pSource, bool bRename)
{
#line 371
	LTASSERT(pParent, "CGDBEditMgr::CopyRecord_Reference");
	LTASSERT(pSource, "CGDBEditMgr::CopyRecord_Reference");
	CGDBEditCategory* pCategory = pSource->Clone();
	pCategory->m_pParent = pParent;
	pCategory->SetComment(L"");
	std::wstring sName;
	if (bRename)
		sName = L"Reference of ";
	sName += pSource->GetName();
	GetUniqueRecordName(pParent, sName, NULL);
	pCategory->m_sName = sName.c_str();
	for (uint32 i = 0; i < pSource->m_aCategories.size(); ++i)
		CopyCategory_Reference(pCategory, pSource->m_aCategories[i], false);
	pParent->AddCategory(pCategory);
	for (uint32 i = 0; i < pSource->m_aRecords.size(); ++i)
		CopyRecord_Reference(pCategory, pSource->m_aRecords[i], false);
	Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED, pCategory);
	Notify(GDBEDIT_NOTIFY_CATEGORY_CREATED, pCategory);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoCategory(pCategory, UNDO_REFERENCE));
	return pCategory;
}

