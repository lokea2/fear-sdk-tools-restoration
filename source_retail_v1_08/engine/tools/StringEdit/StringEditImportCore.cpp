#include "stdafx.h"
#include <atlbase.h>
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "SharedSourceControlMgr.h"
#include "StringEditWizards.h"
#include "TokenStringUtils.h"
#include "MFCUtil.h"

// Factory name reconstructed.
static IStringEditImporter* CreateCoreImporter()
{
	return new CStringEditImportCore;
}

struct SRegisterCoreImporter
{
	SRegisterCoreImporter()
	{
		CStringEditImportMgr::RegisterImporter(
			L"Strdb00s\0", L"StringEdit Source Files (*.Strdb00s)|*.Strdb00s|", CreateCoreImporter);
	}
};

static SRegisterCoreImporter g_RegisterCoreImporter;

bool CStringEditImportCore::ImportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode)
{
#line 49
	LTASSERT(pDoc, "CStringEditImportCore::ImportFile");
	LTASSERT(szFile, "CStringEditImportCore::ImportFile");
	if(!pDoc || !szFile)
		return false;

	wchar_t szDrive[4];
	wchar_t szDir[1024];
	wchar_t szDirectory[1024];
	_wsplitpath(szFile, szDrive, szDir, NULL, NULL);
	_wmakepath(szDirectory, szDrive, szDir, NULL, NULL);
	std::wstring sDirectory(szDirectory);

	CUnicodeFileParse_ReadOnly Parser;
	if(!Parser.Import(szFile))
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 130, 129, szFile);
		return false;
	}

	if(!Parser.ReadString(L"General", L"Name", pDoc->m_sName))
		pDoc->m_sName = L"Untitled";

	bool bGUID = false;
	if(Parser.ReadString(L"General", L"Database", pDoc->m_sGUID))
		bGUID = SUCCEEDED(CLSIDFromString(CComBSTR(pDoc->m_sGUID.c_str()), &pDoc->m_GUID));

	if(!bGUID)
	{
		if(!pDoc->CreateGUID())
			return false;
	}

	std::wstring sBase;
	if(Parser.ReadString(L"General", L"Base", sBase))
	{
		std::wstring sPath;
		sPath += szDrive;
		sPath += szDir;
		sPath += sBase.c_str();

		std::wstring sResolved;
		pDoc->ResolveDotDirectories(sPath.c_str(), sResolved);
		pDoc->SetBasePath(sResolved.c_str());
	}

	if(!Parser.ReadString(L"General", L"Voice", pDoc->m_sVoicePath))
		pDoc->m_sVoicePath = L"Voice\\";

	pDoc->m_bRequireVoice = true;
	if(!Parser.ReadBoolean(L"General", L"HasVoiceData"))
		pDoc->m_bRequireVoice = false;

	if(!Parser.ReadString(L"General", L"PostBuildStep", pDoc->m_sPostBuildStep))
		pDoc->m_sPostBuildStep.clear();

	std::wstring sDependencies;
	if(!Parser.ReadString(L"General", L"PostBuildDependencies", sDependencies))
		sDependencies.clear();
	pDoc->m_PostBuildFiles.resize(0);
	TokenizeString(sDependencies.c_str(), pDoc->m_PostBuildFiles, L";");

	if(eMode == eTransferDefault)
		pDoc->LoadSettings();

	CUnicodeFileParse_ReadOnly::TSectionList::iterator itSection = std::find(Parser.GetSections().begin(), Parser.GetSections().end(), L"Languages");
	if(itSection != Parser.GetSections().end())
	{
		for(uint32 nKey = 0; nKey < itSection->m_Keys.size(); ++nKey)
			pDoc->m_Languages.push_back(SStringLanguage(itSection->m_Keys[nKey].GetName(), itSection->m_Keys[nKey].GetValue()));
	}

	itSection = std::find(Parser.GetSections().begin(), Parser.GetSections().end(), L"External Files");
	if(itSection != Parser.GetSections().end())
	{
		for(uint32 nKey = 0; nKey < itSection->m_Keys.size(); ++nKey)
		{
			CString sSection;
			sSection.Format(L"File.%s", itSection->m_Keys[nKey].GetName());

			std::wstring sType;
			Parser.ReadString(sSection, L"Type", sType);
			std::wstring sData;
			Parser.ReadString(sSection, L"Data", sData);

			m_Files.push_back(SImportFile(itSection->m_Keys[nKey].GetName(), itSection->m_Keys[nKey].GetValue(), sType.c_str(), sData.c_str()));
		}
	}

	CImportStringEditPage1 Page(this);
	CImportStringEditWizard Wizard(139, AfxGetMainWnd());
	Wizard.AddPage(&Page);
	if(!theApp.m_bSilent && Wizard.DoModal(pDoc) == IDCANCEL)
		return false;

	bool bReadOnly = Page.IsReadOnly() || theApp.m_bSilent;
	theApp.m_bReadOnly = bReadOnly;
	theApp.PumpMessages();

	if(!theApp.m_bReadOnly)
	{
		CSourceControlMgr* pMgr = CSharedSourceControlMgr::GetSingleton().GetMgr();
		if(pMgr)
		{
			CSourceControlMgr::TFileList Files;
			for(uint32 nFile = 0; nFile < m_Files.size(); ++nFile)
			{
				if(theApp.m_bSilent || Page.GetSelection()[nFile])
				{
					if(pDoc->GetColumnIndex(m_Files[nFile].m_sFile.c_str(), m_Files[nFile].m_sName.c_str(), m_Files[nFile].m_sType.c_str(), m_Files[nFile].m_sData.c_str()) < 0)
						continue;

					std::wstring sPath(sDirectory);
					sPath += m_Files[nFile].m_sName.c_str();
					Files.push_back(sPath.c_str());
				}
			}

			pMgr->EditFiles(Files);

			for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
			{
				int nStatus = pMgr->GetFileStatus(Files[nFile]);
				if(!(nStatus & eStatusFlags_CheckedOut) || ((nStatus & eStatusFlags_CheckedOut_OtherUser) && !(nStatus & eStatusFlags_CheckedOut_ThisUser)))
				{
					theApp.m_bReadOnly = true;
					break;
				}
			}
		}
		else
		{
			theApp.m_bReadOnly = true;
		}
	}

	CWaitCursor Wait;
	for(uint32 nFile = 0; nFile < m_Files.size(); ++nFile)
	{
		if(theApp.m_bSilent || Page.GetSelection()[nFile])
		{
			int nColumn = pDoc->GetColumnIndex(m_Files[nFile].m_sFile.c_str(), m_Files[nFile].m_sName.c_str(), m_Files[nFile].m_sType.c_str(), m_Files[nFile].m_sData.c_str());
			if(nColumn < 0)
				continue;

			CUnicodeFileParse_ReadOnly File;
			std::wstring sPath(sDirectory);
			sPath += m_Files[nFile].m_sName.c_str();
			if(!File.Import(sPath.c_str()))
			{
				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 136, 135, m_Files[nFile].m_sName.c_str(), m_Files[nFile].m_sFile.c_str());
				continue;
			}

			CUnicodeFileParse_ReadOnly::TSectionList::iterator itData = std::find(File.GetSections().begin(), File.GetSections().end(), L"Data");
			if(itData == File.GetSections().end())
			{
				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 138, 137, L"Data", (m_Files.begin() + nFile)->m_sName.c_str());
				continue;
			}
			CString sValue;
			for(uint32 nKey = 0; nKey < itData->m_Keys.size(); ++nKey)
			{
				sValue = itData->m_Keys[nKey].GetValue();
				sValue.Replace(L"\\n", L"\n");
				pDoc->AddStringValue(itData->m_Keys[nKey].GetName(), nColumn, sValue);
			}

			pDoc->SetColumnCompile(nColumn);
		}
	}

	m_Files.clear();
	return true;
}
