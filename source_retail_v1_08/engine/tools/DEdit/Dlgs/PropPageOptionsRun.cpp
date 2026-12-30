//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// PropPageOptionsRun.cpp : implementation file
//

#include "bdefs.h"
#include "..\dedit.h"
#include "proppageoptionsrun.h"
#include "optionsrun.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsRun property page

IMPLEMENT_DYNCREATE(CPropPageOptionsRun, CPropertyPage)

CPropPageOptionsRun::CPropPageOptionsRun() : CPropertyPage(CPropPageOptionsRun::IDD)
{
	//{{AFX_DATA_INIT(CPropPageOptionsRun)
	m_sProgramArguments = _T("");
	//}}AFX_DATA_INIT

	m_bLoaded = FALSE;
}

CPropPageOptionsRun::~CPropPageOptionsRun()
{
}

void CPropPageOptionsRun::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPropPageOptionsRun)
	DDX_Text(pDX, IDC_EDIT_PROGRAM_ARGUMENTS, m_sProgramArguments);
	//}}AFX_DATA_MAP
}


/************************************************************************/
// Loads the options
void CPropPageOptionsRun::LoadOptions()
{
	// Get the options class
	COptionsRun *pOptions=GetApp()->GetOptions().GetRunOptions();
	if (pOptions)
	{
		// Retrieve the options
		m_sProgramArguments = pOptions->GetProgramArguments();
		m_bLoaded = TRUE;
	}
}

/************************************************************************/
// Saves the options
void CPropPageOptionsRun::SaveOptions()
{
	if (!m_bLoaded)
		return;

	// Get the options class
	COptionsRun *pOptions=GetApp()->GetOptions().GetRunOptions();
	if (pOptions)
	{
		// Set the options
		pOptions->SetProgramArguments(m_sProgramArguments);
	}
}

BEGIN_MESSAGE_MAP(CPropPageOptionsRun, CPropertyPage)
	//{{AFX_MSG_MAP(CPropPageOptionsRun)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsRun message handlers


BOOL CPropPageOptionsRun::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	// Load the options
	LoadOptions();
	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}
