#include "bdefs.h"
#include "viscompilerdlg.h"
#include "edithelpers.h"
#include "regiondoc.h"
#include "levelerror.h"
#include "sectorvisbuilder.h"
#include "sectorvisgeometry.h"
#include <time.h>

//fill out the message map

BEGIN_MESSAGE_MAP(CVisCompilerDlg, CDialog)
	ON_BN_CLICKED(IDC_BUTTON_SELECT, OnSelect)
	ON_BN_CLICKED(IDC_BUTTON_COMPILE_VISIBILITY, OnCompile)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_VISIBILITY_ERROR_LIST, OnSelectionChanged)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_VISIBILITY_ERROR_LIST, OnActivateItem)
END_MESSAGE_MAP()


CVisCompilerDlg::CVisCompilerDlg() :
	CDialog(IDD_VISIBILITY_COMPILER),
	m_pSrcDoc(NULL)
{
}

CVisCompilerDlg::~CVisCompilerDlg()
{
}

//called by the builder for each message
void CVisCompilerDlg::VisMessage(uint32 nSeverity, const CSector* pSector, const char* pszMessage, void* pUserData)
{
	CVisCompilerDlg* pDlg = (CVisCompilerDlg*)pUserData;

	pDlg->AddError(nSeverity, (pSector) ? pSector->m_sName.c_str() : NULL, (pSector) ? pSector->GetSourceID() : (uint32)-1, pszMessage);
}

//adds an error to the list
void CVisCompilerDlg::AddError(uint32 nSeverity, const char* pszSector, uint32 nNodeID, const char* pszMessage)
{
	SVisError Error;
	Error.m_nSeverity	= nSeverity;
	Error.m_sSector		= pszSector;
	Error.m_nNodeID		= nNodeID;
	Error.m_sMessage	= pszMessage;

	m_Errors.Append(Error);
}

//message handlers
void CVisCompilerDlg::OnCompile()
{
	//get the active document
	CRegionDoc* pDoc = ::GetActiveRegionDoc();

	//we can't compile a level if there is no level!
	if(pDoc == NULL)
	{
		MessageBox("A level must be opened before this operation can be performed", "Error Compiling Visibility", MB_OK | MB_ICONEXCLAMATION);
		return;
	}

	//show the user a wait cursor
	CWaitCursor WaitCursor;

	//clear out the previous errors
	m_Errors.SetSize(0);

	CSectorVisBuilder Builder;

	clock_t nStart = clock();
	CPreSectorList* pSectorList = Builder.Build(pDoc->m_Region.GetRootNode(), true, true, VisMessage, this);
	clock_t nEnd = clock();

	if(pSectorList)
	{
		pDoc->SetSectorList(pSectorList);

		//remember when the visibility was built
		CString sTime;
		CTime CurrTime = CTime::GetCurrentTime();
		pDoc->m_sSectorBuildTime = CurrTime.Format("%a, %I:%M %p");

		//let the user know how it went
		CString sText;
		sText.Format("Visibility built in %.2f s. %d sectors, %d portals.", (float)(nEnd - nStart) / (float)CLOCKS_PER_SEC, 
			pSectorList->m_Sectors.GetSize(), pSectorList->m_Portals.GetSize());
		AddError(VISSEV_INFO, NULL, (uint32)-1, sText);
	}

	m_pSrcDoc = pDoc;

	//update the list
	UpdateList();

	MessageBeep(MB_ICONASTERISK);
}

//updates the list with all the items
void CVisCompilerDlg::UpdateList()
{
	//run through all the items in the list and add them to the list control

	//get the list
	CListCtrl* pList = GetList();

	//clear out the list
	pList->DeleteAllItems();

	uint32 nNumErrors = 0;
	uint32 nNumWarnings = 0;

	for(int nCurrError = m_Errors.GetSize() - 1; nCurrError >= 0; nCurrError--)
	{
		SVisError* pError = &m_Errors[nCurrError];

		//set up the severity
		CString sSeverity;
		switch(pError->m_nSeverity)
		{
		case VISSEV_INFO:		sSeverity = "";											break;
		case VISSEV_WARNING:	sSeverity = "Warning";		nNumWarnings++;				break;
		case VISSEV_ERROR:		sSeverity = "Error";		nNumErrors++;				break;
		case VISSEV_CRITICAL:	sSeverity = "Critical";		nNumErrors++;				break;
		}

		//add this item to the list and have it hold a pointer to the error
		int nItem = pList->InsertItem(0, sSeverity);

		pList->SetItemText(nItem, 1, pError->m_sSector);
		pList->SetItemText(nItem, 2, pError->m_sMessage);

		pList->SetItemData(nItem, (DWORD)pError);
	}

	//clear the buttons that require a selection (windows doesn't do this appropriately in
	//some cases, like if you clear a list only)
	((CButton*)GetDlgItem(IDC_BUTTON_SELECT))->EnableWindow(FALSE);
	
	//setup the counts down below
	CString sText;
	sText.Format("%d", nNumErrors);
	((CStatic*)GetDlgItem(IDC_STATIC_NUM_VIS_ERRORS))->SetWindowText(sText);

	sText.Format("%d", nNumWarnings);
	((CStatic*)GetDlgItem(IDC_STATIC_NUM_VIS_WARNINGS))->SetWindowText(sText);

	//and when the visibility was built
	CString sTime = (m_pSrcDoc) ? m_pSrcDoc->m_sSectorBuildTime : "N/A";
	((CStatic*)GetDlgItem(IDC_STATIC_VIS_BUILD_TIME))->SetWindowText(sTime);
}

void CVisCompilerDlg::OnSelect()
{
	//must have a source doc
	if((m_pSrcDoc == NULL) || (m_pSrcDoc->GetRegion() == NULL))
	{
		return;
	}

	//clear all existing selections
	m_pSrcDoc->GetRegion()->ClearSelections();

	//run through the selection and for each item selected, in the list,
	//we need to select it in the world
	CListCtrl* pList = GetList();

	POSITION Pos = pList->GetFirstSelectedItemPosition();
	while(Pos)
	{
		//get the error object associated with this item
		int nIndex = pList->GetNextSelectedItem(Pos);
		SVisError* pError = (SVisError*)pList->GetItemData(nIndex);

		//now we need to select that node in the world
		if(pError->m_nNodeID != (uint32)-1)
		{
			CWorldNode* pNode = CLevelError::FindNodeInRegion(m_pSrcDoc, pError->m_nNodeID);

			if(pNode)
			{
				m_pSrcDoc->GetRegion()->SelectNode(pNode, TRUE);
			}
		}
	}

	m_pSrcDoc->NotifySelectionChange( );
	m_pSrcDoc->RedrawAllViews( );
}


void CVisCompilerDlg::OnOK()
{
	//hide the window
	ShowWindow(SW_HIDE);
}

void CVisCompilerDlg::OnCancel()
{
	//hide the window
	ShowWindow(SW_HIDE);
}

//retreives the list control
CListCtrl* CVisCompilerDlg::GetList()
{
	return ((CListCtrl*)GetDlgItem(IDC_VISIBILITY_ERROR_LIST));
}

//notification when the dialog needs to be set up
BOOL CVisCompilerDlg::OnInitDialog()
{
	//set up the columns for the list
	CListCtrl* pList = GetList();

	//set some advanced options on the list control
	pList->SetExtendedStyle(pList->GetExtendedStyle() | 
								LVS_EX_FULLROWSELECT | 
								LVS_EX_GRIDLINES |
								LVS_EX_HEADERDRAGDROP |
								LVS_EX_INFOTIP);

	pList->InsertColumn(0, "Severity",	LVCFMT_LEFT, 80);
	pList->InsertColumn(1, "Sector",	LVCFMT_LEFT, 80);
	pList->InsertColumn(2, "Issue",		LVCFMT_LEFT, 390);

	((CButton*)GetDlgItem(IDC_BUTTON_SELECT))->EnableWindow(FALSE);

	UpdateList();

	return TRUE;
}

void CVisCompilerDlg::OnSelectionChanged(NMHDR * pNotifyStruct, LRESULT * pResult )
{
	CListCtrl* pList = GetList();

	//see if any can be selected
	BOOL bCanSelect			= FALSE;
	POSITION Pos = pList->GetFirstSelectedItemPosition();
	while(Pos)
	{
		//get the error object associated with this item
		int nIndex = pList->GetNextSelectedItem(Pos);

		SVisError* pError = (SVisError*)pList->GetItemData(nIndex);

		if(pError->m_nNodeID != (uint32)-1)
		{
			bCanSelect = TRUE;
		}
	}

	//enable/disable buttons based upon the count
	((CButton*)GetDlgItem(IDC_BUTTON_SELECT))->EnableWindow(bCanSelect);
}

void CVisCompilerDlg::OnActivateItem(NMHDR * pNotifyStruct, LRESULT * pResult)
{
	OnSelect();
}

//this should be called when a region document is closed so that the dialog can
//potentially clear out its list
void CVisCompilerDlg::NotifyDocumentClosed(CRegionDoc* pDoc)
{
	if(pDoc == m_pSrcDoc)
	{
		//our document is going away
		//clear out the lists
		m_Errors.SetSize(0);
		UpdateList();
		m_pSrcDoc = NULL;
	}
}
