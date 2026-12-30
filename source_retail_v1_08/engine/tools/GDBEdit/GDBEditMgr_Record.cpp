// The manager of the database: records. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "sys/win/mpstrconv.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditUndo.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"

bool CGDBEditMgr::RenameRecord(CGDBEditRecord* pRecord, const wchar_t* szName)
{
	std::wstring sOldName(pRecord->GetName());
	std::wstring sOldPath;
	GetRecordPath(pRecord, sOldPath);
	if (!pRecord->SetName(szName))
		return false;
	std::wstring sNewPath;
	GetRecordPath(pRecord, sNewPath);
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && pRecord->GetFileName()[0])
	{
		wchar_t szDrive[_MAX_DRIVE];
		wchar_t szDir[256];
		wchar_t szFile[256];
		wchar_t szExt[256];
		wchar_t szNewFile[260];
		_wsplitpath(pRecord->GetFileName(), szDrive, szDir, szFile, szExt);
		_wmakepath(szNewFile, szDrive, szDir, szName, szExt);
		const wchar_t* szOldFile = pRecord->GetFileName();
		::MoveFile(szOldFile, szNewFile);
		pRecord->m_sFileName = szNewFile;
	}
	SRenameRecord Rename(pRecord, sOldPath.c_str(), sNewPath.c_str());
	Notify(GDBEDIT_NOTIFY_RECORD_RENAMED, &Rename);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecordRename(pRecord, UNDO_RENAME, sOldName.c_str()));
	return true;
}

CGDBEditRecord* CGDBEditMgr::FindRecordByFile(const wchar_t* szFileName)
{
	CGDBEditCategory* pCategory = FindCategoryByFile(szFileName);
	if (!pCategory)
		return NULL;
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (LTStrIEquals(pCategory->m_aRecords[i]->GetFileName(), szFileName))
			return pCategory->m_aRecords[i];
	}
	return NULL;
}

bool CGDBEditMgr::RestoreRecord(CGDBEditRecord* pRecord)
{
	CGDBEditCategory* pParent = pRecord->m_pParent;
	if (pParent && pParent->GetSpecialID() && pRecord->m_pParent->m_aRecords.size() <= 1)
		RestoreCategory(pRecord->m_pParent);
	pRecord->AddRef();
	pRecord->m_pParent->AddRecord(pRecord);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecord(pRecord, UNDO_INSERT));
	Notify(GDBEDIT_NOTIFY_RECORD_ADDED, pRecord);
	return true;
}

CGDBEditRecord* CGDBEditMgr::LoadRecord(const wchar_t* szFileName, CGDBEditCategory* pParent)
{
	for (uint32 i = 0; i < pParent->m_aRecords.size(); ++i)
	{
		if (LTStrIEquals(pParent->m_aRecords[i]->GetFileName(), szFileName))
			return NULL;
	}
	CGDBEditRecord* pRecord = CGDBEditRecord::CreateFromFile(szFileName, pParent);
	if (!pRecord)
		return NULL;
	if (pRecord->m_pParent)
		pRecord->m_pParent->AddRecord(pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_ADDED, pRecord);
	return pRecord;
}

CGDBEditRecord* CGDBEditMgr::InsertRecord(CGDBEditCategory* pParent)
{
#line 85
	LTASSERT(pParent, "CGDBEditMgr::InsertRecord");
	CGDBEditRecord* pRecord = pParent->m_pSchema->CloneRecordFromTemplate();
	pRecord->SetParent(pParent, false);
	pRecord->SetModified(true);
	std::wstring sName(L"New Record");
	GetUniqueRecordName(pParent, sName, NULL);
	pRecord->SetName(sName.c_str());
	pParent->AddRecord(pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_ADDED, pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_CREATED, pRecord);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecord(pRecord, UNDO_INSERT));
	return pRecord;
}

bool CGDBEditMgr::DeleteRecord(CGDBEditRecord* pRecord, bool bAsk)
{
	if (theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING))
		bAsk = false;
	if (Notify(GDBEDIT_NOTIFY_RECORD_DELETING, pRecord) && bAsk == true && !g_UndoMgr.IsRestoring())
	{
		CString sText;
		sText.Format(L"The record '%s' contains dependencies.  Are you sure you want to delete this record?", pRecord->GetName());
		if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Record Dependencies", MB_YESNO | MB_ICONQUESTION) == IDNO)
			return false;
	}
	if (!pRecord->m_aChildren.empty())
	{
		if (bAsk)
		{
			CString sText;
			sText.Format(L"The record '%s' is referenced by the following records:\n\n", pRecord->GetName());
			CString sLine;
			for (uint32 i = 0; i < pRecord->m_aChildren.size(); ++i)
			{
				sLine.Format(L"%s\n", pRecord->m_aChildren[i]->GetName());
				sText += sLine;
			}
			sText += L"\nAre you sure you want to delete this record and disconnect the referenced records?";
			if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Record References", MB_YESNO | MB_ICONQUESTION) == IDNO)
				return false;
		}
		for (int i = (int)pRecord->m_aChildren.size() - 1; i >= 0; --i)
			pRecord->RemoveChild(pRecord->m_aChildren[i]);
		pRecord->m_aChildren.resize(0);
	}
	if (!(theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING)))
	{
		if (pRecord->GetFileName()[0] && ::GetFileAttributes(MPW2CT(pRecord->GetFileName())) != INVALID_FILE_ATTRIBUTES)
		{
			{
				SHFILEOPSTRUCT FileOp = { 0 };
				uint32 nLength = LTStrLen(pRecord->GetFileName()) + 2;
				wchar_t* szFrom = new wchar_t[nLength];
				LTStrCpy(szFrom, MPW2CT(pRecord->GetFileName()), nLength);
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
				bool bStillExists = (::GetFileAttributes(MPW2CT(pRecord->GetFileName())) != INVALID_FILE_ATTRIBUTES);
				if (bStillExists)
					return false;
			}
		}
	}
	if (pRecord->GetParent() && !pRecord->GetParent()->RemoveRecord(pRecord))
		return false;
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecord(pRecord, UNDO_DELETE));
	Notify(GDBEDIT_NOTIFY_RECORD_DELETED, pRecord);
	if (pRecord->GetParent() && pRecord->GetParent()->GetSpecialID() && pRecord->GetParent()->m_aRecords.empty())
		DeleteCategory(pRecord->GetParent(), true);
	if (!g_UndoMgr.IsRecording() || (theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING)))
		pRecord->Term();
	pRecord->Release();
	return true;
}

bool CGDBEditMgr::MoveRecordVirtual(CGDBEditCategory* pDest, CGDBEditRecord* pRecord, bool bNoCheckOut)
{
#line 412
	LTASSERT(pDest, "CGDBEditMgr::MoveRecordVirtual");
	LTASSERT(pRecord, "CGDBEditMgr::MoveRecordVirtual");
	if (!pDest || !pRecord)
		return false;
	CGDBEditCategory* pSrcParent = pRecord->m_pParent;
	CGDBEditCategory* pSystemSrc = theApp.m_GDBEditMgr.GetSystemCategory(pSrcParent);
	CGDBEditCategory* pSystemDest = theApp.m_GDBEditMgr.GetSystemCategory(pDest);
	if (pSystemSrc != pSystemDest)
	{
#line 421
		LTERROR("pSystemSrc != pSystemDest");
		return false;
	}
	CGDBEditCategory* pOldParent = pRecord->m_pParent;
	pRecord->AddRef();
	pOldParent->RemoveRecord(pRecord);
	pRecord->SetParent(pDest, bNoCheckOut);
	pDest->AddRecord(pRecord);
	pRecord->Release();
	SaveRecord(pRecord, bNoCheckOut);
	return true;
}

bool CGDBEditMgr::MoveRecordToCategory(CGDBEditCategory* pDest, CGDBEditRecord* pRecord, bool bNoCheckOut)
{
	CGDBEditCategory* pParent = pRecord->m_pParent;
	if (pDest == pParent)
		return false;
	if (!pDest)
		return false;
	if (pParent->m_pSchema != pDest->m_pSchema)
	{
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to move record: The destination category is of a different schema.", L"Move Record Failed", MB_ICONERROR);
		return false;
	}
	if (Notify(GDBEDIT_NOTIFY_RECORD_MOVING, pRecord) && !g_UndoMgr.IsRestoring())
	{
		CString sText;
		sText.Format(L"The record '%s' contains dependencies.  Are you sure you want to move this record?", pRecord->GetName());
		if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Record Dependencies", MB_YESNO | MB_ICONQUESTION) == IDNO)
			return false;
	}
	theApp.m_dwFlags |= OPTION_MOVING;
	CGDBEditCategory* pOldParent = pRecord->m_pParent;
	pOldParent->RemoveRecord(pRecord);
	std::wstring sName(pRecord->GetName());
	GetUniqueRecordName(pDest, sName, NULL);
	pRecord->SetName(sName.c_str());
	pRecord->SetParent(pDest, bNoCheckOut);
	pDest->AddRecord(pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_MOVED, pRecord);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecordMove(pRecord, UNDO_MOVE, pOldParent));
	theApp.m_dwFlags &= ~OPTION_MOVING;
	return true;
}

CGDBEditRecord* CGDBEditMgr::CopyRecord_Reference(CGDBEditCategory* pParent, CGDBEditRecord* pSource, bool bRename)
{
#line 492
	LTASSERT(pParent, "CGDBEditMgr::CopyRecord_Reference");
	LTASSERT(pSource, "CGDBEditMgr::CopyRecord_Reference");
	CGDBEditSchema* pSchema = pParent->m_pSchema;
	CGDBEditCategory* pSrc = pSource->m_pParent;
	if (pSchema != pSrc->m_pSchema)
		return NULL;
	CGDBEditRecord* pRecord = pSource->CreateReference();
	pRecord->SetParent(pParent, false);
	pRecord->m_pDocument = NULL;
	pRecord->SetComment(L"");
	std::wstring sName;
	if (bRename)
		sName = L"Reference of ";
	sName += pSource->GetName();
	GetUniqueRecordName(pParent, sName, NULL);
	pRecord->SetName(sName.c_str());
	pParent->AddRecord(pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_ADDED, pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_CREATED, pRecord);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecord(pRecord, UNDO_REFERENCE));
	return pRecord;
}

CGDBEditRecord* CGDBEditMgr::CopyRecord_Clone(CGDBEditCategory* pParent, CGDBEditRecord* pSource, bool bRename)
{
#line 526
	LTASSERT(pParent, "CGDBEditMgr::CopyRecord_Clone");
	LTASSERT(pSource, "CGDBEditMgr::CopyRecord_Clone");
	CGDBEditSchema* pSchema = pParent->m_pSchema;
	CGDBEditCategory* pSrc = pSource->m_pParent;
	if (pSchema != pSrc->m_pSchema)
		return NULL;
	CGDBEditRecord* pRecord = pSource->Clone();
	pRecord->SetParent(pParent, false);
	pRecord->m_pDocument = NULL;
	pRecord->SetComment(L"");
	std::wstring sName;
	if (bRename)
		sName = L"Clone of ";
	sName += pSource->GetName();
	GetUniqueRecordName(pParent, sName, NULL);
	pRecord->SetName(sName.c_str());
	pParent->AddRecord(pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_ADDED, pRecord);
	Notify(GDBEDIT_NOTIFY_RECORD_CREATED, pRecord);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecord(pRecord, UNDO_CLONE));
	return pRecord;
}

bool CGDBEditMgr::MoveRecord(CGDBEditCategory* pDest, CGDBEditRecord* pRecord, bool bNoCheckOut)
{
	if (pDest == pRecord->GetParent())
		return false;
	if (!pDest)
		return false;
	if (!pRecord->GetParent())
		return false;
	if (pRecord->GetParent()->GetSchema() != pDest->GetSchema())
	{
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to move record: The destination category is of a different schema.", L"Move Record Failed", MB_ICONERROR);
		return false;
	}
	if (Notify(GDBEDIT_NOTIFY_RECORD_MOVING, pRecord) && !g_UndoMgr.IsRestoring())
	{
		CString sText;
		sText.Format(L"The record '%s' contains dependencies.  Are you sure you want to move this record?", pRecord->GetName());
		if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Record Dependencies", MB_YESNO | MB_ICONQUESTION) == IDNO)
			return false;
	}
	CGDBEditCategory* pSrcParent = pRecord->m_pParent;
	CGDBEditCategory* pSystemSrc = theApp.m_GDBEditMgr.GetSystemCategory(pSrcParent);
	CGDBEditCategory* pSystemDest = theApp.m_GDBEditMgr.GetSystemCategory(pDest);
	if (pSystemSrc == pSystemDest)
	{
		bool bResult = MoveRecordVirtual(pDest, pRecord, bNoCheckOut);
		Notify(GDBEDIT_NOTIFY_RECORD_MOVED, pRecord);
		return bResult;
	}
	SaveCategory(pSystemDest, NULL);
	theApp.m_dwFlags |= OPTION_MOVING;
	if (!bNoCheckOut && (theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().AddCategoryTree(pSystemDest))
		{
			theApp.m_dwFlags &= ~OPTION_MOVING;
			return false;
		}
		if (!pRecord->IsUnderSourceControl())
			theApp.m_GDBEditMgr.GetSourceControl().Add(pRecord);
		if (!pRecord->CheckOut())
		{
			theApp.m_dwFlags &= ~OPTION_MOVING;
			return false;
		}
	}
	CGDBEditCategory* pOldParent = pRecord->m_pParent;
	pRecord->AddRef();
	pOldParent->RemoveRecord(pRecord);
	pRecord->SetParent(pSystemDest, bNoCheckOut);
	pSystemDest->AddRecord(pRecord);
	pRecord->Release();
	if (!bNoCheckOut && (theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().Move(pRecord, pSystemDest))
		{
			theApp.m_dwFlags &= ~OPTION_MOVING;
			pSystemDest->RemoveRecord(pRecord);
			pRecord->SetParent(pOldParent, false);
			pOldParent->AddRecord(pRecord);
			return false;
		}
	}
	std::wstring sName(pRecord->GetName());
	GetUniqueRecordName(pSystemDest, sName, pRecord);
	pRecord->SetName(sName.c_str());
	if (!(pDest->m_dwFlags & CATEGORY_FLAG_SYSTEM))
	{
		if (!MoveRecordVirtual(pDest, pRecord, bNoCheckOut))
		{
			pSystemDest->RemoveRecord(pRecord);
			pRecord->SetParent(pOldParent, bNoCheckOut);
			pOldParent->AddRecord(pRecord);
			return false;
		}
	}
	else
		SaveRecord(pRecord, bNoCheckOut);
	Notify(GDBEDIT_NOTIFY_RECORD_MOVED, pRecord);
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoRecordMove(pRecord, UNDO_MOVE, pOldParent));
	theApp.m_dwFlags &= ~OPTION_MOVING;
	return true;
}
