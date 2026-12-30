#include "stdafx.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "SharedSourceControlMgr.h"
#include "StringEditWizards.h"
#include "MFCUtil.h"

// Factory name reconstructed.
static IStringEditExporter* CreateCoreExporter()
{
	return new CStringEditExportCore;
}

struct SRegisterCoreExporter
{
	SRegisterCoreExporter()
	{
		CStringEditExportMgr::RegisterExporter(
			L"Strdb00s\0", L"StringEdit Source Files (*.Strdb00s)|*.Strdb00s|", CreateCoreExporter);
	}
};

static SRegisterCoreExporter g_RegisterCoreExporter;

bool CStringEditExportCore::ExportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode, bool bAll)
{
#line 44
	LTASSERT(pDoc, "CStringEditExportCore::ExportFile");
	LTASSERT(szFile, "CStringEditExportCore::ExportFile");
	if(!pDoc || !szFile)
		return false;

	wchar_t szDrive[4];
	wchar_t szDir[1024];
	wchar_t szName[256];
	wchar_t szDirectory[1024];
	_wsplitpath(szFile, szDrive, szDir, szName, NULL);
	_wmakepath(szDirectory, szDrive, szDir, NULL, NULL);
	std::wstring sDirectory(szDirectory);

	CExportStringEditPage1 Page(this);
	CImportStringEditWizard Wizard(139, AfxGetMainWnd());
	Wizard.AddPage(&Page);
	if(eMode == eTransferInteractive)
	{
		if(Wizard.DoModal(pDoc) == IDCANCEL)
			return false;

		theApp.PumpMessages();
		m_Columns.insert(m_Columns.end(), Page.GetSelection().begin(), Page.GetSelection().end());
	}
	else
	{
		m_Columns.insert(m_Columns.end(), pDoc->m_Columns.size(), true);
	}

	CWaitCursor Wait;

	CUnicodeFileParse_ReadWrite Original;
	Original.Import(szFile);

	CUnicodeFileParse_ReadWrite Parser;
	Parser.Import(szFile);
	Parser.WriteString(L"General", L"Name", pDoc->m_sName.c_str());
	Parser.WriteString(L"General", L"Database", pDoc->m_sGUID.c_str());

	for(uint32 nLanguage = 0; nLanguage < pDoc->m_Languages.size(); ++nLanguage)
		Parser.WriteString(L"Languages", pDoc->m_Languages[nLanguage].m_sName.c_str(), pDoc->m_Languages[nLanguage].m_wszCode);

	CUnicodeFileParse_ReadWrite* pFiles = new CUnicodeFileParse_ReadWrite[pDoc->m_Columns.size()];
	if(!pFiles)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 134, 133, pDoc->m_Columns.size());
		return false;
	}

	bool bResult = true;
	for(uint32 nColumn = 0; nColumn < pDoc->m_Columns.size(); ++nColumn)
	{
		if(!pDoc->m_Columns[nColumn].m_bCompile)
			continue;
		if(!bAll && !pDoc->m_Columns[nColumn].m_bModified)
			continue;
		if(!m_Columns[nColumn])
			continue;

		CUnicodeFileParse_ReadWrite::SKey Key(L"", L"");

		Parser.WriteString(L"External Files", pDoc->m_Columns[nColumn].m_sName.c_str(), pDoc->m_Columns[nColumn].m_sFile.c_str());

		CUnicodeFileParse_ReadWrite::TSectionList::iterator itSection = pFiles[nColumn].m_Sections.insert(pFiles[nColumn].m_Sections.end(), CUnicodeFileParse_ReadWrite::SSection(L"Data"));
		itSection->m_Keys.insert(itSection->m_Keys.begin(), pDoc->m_StringItems.size(), Key);

		CString sValue;
		uint32 nKey = 0;
		for(uint32 nItem = 0; nItem < pDoc->m_SortedItems.size(); ++nItem)
		{
			SStringItem* pItem = pDoc->m_SortedItems[nItem].m_pItem;
			if(pItem && !pItem->m_Values[nColumn].m_sValue.empty())
			{
				sValue = pItem->m_Values[nColumn].m_sValue.c_str();
				sValue.Replace(L"\n", L"\\n");
				itSection->m_Keys[nKey].m_sName = pItem->m_sStringID;
				itSection->m_Keys[nKey].m_sValue = sValue;
				++nKey;
			}
		}
		itSection->m_Keys.erase(itSection->m_Keys.begin() + nKey, itSection->m_Keys.end());

		if(pDoc->m_Columns[nColumn].m_sFile.empty())
		{
			pDoc->m_Columns[nColumn].m_sFile = szName;
			pDoc->m_Columns[nColumn].m_sFile += L"_";

			TStringLanguageList::const_iterator itLanguage = std::find(pDoc->m_Languages.begin(), pDoc->m_Languages.end(), pDoc->m_Columns[nColumn].m_sName.c_str());
			if(itLanguage != pDoc->m_Languages.end())
				pDoc->m_Columns[nColumn].m_sFile += itLanguage->m_wszCode;
			else
				pDoc->m_Columns[nColumn].m_sFile += pDoc->m_Columns[nColumn].m_sName;

			pDoc->m_Columns[nColumn].m_sFile += L"Strdb00e";
		}

Retry:
		{
			std::wstring sPath = sDirectory + std::wstring(pDoc->m_Columns[nColumn].m_sFile.c_str());
			CSharedSourceControlMgr::GetSingleton().EditFile(sPath.c_str());
			if(!pFiles[nColumn].Export(sPath.c_str(), 1))
			{
				switch(CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR | MB_ABORTRETRYIGNORE | MB_DEFBUTTON2, 170, 171, sPath.c_str()))
				{
				case IDRETRY:
					goto Retry;
				case IDIGNORE:
					bResult = false;
					continue;
				default:
					delete [] pFiles;
					return false;
				}
			}
			pDoc->m_Columns[nColumn].m_bModified = false;
		}
	}

	if(!(Parser == Original))
	{
		CSharedSourceControlMgr::GetSingleton().EditFile(szFile);
		while(!Parser.Export(szFile, 1))
		{
			if(CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR | MB_ABORTRETRYIGNORE | MB_DEFBUTTON2, 170, 171, szFile) != IDRETRY)
			{
				delete [] pFiles;
				return false;
			}
			CSharedSourceControlMgr::GetSingleton().EditFile(szFile);
		}
	}

	delete [] pFiles;
	return bResult;
}
