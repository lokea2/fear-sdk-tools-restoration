#include "stdafx.h"
#include "resource.h"
#include "TestBuildDlg.h"

IMPLEMENT_DYNAMIC(CTestBuildDlg,CDialog)
BEGIN_MESSAGE_MAP(CTestBuildDlg,CDialog)
END_MESSAGE_MAP()
CTestBuildDlg::CTestBuildDlg(CWnd* pParent) : CDialog(IDD_TEST_BUILD,pParent)
{
}
CTestBuildDlg::~CTestBuildDlg()
{
}
void CTestBuildDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1235,m_File);
    DDX_Control(pDX,1236,m_Icon);
}
BOOL CTestBuildDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_File.Init();
    m_File.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    SETTEXTEX st;
    st.codepage=1200;
    st.flags=ST_DEFAULT;
    m_File.SendMessage(EM_SETTEXTEX,(WPARAM)&st,(LPARAM)m_sFile.c_str());
    m_Icon.SetIcon(::LoadIcon(NULL,IDI_WARNING));
    return TRUE;
}
