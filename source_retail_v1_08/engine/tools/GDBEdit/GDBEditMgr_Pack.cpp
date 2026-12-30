// The manager of the database: builds the packed database of the game and the override files.
// (File name and names of the members are ours.)
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "GDBEditCategory.h"
#include "GDBEditRecord.h"
#include "GDBEditType.h"
#include "BaseFrame.h"
#include "MainFrm.h"
#include "OverrideDlg.h"
#include "ProgressModalDlg.h"
#include "SaveProgressDlg.h"
#include "TestBuildDlg.h"
#include "DeferredModifiedDlg.h"
#include "ValidateDlg.h"
#include "DatabaseLibrary.h"
#include "sys/win/mpstrconv.h"
#include "ltoutnullconverter.h"
#include "streamsim_fear.h"
#include "ltstrutils.h"
#include "resource.h"

// What the thread of the override output works on
struct SOverrideContext
{
	SOverrideContext(const char* szDatabase, const char* szConstraints, uint32 nBuild)
		: m_sDatabase(szDatabase), m_sConstraints(szConstraints), m_nBuild(nBuild),
		  m_nNumCategories(0), m_nNumRecords(0), m_nNumAttributes(0), m_nTotal(0),
		  m_nCategories(0), m_nRecords(0), m_nAttributes(0), m_nDone(0) {}

	uint32 GetPercent() const { return !m_nTotal ? 100 : m_nDone * 100 / m_nTotal; }

	std::string	m_sDatabase;
	std::string	m_sConstraints;
	uint32		m_nBuild;
	uint32		m_nNumCategories;
	uint32		m_nNumRecords;
	uint32		m_nNumAttributes;
	uint32		m_nTotal;
	uint32		m_nCategories;
	uint32		m_nRecords;
	uint32		m_nAttributes;
	uint32		m_nDone;
};

// The program that runs after a build
struct SPostBuildStep
{
	SPostBuildStep(const wchar_t* szCommand, const wchar_t* szTitle, const wchar_t* szDirectory)
		: m_sCommand(szCommand), m_sTitle(szTitle), m_sDirectory(szDirectory) {}

	std::wstring	m_sCommand;
	std::wstring	m_sTitle;
	std::wstring	m_sDirectory;
};

static HRESULT CancelOverrides(bool bCancel, void* pUser)
{
	theApp.m_GDBEditMgr.m_bCancelPacking = bCancel;
	return S_OK;
}

static UINT PostBuildStepThread(void* pParam)
{
	SPostBuildStep* pStep = (SPostBuildStep*)pParam;
	STARTUPINFO StartupInfo = { 0 };
	StartupInfo.cb = sizeof(StartupInfo);
	StartupInfo.dwFlags = STARTF_USESHOWWINDOW;
	StartupInfo.lpTitle = (LPWSTR)pStep->m_sTitle.c_str();
	StartupInfo.wShowWindow = SW_SHOW;
	PROCESS_INFORMATION ProcessInfo = { 0 };
	const wchar_t* szDirectory = pStep->m_sDirectory.c_str();
	LPWSTR szCommand = (LPWSTR)pStep->m_sCommand.c_str();
	bool bCreated = (::CreateProcess(NULL, szCommand, NULL, NULL, FALSE, 0, NULL, szDirectory, &StartupInfo, &ProcessInfo) == TRUE);
	if (!bCreated)
	{
		CString sText;
		sText.Format(L"Failed to execute %s.", pStep->m_sTitle.c_str());
		const wchar_t* szTitle = pStep->m_sTitle.c_str();
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, szTitle, MB_ICONERROR);
		return (UINT)-1;
	}
	::WaitForSingleObject(ProcessInfo.hProcess, INFINITE);
	DWORD nExitCode = 0;
	if (!::GetExitCodeProcess(ProcessInfo.hProcess, &nExitCode))
	{
		CString sText;
		sText.Format(L"%s operation failed", pStep->m_sTitle.c_str());
		const wchar_t* szTitle = pStep->m_sTitle.c_str();
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, szTitle, MB_ICONERROR);
	}
	if (nExitCode)
	{
		CString sText;
		const wchar_t* szStepTitle = pStep->m_sTitle.c_str();
		sText.Format(L"%s operation failed with exit code: %d", szStepTitle, nExitCode);
		const wchar_t* szTitle = pStep->m_sTitle.c_str();
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, szTitle, MB_ICONERROR);
	}
	::CloseHandle(ProcessInfo.hThread);
	::CloseHandle(ProcessInfo.hProcess);
	delete pStep;
	return 0;
}

bool CGDBEditMgr::PackAttributes(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, uint32 nBuild)
{
	if (pProgress->Update())
		return false;
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if ((i & 7) == 7)
		{
			if (pProgress->Update())
				return false;
		}
		TPackedList::iterator it = std::find(m_aPackedRecords.begin(), m_aPackedRecords.end(), pCategory->m_aRecords[i]);
		if (it == m_aPackedRecords.end())
		{
			pProgress->m_nAttributes += pCategory->m_aRecords[i]->m_aAttributes.size();
			continue;
		}
		for (uint32 j = 0; j < pCategory->m_aRecords[i]->m_aAttributes.size(); ++j)
		{
			CGDBEditType* pCandidate = pCategory->m_aRecords[i]->m_aAttributes[j];
			if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pCandidate, nBuild))
			{
				HATTRIBUTECREATOR hAttribute;
				CGDBEditType* pAttrib = pCategory->m_aRecords[i]->m_aAttributes[j];
				HRECORDCREATOR hRecord = (HRECORDCREATOR)it->m_hPacked;
				if (!pAttrib->SaveToPacked(pDatabaseMgr, hRecord, nBuild, &hAttribute, NULL))
					return false;
			}
			++pProgress->m_nAttributes;
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!PackAttributes(pDatabaseMgr, hDatabase, pCategory->m_aCategories[i], pProgress, nBuild))
			return false;
	}
	return true;
}

HRECORDCREATOR CGDBEditMgr::GetPackedRecord(CGDBEditRecord* pRecord)
{
	TPackedList::iterator it = std::find(m_aPackedRecords.begin(), m_aPackedRecords.end(), pRecord);
	if (it == m_aPackedRecords.end())
		return NULL;
	return (HRECORDCREATOR)it->m_hPacked;
}

HRESULT CGDBEditMgr::SaveOverrides(CProgressEvents* pEvents, SOverrideContext* pContext, IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, CGDBEditCategory* pCategory, uint32 nBuild)
{
	if (!pCategory)
		return S_OK;
	if (m_bCancelPacking)
		return E_ABORT;
	pEvents->SetPosition(pContext->GetPercent());
	std::wstring sPath;
	const std::vector<CGDBEditRecord*>& aRecords = pCategory->GetRecordList();
	for (uint32 i = 0; i < aRecords.size(); ++i)
	{
		if (m_bCancelPacking)
			return E_ABORT;
		CGDBEditRecord* pRecord = aRecords[i];
		if (!pRecord)
			continue;
		theApp.m_GDBEditMgr.GetVirtualRecordPath(pRecord, sPath);
		sPath += L"/";
		const CGDBEditRecord::TAttributeList& aAttributes = pRecord->GetAttributeList();
		for (uint32 j = 0; j < aAttributes.size(); ++j)
		{
			if (m_bCancelPacking)
				return E_ABORT;
			CGDBEditAttrib* pAttrib = aAttributes[j];
			if (pAttrib && pAttrib->IsOverride() && IsAttributeAvailableForBuild(pAttrib, nBuild))
			{
				if (!pAttrib->SaveToOverride(pDatabaseMgr, hDatabase, sPath.c_str(), NULL))
					return E_FAIL;
			}
		}
		uint32 nAttributes = aAttributes.size();
		pContext->m_nAttributes += nAttributes;
		++pContext->m_nRecords;
		pContext->m_nDone += nAttributes + 1;
		pEvents->SetPosition(pContext->GetPercent());
	}
	const std::vector<CGDBEditCategory*>& aCategories = pCategory->GetCategoryList();
	for (uint32 i = 0; i < aCategories.size(); ++i)
	{
		if (m_bCancelPacking)
			return E_ABORT;
		HRESULT hResult = SaveOverrides(pEvents, pContext, pDatabaseMgr, hDatabase, aCategories[i], nBuild);
		if (FAILED(hResult))
			return hResult;
		++pContext->m_nCategories;
		++pContext->m_nDone;
	}
	return S_OK;
}

static HRESULT SaveOverridesThread(CProgressEvents* pEvents, void* pUser)
{
	SOverrideContext* pContext = (SOverrideContext*)pUser;
	if (!pContext)
		return E_POINTER;
	IDatabaseCreatorUnpackedMgr* pDatabaseMgr = GetDatabaseCreatorUnpackedMgr(theApp.m_GDBEditMgr.m_ProjectDirInfo);
	if (!pDatabaseMgr)
		return E_FAIL;
	HDATABASECREATORUNPACKED hDatabase = pDatabaseMgr->CreateNewDatabase();
	if (!hDatabase)
		return E_FAIL;
	if (theApp.m_GDBEditMgr.m_bCancelPacking)
		return E_ABORT;
	uint32 nCategories = 0;
	uint32 nRecords = 0;
	uint32 nAttributes = 0;
	for (uint32 i = 0; i < theApp.m_GDBEditMgr.m_aCategories.size(); ++i)
		theApp.m_GDBEditMgr.CountCategoryTree(theApp.m_GDBEditMgr.m_aCategories[i], nCategories, nRecords, nAttributes);
	pContext->m_nNumCategories = nCategories;
	pContext->m_nNumRecords = nRecords;
	pContext->m_nNumAttributes = nAttributes;
	pContext->m_nTotal = nCategories + nRecords + nAttributes;
	if (theApp.m_GDBEditMgr.m_bCancelPacking)
		return E_ABORT;
	pEvents->SetStatus(L"Generating Override Output...");
	for (uint32 i = 0; i < theApp.m_GDBEditMgr.m_aCategories.size(); ++i)
	{
		if (theApp.m_GDBEditMgr.m_bCancelPacking)
			return E_ABORT;
		uint32 nBuild = pContext->m_nBuild;
		HRESULT hResult = theApp.m_GDBEditMgr.SaveOverrides(pEvents, pContext, pDatabaseMgr, hDatabase, theApp.m_GDBEditMgr.m_aCategories[i], nBuild);
		if (FAILED(hResult))
			return hResult;
		++pContext->m_nCategories;
		++pContext->m_nDone;
	}
	const char* szDatabase = pContext->m_sDatabase.c_str();
	return pDatabaseMgr->SaveDatabase(hDatabase, szDatabase, pContext->m_sConstraints.c_str()) ? S_OK : E_FAIL;
}

bool CGDBEditMgr::SaveOverrides(const wchar_t* szDatabase, const wchar_t* szConstraints, uint32 nBuild)
{
	// The parameters are not used in the end: the dialog opens with NULL (an oversight of the authors). The exe proves that a
	// conditional conversion of a string stood here whose result is thrown away: its "was it made" flag is still
	// cleared at the start of the function. That it was the two parameters is our reading.
	LPCTSTR pszDatabase = szDatabase ? (LPCTSTR)MPW2CT(szDatabase) : NULL;
	LPCTSTR pszConstraints = szConstraints ? (LPCTSTR)MPW2CT(szConstraints) : NULL;
	COverrideDlg Dlg;
	if (Dlg.DoModal(NULL, NULL) == IDCANCEL)
		return true;
	DWORD dwAttributes = ::GetFileAttributes(Dlg.m_sDatabase);
	if (dwAttributes != INVALID_FILE_ATTRIBUTES)
		::SetFileAttributes(Dlg.m_sDatabase, dwAttributes & ~FILE_ATTRIBUTE_READONLY);
	dwAttributes = ::GetFileAttributes(Dlg.m_sConstraints);
	if (dwAttributes != INVALID_FILE_ATTRIBUTES)
		::SetFileAttributes(Dlg.m_sConstraints, dwAttributes & ~FILE_ATTRIBUTE_READONLY);
	m_bCancelPacking = false;
	SOverrideContext Context(MPW2A(Dlg.m_sDatabase), MPW2A(Dlg.m_sConstraints), nBuild);
	CProgressModalDlg Progress(SaveOverridesThread, CancelOverrides, &Context);
	Progress.DoModal();
	if (FAILED(Progress.m_hResult))
		return false;
	return true;
}

bool CGDBEditMgr::PackCategories(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, uint32 nBuild)
{
	if (pProgress->Update())
		return false;
	if (!pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
	{
		++pProgress->m_nCategories;
		return true;
	}
	if (theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutForDelete(pCategory))
	{
		++pProgress->m_nCategories;
		return true;
	}
	HCATEGORYCREATOR hCategory = pCategory->SaveToPacked(pDatabaseMgr, hDatabase);
	if (!hCategory)
		return false;
	m_aPackedCategories.push_back(SPackedRef(pCategory, hCategory));
	++pProgress->m_nCategories;
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if ((i & 7) == 7)
		{
			if (pProgress->Update())
				return false;
		}
		if (!PackCategories(pDatabaseMgr, hDatabase, pCategory->m_aCategories[i], pProgress, nBuild))
			return false;
	}
	return true;
}

bool CGDBEditMgr::PackRecords(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, uint32 nBuild)
{
	if (pProgress->Update())
		return false;
	TPackedList::iterator it = std::find(m_aPackedCategories.begin(), m_aPackedCategories.end(), GetSystemCategory(pCategory));
	if (it == m_aPackedCategories.end())
	{
		pProgress->m_nRecords += pCategory->m_aRecords.size();
		return true;
	}
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if ((i & 7) == 7)
		{
			if (pProgress->Update())
				return false;
		}
		if (theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutForDelete(pCategory->m_aRecords[i]))
		{
			++pProgress->m_nRecords;
			continue;
		}
		CGDBEditRecord* pRecord = pCategory->m_aRecords[i];
		HCATEGORYCREATOR hCategory = (HCATEGORYCREATOR)it->m_hPacked;
		HRECORDCREATOR hRecord = pRecord->SaveToPacked(pDatabaseMgr, hCategory);
		if (!hRecord)
			return false;
		++pProgress->m_nRecords;
		m_aPackedRecords.push_back(SPackedRef(pCategory->m_aRecords[i], hRecord));
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!PackRecords(pDatabaseMgr, hDatabase, pCategory->m_aCategories[i], pProgress, nBuild))
			return false;
	}
	return true;
}

bool CGDBEditMgr::Pack(const wchar_t* szFileName, uint32 nBuild, uint32 nFlags)
{
	CSaveProgressDlg Progress(AfxGetMainWnd());
	uint32 nCategories = 0;
	uint32 nRecords = 0;
	uint32 nAttributes = 0;
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
		CountCategoryTree(m_aCategories[i], nCategories, nRecords, nAttributes);
	Progress.m_nNumSchemas = 0;
	Progress.m_nNumCategories = nCategories;
	Progress.m_nNumRecords = nRecords;
	Progress.m_nNumAttributes = nAttributes;
	Progress.m_nTotal = nCategories + nRecords + nAttributes;
	Progress.m_Dlg.Show(L"Compile Database", L"Validating Database...", AfxGetMainWnd());
	Progress.Update();

	CValidationCore VCore;
	if (!VCore.Validate(nBuild) && VCore.m_nErrors)
	{
		if (theApp.m_bSilent)
			theApp.m_hResult = 1;
		else if (nFlags & BUILD_CHECK_OUT)
		{
			CString sText;
			sText.LoadString(132);
			if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Compile Error", MB_YESNO | MB_ICONERROR) == IDYES)
			{
				((CMainFrame*)AfxGetMainWnd())->m_ValidateDlg.PopulateList(&VCore);
				((CMainFrame*)AfxGetMainWnd())->m_ValidateDlg.UpdateWindow();
				((CMainFrame*)AfxGetMainWnd())->m_ValidateDlg.ShowWindow(SW_SHOW);
			}
			return false;
		}
		else
		{
			CString sText;
			sText.LoadString(139);
			if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Compile Error", MB_YESNO | MB_ICONERROR) == IDYES)
			{
				CValidateDlg Dlg;
				Dlg.DoModal(&VCore, nBuild);
			}
			if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Would you like to continue building the database anyway?", L"Continue Build?", MB_YESNO | MB_ICONQUESTION) == IDNO)
				return false;
		}
	}

	std::wstring sFileName;
	if (!szFileName)
	{
		sFileName = m_sDirectory;
		sFileName += m_sName.c_str();
		sFileName += L".";
		sFileName += L"Gamdb00p";
	}
	else
		sFileName = szFileName;
	m_aPackedCategories.clear();
	m_aPackedRecords.clear();
	IDatabaseCreatorMgr* pDatabaseMgr = GetDatabaseCreatorMgr(m_ProjectDirInfo);
	if (!pDatabaseMgr)
	{
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to locate the Game Database library.", L"Error", MB_ICONERROR);
		return false;
	}

	// (goto as in the original: with nested else or a do..while(false) the code differs; the name of the label is ours)
	uint32 i;
	bool bResult = true;
	HDATABASECREATOR hDatabase = pDatabaseMgr->CreateNewDatabase();
	if (!hDatabase)
	{
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to create new database.", L"Error", MB_ICONERROR);
		bResult = false;
		goto Done;
	}
	Notify(GDBEDIT_NOTIFY_PACKING, NULL);
	Progress.m_Dlg.m_Status.SetWindowText(L"Compiling Categories...");
	Progress.m_nFlags = CSaveProgressDlg::COUNT_CATEGORIES;
	if (Progress.Update())
	{
		bResult = false;
		goto Done;
	}
	Notify(GDBEDIT_NOTIFY_PACKING_CATEGORIES, NULL);
	for (i = 0; i < m_aCategories.size(); ++i)
	{
		bResult = PackCategories(pDatabaseMgr, hDatabase, m_aCategories[i], &Progress, nBuild);
		if (!bResult)
			break;
	}
	if (i != m_aCategories.size())
	{
		if (!Progress.m_Dlg.m_bCancel)
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to compile category files", L"Error", MB_ICONERROR);
		bResult = false;
		goto Done;
	}
	Notify(GDBEDIT_NOTIFY_PACKED_CATEGORIES, NULL);
	Notify(GDBEDIT_NOTIFY_PACKING_RECORDS, NULL);
	Progress.m_Dlg.m_Status.SetWindowText(L"Compiling Records...");
	Progress.m_nFlags = CSaveProgressDlg::COUNT_RECORDS;
	if (Progress.Update())
	{
		bResult = false;
		goto Done;
	}
	for (i = 0; i < m_aCategories.size(); ++i)
	{
		bResult = PackRecords(pDatabaseMgr, hDatabase, m_aCategories[i], &Progress, nBuild);
		if (!bResult)
			break;
	}
	if (i != m_aCategories.size())
	{
		if (!Progress.m_Dlg.m_bCancel)
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to compile record files", L"Error", MB_ICONERROR);
		bResult = false;
		goto Done;
	}
	Notify(GDBEDIT_NOTIFY_PACKED_RECORDS, NULL);
	Notify(GDBEDIT_NOTIFY_PACKING_ATTRIBUTES, NULL);
	Progress.m_Dlg.m_Status.SetWindowText(L"Compiling Attributes...");
	Progress.m_nFlags = CSaveProgressDlg::COUNT_ATTRIBUTES;
	if (Progress.Update())
	{
		bResult = false;
		goto Done;
	}
	for (i = 0; i < m_aCategories.size(); ++i)
	{
		bResult = PackAttributes(pDatabaseMgr, hDatabase, m_aCategories[i], &Progress, nBuild);
		if (!bResult)
			break;
	}
	if (i != m_aCategories.size())
	{
		if (!Progress.m_Dlg.m_bCancel)
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to compile attribute files", L"Error", MB_ICONERROR);
		bResult = false;
		goto Done;
	}
	Notify(GDBEDIT_NOTIFY_PACKED_ATTRIBUTES, NULL);
	Progress.m_Dlg.m_Status.SetWindowText(L"Saving to disk...");
	if (Progress.Update())
	{
		bResult = false;
		goto Done;
	}
	ILTOutStream* pStream = OpenOutFile(MPW2A(sFileName.c_str()));
	if (!pStream)
	{
		bResult = false;
		goto Done;
	}
	{
		LTOutNullConverter OutConverter(*pStream);
		if (!pDatabaseMgr->SaveDatabase(hDatabase, OutConverter))
		{
			if (!Progress.m_Dlg.m_bCancel)
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to save database to file.  The file may be locked.", L"Error", MB_ICONERROR);
			bResult = false;
		}
	}
	Progress.m_Dlg.m_Status.SetWindowText(L"Done.");
	Progress.Update();
Done:
	Notify(GDBEDIT_NOTIFY_PACKED, (void*)bResult);
	if (hDatabase)
		pDatabaseMgr->ReleaseDatabase(hDatabase);
	m_aPackedCategories.clear();
	m_aPackedRecords.clear();

	if (!m_sPostBuildStep.empty())
	{
		Progress.m_Dlg.m_Status.SetWindowText(L"Performing Post Build Step...");
		Progress.Update();
		SPostBuildStep* pStep = new SPostBuildStep(m_sPostBuildStep.c_str(), L"Post Build Step", m_sToolsDir.c_str());
		// (as in the original: the flag is passed as the stack size, the thread runs at once)
		CWinThread* pThread = AfxBeginThread(PostBuildStepThread, pStep, THREAD_PRIORITY_NORMAL, CREATE_SUSPENDED);
		if (pThread)
		{
			pThread->m_bAutoDelete = FALSE;
			pThread->ResumeThread();
			bool bQuit = false;
			while (!bQuit)
			{
				switch (::MsgWaitForMultipleObjects(1, &pThread->m_hThread, FALSE, 30000, QS_ALLINPUT))
				{
				case WAIT_OBJECT_0 + 1:
					{
						MSG Msg;
						while (::PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
						{
							if (Msg.message == WM_QUIT)
							{
								bQuit = true;
								break;
							}
							::DispatchMessage(&Msg);
						}
					}
					break;
				default:
					bQuit = true;
					break;
				}
			}
			pThread->m_bAutoDelete = TRUE;
			pThread->Delete();
		}
	}
	Progress.m_Dlg.m_Status.SetWindowText(L"Done.");
	Progress.Update();
	return bResult;
}

bool CGDBEditMgr::Build(uint32 nFlags, const wchar_t* szFileName, uint32 nBuild)
{
	if (nFlags & BUILD_SAVE)
	{
		if (!Save(NULL, false))
			return false;
	}
	if (nFlags & BUILD_SYNC)
	{
		uint32 nOldBuild = theApp.m_GDBEditMgr.m_nBuild;
		theApp.m_GDBEditMgr.SetBuild(nBuild);
		if (!theApp.m_GDBEditMgr.GetSourceControl().Sync(NULL, true))
		{
			theApp.m_GDBEditMgr.SetBuild(nOldBuild);
			return false;
		}
		theApp.m_GDBEditMgr.SetBuild(nOldBuild);
	}
	bool bCheckedOut = false;
	if ((nFlags & BUILD_CHECK_OUT) && theApp.m_GDBEditMgr.GetSourceControl().IsUnderSourceControl(szFileName))
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOut(szFileName))
			return false;
		bCheckedOut = true;
	}
	else
	{
		DWORD dwAttributes = ::GetFileAttributes(szFileName);
		if (dwAttributes != INVALID_FILE_ATTRIBUTES)
			::SetFileAttributes(szFileName, dwAttributes & ~FILE_ATTRIBUTE_READONLY);
	}
	if ((theApp.m_dwFlags & OPTION_ALL_BUILDS) && (nFlags & BUILD_SHOW_MODIFIED))
	{
		CDeferredModifiedDlg Dlg;
		{
			CWaitCursor Wait;
			Dlg.Collect(nBuild, false);
		}
		if (Dlg.GetAttributes().size())
			Dlg.DoModal();
	}
	bool bFailed = !Pack(szFileName, nBuild, nFlags);
	if (bFailed)
	{
		if (bCheckedOut)
			theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOut(szFileName);
		return false;
	}
	if (bCheckedOut || (nFlags & BUILD_SUBMIT))
	{
		CTestBuildDlg Dlg;
		Dlg.SetFile(szFileName);
		if (Dlg.DoModal() != IDOK)
			return false;
	}
	if (nFlags & BUILD_SUBMIT)
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().SubmitAll())
		{
			if (bCheckedOut)
				theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOut(szFileName);
			return false;
		}
	}
	if (bCheckedOut)
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().CheckIn(szFileName))
			return false;
	}
	else if ((nFlags & BUILD_CHECK_OUT) && !theApp.m_GDBEditMgr.GetSourceControl().Add(szFileName))
		return false;
	return true;
}
