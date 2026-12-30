#include "bdefs.h"
#include "dedit.h"
#include "proppageoptionscontrols.h"
#include "optionscontrols.h"
#include "keyconfigdlg.h"
#include "globalhotkeydb.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsRun property page

IMPLEMENT_DYNCREATE(CPropPageOptionsControls, CPropertyPage)

BEGIN_MESSAGE_MAP(CPropPageOptionsControls, CPropertyPage)
	//{{AFX_MSG_MAP(CPropPageOptionsRun)
	ON_BN_CLICKED(IDC_CHECK_INVERT_MOUSE_Y, DefaultHandler)
	ON_BN_CLICKED(IDC_CHECK_ZOOM_TO_CURSOR, DefaultHandler)
	ON_BN_CLICKED(IDC_CHECK_ORBIT_AROUND_SEL, DefaultHandler)
	ON_BN_CLICKED(IDC_CHECK_AUTO_CAPTURE_FOCUS, DefaultHandler)
	ON_BN_CLICKED(IDC_CHECK_ROTATE_KEY_TANGENTS, DefaultHandler)
	ON_BN_CLICKED(IDC_BUTTON_HOT_KEYS, OnButtonHotKeys)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

CPropPageOptionsControls::CPropPageOptionsControls() : CPropertyPage(CPropPageOptionsControls::IDD)
{
	
}

CPropPageOptionsControls::~CPropPageOptionsControls()
{
}

void CPropPageOptionsControls::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPropPageOptionsRun)
	DDX_Check(pDX, IDC_CHECK_INVERT_MOUSE_Y, m_bInvertMouseY);
	DDX_Check(pDX, IDC_CHECK_ZOOM_TO_CURSOR, m_bZoomToCursor);
	DDX_Check(pDX, IDC_CHECK_ORBIT_AROUND_SEL, m_bOrbitAroundSel);
	DDX_Check(pDX, IDC_CHECK_AUTO_CAPTURE_FOCUS, m_bAutoCaptureFocus);
	DDX_Check(pDX, IDC_CHECK_ROTATE_KEY_TANGENTS, m_bRotateKeyTangents);
	//}}AFX_DATA_MAP
}


/************************************************************************/
// Saves the options
void CPropPageOptionsControls::SaveOptions()
{
	UpdateData(TRUE);

	// Get the options class
	COptionsControls *pOptions=GetApp()->GetOptions().GetControlsOptions();
	if (pOptions)
	{
		pOptions->SetInvertMouseY(m_bInvertMouseY);
		pOptions->SetZoomToCursor(m_bZoomToCursor);
		pOptions->SetOrbitAroundSel(m_bOrbitAroundSel);
		pOptions->SetAutoCaptureFocus(m_bAutoCaptureFocus);
		pOptions->SetRotateKeyTangents(m_bRotateKeyTangents);
	}
}

void CPropPageOptionsControls::LoadOptions()
{
	COptionsControls *pOptions=GetApp()->GetOptions().GetControlsOptions();
	if (pOptions)
	{
		m_bInvertMouseY		= pOptions->IsInvertMouseY() ? TRUE : FALSE;
		m_bZoomToCursor		= pOptions->IsZoomToCursor() ? TRUE : FALSE;
		m_bOrbitAroundSel	= pOptions->IsOrbitAroundSel() ? TRUE : FALSE;
		m_bAutoCaptureFocus = pOptions->IsAutoCaptureFocus() ? TRUE : FALSE;
		m_bRotateKeyTangents = pOptions->IsRotateKeyTangents() ? TRUE : FALSE;
	}

	UpdateData(FALSE);
}

//handles updating the enabled status of the controls
void CPropPageOptionsControls::UpdateEnableStatus()
{
	UpdateData(TRUE);
}

//saves the data, and updates the enabled states
void CPropPageOptionsControls::UpdateAll()
{
	SaveOptions();
	UpdateEnableStatus();
}

void CPropPageOptionsControls::DefaultHandler()
{
	UpdateAll();
}

void CPropPageOptionsControls::OnButtonHotKeys()
{
	CKeyConfigDlg KeyConfigDlg(CGlobalHotKeyDB::m_DB);

	if(KeyConfigDlg.DoModal() == IDOK)
	{
		GetApp()->SetHotKeyDB(KeyConfigDlg.m_Config);
	}
}

/////////////////////////////////////////////////////////////////////////////
// CPropPageOptionsRun message handlers

BOOL CPropPageOptionsControls::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	// Load the options
	LoadOptions();

	UpdateAll();

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}
