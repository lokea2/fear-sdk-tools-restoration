#include "stdafx.h"
#include "resource.h"
#include "ExternalDeletionDlg.h"

IMPLEMENT_DYNAMIC(CExternalDeletionDlg,CDialog)
BEGIN_MESSAGE_MAP(CExternalDeletionDlg,CDialog)
    ON_WM_CLOSE()
    ON_COMMAND(IDYES,OnYes)
    ON_COMMAND(IDNO,OnNo)
END_MESSAGE_MAP()
CExternalDeletionDlg::CExternalDeletionDlg(CWnd* pParent) : CDialog(IDD_EXTERNAL_FILE_DELETION,pParent)
{
    AfxInitRichEdit2();
}
CExternalDeletionDlg::~CExternalDeletionDlg()
{
}
void CExternalDeletionDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1215,m_File);
    DDX_Control(pDX,1214,m_Icon);
}
BOOL CExternalDeletionDlg::OnInitDialog()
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
void CExternalDeletionDlg::OnYes()
{
    EndDialog(IDYES);
}
void CExternalDeletionDlg::OnNo()
{
    EndDialog(IDNO);
}
void CExternalDeletionDlg::OnClose()
{
    EndDialog(IDNO);
}
