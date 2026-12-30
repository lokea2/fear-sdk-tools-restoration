// The manager of the database: files that other programs have changed. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditRecord.h"
#include "GDBEditDoc.h"
#include "GDBEdit.h"
#include "ExternalModificationDlg.h"
#include "ExternalDeletionDlg.h"
#include "ltstrutils.h"
#include "resourceextensions.h"

static int AskReload(const wchar_t* szFileName)
{
	CExternalModificationDlg Dlg;
	return Dlg.DoModal(szFileName);
}

static int AskDelete(const wchar_t* szFileName)
{
	CExternalDeletionDlg Dlg;
	return Dlg.DoModal(szFileName);
}

bool CGDBEditMgr::RefreshRecord(CGDBEditRecord* pRecord)
{
	if (!pRecord->GetFileName()[0])
		return true;
	if (::GetFileAttributes(pRecord->GetFileName()) == INVALID_FILE_ATTRIBUTES)
	{
		if (!(theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pRecord) || (pRecord->m_dwFlags & 1)) || AskDelete(pRecord->GetFileName()) == IDYES)
			DeleteRecord(pRecord, false);
		else
		{
			const wchar_t* szFile = pRecord->GetFileName();
			pRecord->SaveToFile(szFile, true);
		}
		return true;
	}
	if (pRecord->IsFileChanged())
	{
		if (theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pRecord) || (pRecord->m_dwFlags & 1))
		{
			if (AskReload(pRecord->GetFileName()) == IDYES)
			{
				pRecord->LoadFromFile();
				if (pRecord->m_pDocument)
					pRecord->m_pDocument->UpdateAllViews(NULL, 4, NULL);
			}
			else
				pRecord->GetFileTime(&pRecord->m_nFileTime);
		}
		else
		{
			pRecord->LoadFromFile();
			if (pRecord->m_pDocument)
				pRecord->m_pDocument->UpdateAllViews(NULL, 4, NULL);
		}
	}
	return true;
}

bool CGDBEditMgr::RefreshCategory(CGDBEditCategory* pCategory, const wchar_t* szUnused)
{
	if (pCategory->GetFileName()[0])
	{
		bool bMissing = ::GetFileAttributes(pCategory->GetFileName()) == INVALID_FILE_ATTRIBUTES;
		if (bMissing)
		{
			if (!theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pCategory) || AskDelete(pCategory->GetFileName()) == IDYES)
				DeleteCategory(pCategory, false);
			else
			{
				const wchar_t* szFile = pCategory->GetFileName();
				pCategory->SaveToFile(szFile);
			}
			return true;
		}
		if (pCategory->IsFileChanged())
		{
			if (theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pCategory))
			{
				if (AskReload(pCategory->GetFileName()) == IDYES)
					pCategory->LoadFromFile();
				else
					pCategory->GetFileTime(&pCategory->m_nFileTime);
			}
			else
				pCategory->LoadFromFile();
		}
	}
	for (int i = (int)pCategory->m_aRecords.size() - 1; i >= 0; --i)
		RefreshRecord(pCategory->m_aRecords[i]);
	wchar_t szExtension[] = L"record";
	wchar_t szDir[256];
	_wsplitpath(pCategory->GetFileName(), NULL, szDir, NULL, NULL);
	CString sPath(szDir);
	CFileFind Find;
	BOOL bFound = Find.FindFile(sPath + L"*.*");
	while (bFound)
	{
		bFound = Find.FindNextFile();
		if (!Find.IsDirectory())
		{
			CString sFile = Find.GetFilePath();
			if (CResExtUtil::IsFileOfType((const wchar_t*)sFile, (const wchar_t*)szExtension))
			{
				bool bNew = !FindRecordByFile(sFile);
				if (bNew)
				{
					CGDBEditRecord* pRecord = LoadRecord(sFile, pCategory);
					if (!pRecord)
						continue;
				}
			}
		}
	}
	Find.Close();
	return true;
}

bool CGDBEditMgr::NotifyRecordsRefreshed(CGDBEditCategory* pCategory)
{
	for (int i = (int)pCategory->m_aRecords.size() - 1; i >= 0; --i)
		Notify(GDBEDIT_NOTIFY_RECORD_REFRESHED, pCategory->m_aRecords[i]);
	for (int i = (int)pCategory->m_aCategories.size() - 1; i >= 0; --i)
		NotifyRecordsRefreshed(pCategory->m_aCategories[i]);
	return true;
}

bool CGDBEditMgr::Refresh()
{
	theApp.m_dwFlags |= OPTION_REFRESHING;
	for (int i = (int)m_aSchemas.size() - 1; i >= 0; --i)
	{
		bool bMissing = ::GetFileAttributes(m_aSchemas[i]->GetFileName()) == INVALID_FILE_ATTRIBUTES;
		if (bMissing)
			m_aSchemas[i]->m_dwFlags |= 2;
		else if (m_aSchemas[i]->IsFileChanged())
		{
			if (theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(m_aSchemas[i]) || (m_aSchemas[i]->m_dwFlags & 1))
			{
				if (AskReload(m_aSchemas[i]->GetFileName()) == IDYES)
					m_aSchemas[i]->Reload();
				else
				{
					CGDBEditSchema* pSchema = m_aSchemas[i];
					pSchema->GetFileTime(&pSchema->m_nFileTime);
				}
			}
			else
				m_aSchemas[i]->Reload();
		}
	}
	for (int i = (int)m_aCategories.size() - 1; i >= 0; --i)
		RefreshCategory(m_aCategories[i], L"");
	Notify(GDBEDIT_NOTIFY_REFRESHING, NULL);
	LoadSchemas(m_sDirectory.c_str());
	Notify(GDBEDIT_NOTIFY_LOADING_CATEGORIES, NULL);
	LoadCategories(m_sDirectory.c_str(), NULL);
	Notify(GDBEDIT_NOTIFY_LOADED_CATEGORIES, NULL);
	Notify(GDBEDIT_NOTIFY_LOADING_RECORDS, NULL);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		LoadRecords(m_aCategories[i]);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		ConnectHierarchalData(m_aCategories[i]);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		NotifyRecordsRefreshed(m_aCategories[i]);
	Notify(GDBEDIT_NOTIFY_LOADED_RECORDS, NULL);
	Notify(GDBEDIT_NOTIFY_REFRESHED, NULL);
	theApp.m_dwFlags &= ~OPTION_REFRESHING;
	return true;
}
