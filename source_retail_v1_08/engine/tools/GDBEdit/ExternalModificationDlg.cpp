#include "stdafx.h"
#include "resource.h"
#include "ExternalModificationDlg.h"

IMPLEMENT_DYNAMIC(CExternalModificationDlg,CDialog)
BEGIN_MESSAGE_MAP(CExternalModificationDlg,CDialog)
    ON_WM_CLOSE()
    ON_COMMAND(IDYES,OnYes)
    ON_COMMAND(IDNO,OnNo)
END_MESSAGE_MAP()
CExternalModificationDlg::CExternalModificationDlg(CWnd* pParent) : CDialog(IDD_EXTERNAL_FILE_MODIFICATION,pParent)
{
    AfxInitRichEdit2();
}
CExternalModificationDlg::~CExternalModificationDlg()
{
}
void CExternalModificationDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1213,m_File);
    DDX_Control(pDX,1212,m_Icon);
}
BOOL CExternalModificationDlg::OnInitDialog()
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
void CExternalModificationDlg::OnYes()
{
    EndDialog(IDYES);
}
void CExternalModificationDlg::OnNo()
{
    EndDialog(IDNO);
}
BOOL CExternalModificationDlg::PreTranslateMessage(MSG* pMsg)
{
    if(pMsg->message==1104)
        return TRUE;
    return CDialog::PreTranslateMessage(pMsg);
}
void CExternalModificationDlg::OnClose()
{
    EndDialog(IDNO);
}
