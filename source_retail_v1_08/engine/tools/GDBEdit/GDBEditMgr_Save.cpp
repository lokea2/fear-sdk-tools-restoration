// The manager of the database: saving. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditRecord.h"
#include "SaveProgressDlg.h"
#include "BaseFrame.h"
#include "ltstrutils.h"

bool CGDBEditMgr::SaveRecordTree(std::wstring sPath, CGDBEditRecord* pRecord, CSaveProgressDlg* pProgress, bool bForce)
{
	if (pProgress->Update())
		return false;
	bool bResult = pRecord->SaveToFile(sPath.c_str(), bForce);
	if (!bResult)
		return false;
	pProgress->m_nAttributes += pRecord->m_aAttributes.size();
	return true;
}

bool CGDBEditMgr::SaveSchema(CGDBEditSchema* pSchema)
{
#line 247
	LTASSERT(pSchema, "CGDBEditMgr::SaveSchema");
	if (!pSchema)
		return false;
	if (!pSchema->GetFileName()[0])
		return false;
	const wchar_t* szFileName = pSchema->GetFileName();
	if (!pSchema->SaveToFile(szFileName, true))
		return false;
	return true;
}

bool CGDBEditMgr::SaveCategoryTree(std::wstring sPath, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, bool bForce)
{
	std::wstring sSeparator;
	if (wcsrchr(sPath.c_str(), L'\\'))
		sSeparator = L"\\";
	else
		sSeparator = L"/";
	bool bOK = true;
	if (!pCategory->SaveToFile(sPath.c_str()))
		bOK = false;
	++pProgress->m_nCategories;
	std::wstring sName(pCategory->GetName());
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (!SaveRecordTree(sPath + sName + sSeparator, pCategory->m_aRecords[i], pProgress, false))
			bOK = false;
		++pProgress->m_nRecords;
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!SaveCategoryTree(sPath + sName + sSeparator, pCategory->m_aCategories[i], pProgress, false))
			bOK = false;
	}
	return bOK;
}

void CGDBEditMgr::CountCategoryTree(CGDBEditCategory* pCategory, uint32& nCategories, uint32& nRecords, uint32& nAttributes)
{
	++nCategories;
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		++nRecords;
		for (uint32 j = 0; j < pCategory->m_aRecords[i]->m_aAttributes.size(); ++j)
			++nAttributes;
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
		CountCategoryTree(pCategory->m_aCategories[i], nCategories, nRecords, nAttributes);
}

bool CGDBEditMgr::Save(const wchar_t* szFileName, bool bForce)
{
	CSaveProgressDlg Progress(AfxGetMainWnd());
	uint32 nSchemas = 0;
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (bForce || (m_aSchemas[i]->m_dwFlags & 1))
			++nSchemas;
	}
	uint32 nCategories = 0;
	uint32 nRecords = 0;
	uint32 nAttributes = 0;
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		CountCategoryTree(m_aCategories[i], nCategories, nRecords, nAttributes);
	Progress.m_nNumSchemas = nSchemas;
	Progress.m_nNumCategories = nCategories;
	Progress.m_nNumRecords = nRecords;
	Progress.m_nNumAttributes = nAttributes;
	Progress.m_nTotal = nSchemas + nCategories + nRecords + nAttributes;
	Progress.m_Dlg.Show(L"Save Database", L"Initializing...", AfxGetMainWnd());
	Progress.Update();
	if (szFileName)
	{
		m_sFileName = szFileName;
		m_sDirectory = szFileName;
		std::wstring::size_type nPos = m_sDirectory.find_last_of(L'\\');
		if (nPos == std::wstring::npos)
			nPos = m_sDirectory.find_last_of(L'/');
		if (nPos != std::wstring::npos)
			m_sDirectory.erase(nPos + 1);
	}
	Notify(GDBEDIT_NOTIFY_SAVING, NULL);
	bool bOK = true;
	Progress.m_Dlg.m_Status.SetWindowText(L"Saving Schema Files...");
	if (Progress.Update())
		return false;
	Notify(GDBEDIT_NOTIFY_SAVING_SCHEMAS, NULL);
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		const wchar_t* szSchemaFile = m_aSchemas[i]->GetFileName();
		if (m_aSchemas[i]->SaveToFile(szSchemaFile, bForce))
		{
			++Progress.m_nSchemas;
			if (Progress.Update())
				return false;
		}
	}
	Notify(GDBEDIT_NOTIFY_SAVED_SCHEMAS, NULL);
	Progress.m_Dlg.m_Status.SetWindowText(L"Saving Category and Record Files...");
	if (Progress.Update())
		return false;
	Notify(GDBEDIT_NOTIFY_SAVING_CATEGORIES, NULL);
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
	{
		if (!SaveCategoryTree(m_sDirectory, m_aCategories[i], &Progress, bForce))
			bOK = false;
	}
	if (!bOK)
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"The database failed to save.  There were 1 or more errors encountered.", L"Save Failed", MB_ICONERROR);
	Progress.m_Dlg.m_Status.SetWindowText(L"Done.");
	Progress.Update();
	Notify(GDBEDIT_NOTIFY_SAVED_CATEGORIES, NULL);
	Notify(GDBEDIT_NOTIFY_SAVE_DONE, NULL);
	Notify(GDBEDIT_NOTIFY_SAVED, NULL);
	return bOK;
}

bool CGDBEditMgr::SaveCategory(CGDBEditCategory* pCategory, std::wstring* pPath)
{
#line 201
	LTASSERT(pCategory, "CGDBEditMgr::SaveCategory");
	if (!pCategory)
		return false;
	if (!m_sDirectory[0])
		return false;
	TCategoryList aCategories;
	CGDBEditCategory* pCurrent = pCategory;
	do
	{
		aCategories.push_back(pCurrent);
		pCurrent = pCurrent->m_pParent;
	} while (pCurrent);
	std::wstring sSeparator;
	if (wcsrchr(m_sDirectory.c_str(), L'\\'))
		sSeparator = L"\\";
	else
		sSeparator = L"/";
	std::wstring sPath(m_sDirectory);
	for (int i = (int)aCategories.size() - 1; i >= 0; --i)
	{
		CGDBEditCategory* pCurrent = aCategories[i];
		if (pCurrent->m_dwFlags & CATEGORY_FLAG_SYSTEM)
		{
			if (!pCurrent->SaveToFile(sPath.c_str()))
				return false;
			std::wstring sName(aCategories[i]->GetName());
			sPath = sPath + sName + sSeparator;
		}
	}
	if (pPath)
		*pPath = sPath;
	return true;
}

bool CGDBEditMgr::SaveRecord(CGDBEditRecord* pRecord, bool bNoCheckOut)
{
#line 179
	LTASSERT(pRecord, "CGDBEditMgr::SaveRecord");
	if (!pRecord)
		return false;
	if (!m_sDirectory[0])
		return false;
	std::wstring sPath;
	CGDBEditCategory* pCategory = pRecord->m_pParent;
	if (!SaveCategory(pCategory, &sPath))
		return false;
	bool bResult = pRecord->SaveToFile(sPath.c_str(), !bNoCheckOut);
	if (!bResult)
		return false;
	return true;
}

CGDBEditSchema* CGDBEditMgr::LoadSchema(const wchar_t* szFileName)
{
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (LTStrIEquals(m_aSchemas[i]->GetFileName(), szFileName))
			return NULL;
	}
	CGDBEditSchema* pSchema = CGDBEditSchema::CreateFromFile(szFileName, NULL);
	if (!pSchema)
		return NULL;
	m_aSchemas.push_back(pSchema);
	return pSchema;
}
