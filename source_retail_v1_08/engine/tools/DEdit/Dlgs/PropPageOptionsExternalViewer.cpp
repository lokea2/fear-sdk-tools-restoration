//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// PropPageOptionsExternalViewer.cpp : implementation file
//

#include "bdefs.h"
#include "..\dedit.h"
#include "proppageoptionsexternalviewer.h"
#include "optionsexternalviewer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsExternalViewer property page

IMPLEMENT_DYNCREATE(CPropPageOptionsExternalViewer, CPropertyPage)

CPropPageOptionsExternalViewer::CPropPageOptionsExternalViewer() : CPropertyPage(CPropPageOptionsExternalViewer::IDD)
{
	//{{AFX_DATA_INIT(CPropPageOptionsExternalViewer)
	m_sProgramArguments = _T("");
	//}}AFX_DATA_INIT

	m_bLoaded = FALSE;
}

CPropPageOptionsExternalViewer::~CPropPageOptionsExternalViewer()
{
}

void CPropPageOptionsExternalViewer::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPropPageOptionsExternalViewer)
	DDX_Text(pDX, IDC_EDIT_PROGRAM_ARGUMENTS, m_sProgramArguments);
	DDX_Check(pDX, IDC_CHECK_MINIMIZE_ON_LAUNCH, m_bMinimizeOnLaunch);
	//}}AFX_DATA_MAP
}


/************************************************************************/
// Loads the options
void CPropPageOptionsExternalViewer::LoadOptions()
{
	// Get the options class
	COptionsExternalViewer *pOptions=GetApp()->GetOptions().GetExternalViewerOptions();
	if (pOptions)
	{
		// Retrieve the options
		m_sProgramArguments = pOptions->GetProgramArguments();
		m_bMinimizeOnLaunch = pOptions->IsMinimizeOnLaunch();
		m_bLoaded = TRUE;
	}
}

/************************************************************************/
// Saves the options
void CPropPageOptionsExternalViewer::SaveOptions()
{
	if (!m_bLoaded)
		return;

	// Get the options class
	COptionsExternalViewer *pOptions=GetApp()->GetOptions().GetExternalViewerOptions();
	if (pOptions)
	{
		// Set the options
		pOptions->SetProgramArguments(m_sProgramArguments);
		pOptions->SetMinimizeOnLaunch(m_bMinimizeOnLaunch != FALSE);
	}
}

BEGIN_MESSAGE_MAP(CPropPageOptionsExternalViewer, CPropertyPage)
	//{{AFX_MSG_MAP(CPropPageOptionsExternalViewer)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsExternalViewer message handlers


BOOL CPropPageOptionsExternalViewer::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	// Load the options
	LoadOptions();
	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}
