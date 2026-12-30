#include "stdafx.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "SharedSourceControlMgr.h"
#include "StringEditWizards.h"
#include "MFCUtil.h"

// Helper names reconstructed.
static IStringEditExporter* CreateTextExporter()
{
	return new CStringEditExportText;
}

struct SRegisterTextExporter
{
	SRegisterTextExporter()
	{
		CStringEditExportMgr::RegisterExporter(
			L"txt\0", L"Unicode Text (*.txt)|*.txt|", CreateTextExporter);
	}
};

static SRegisterTextExporter g_RegisterTextExporter;

bool CStringEditExportText::ExportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode, bool bAll)
{
#line 45
	LTASSERT(pDoc, "CStringEditExportText::ExportFile");
	LTASSERT(szFile, "CStringEditExportText::ExportFile");
	if(!pDoc || !szFile)
		return false;

	CSharedSourceControlMgr::GetSingleton().EditFile(szFile);
	FILE* pFile = _wfopen(szFile, L"wb");
	while(!pFile)
	{
		if(CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR | MB_ABORTRETRYIGNORE, 170, 171, szFile) != IDRETRY)
			return false;
		CSharedSourceControlMgr::GetSingleton().EditFile(szFile);
		pFile = _wfopen(szFile, L"wb");
	}

	wchar_t nBOM = 0xFEFF;
	fwrite(&nBOM, sizeof(nBOM), 1, pFile);
	CExportTextFilePage1 Page(this);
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
	CString sHeader;
	std::wstring sLine(L"String ID");
	for(uint32 nColumn = 0; nColumn < pDoc->m_Columns.size(); ++nColumn)
	{
		if(pDoc->m_Columns[nColumn].m_bCompile && (bAll || pDoc->m_Columns[nColumn].m_bModified) && m_Columns[nColumn])
		{
			sHeader = pDoc->m_Columns[nColumn].m_sName.c_str();
			sHeader.Replace(L"\n", L"\\n");
			sLine += L"\t";
			sLine += (const wchar_t*)sHeader;
		}
	}
	sLine += L"\r\n";
	fwrite(sLine.c_str(), sizeof(wchar_t), LTStrLen(sLine.c_str()), pFile);

	for(uint32 nItem = 0; nItem < pDoc->m_SortedItems.size(); ++nItem)
	{
		SStringItem* pItem = pDoc->m_SortedItems[nItem].m_pItem;
		if(!pItem)
			continue;
		CString sID(pItem->m_sStringID.c_str());
		sID.Replace(L"\"", L"\"\"");
		if(sID.Find(L'"') != -1 || sID.Find(L',') != -1)
			sID = L"\"" + sID + L"\"";
		sLine = (const wchar_t*)sID;
		for(uint32 nColumn = 0; nColumn < pDoc->m_Columns.size(); ++nColumn)
		{
			if(pDoc->m_Columns[nColumn].m_bCompile && (bAll || pDoc->m_Columns[nColumn].m_bModified) && m_Columns[nColumn])
			{
				sLine += L"\t";
				CString sValue(pItem->m_Values[nColumn].m_sValue.c_str());
				sValue.Replace(L"\n", L"\\n");
				sValue.Replace(L"\"", L"\"\"");
				if(sValue.Find(L'"') != -1 || sValue.Find(L',') != -1)
					sValue = L"\"" + sValue + L"\"";
				sLine += (const wchar_t*)sValue;
			}
		}
		sLine += L"\r\n";
		fwrite(sLine.c_str(), sizeof(wchar_t), LTStrLen(sLine.c_str()), pFile);
	}
	fclose(pFile);
	return true;
}
