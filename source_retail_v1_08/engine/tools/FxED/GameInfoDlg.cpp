// GameInfoDlg.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "GameInfoDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CGameInfoDlg dialog


CGameInfoDlg::CGameInfoDlg(const CString& sCmdLine, CWnd* pParent /*=NULL*/)
	: CDialog(CGameInfoDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CGameInfoDlg)
	m_sCmdLine = sCmdLine;//_T("");
	//}}AFX_DATA_INIT
}


void CGameInfoDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CGameInfoDlg)
	DDX_Text(pDX, IDC_COMMANDLINE, m_sCmdLine);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CGameInfoDlg, CDialog)
	//{{AFX_MSG_MAP(CGameInfoDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// CGameInfoDlg message handlers
