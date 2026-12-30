#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"
#include "ThemeMgr.h"
#include "PropertiesRecordDlg.h"

IMPLEMENT_DYNAMIC(CPropertiesRecordDlg, CPropertyPage)
BEGIN_MESSAGE_MAP(CPropertiesRecordDlg, CPropertyPage)
    ON_EN_CHANGE(1057, OnChanged)
    ON_BN_CLICKED(1176, OnBrowse)
    ON_BN_CLICKED(1175, OnParent)
    ON_LBN_DBLCLK(1061, OnChild)
END_MESSAGE_MAP()
CPropertiesRecordDlg::CPropertiesRecordDlg(CGDBEditRecord* pObject) : CPropertyPage(178,0,(DWORD)0x34)
{
    InitCommonControls();
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
    m_pObject = pObject;
}
CPropertiesRecordDlg::~CPropertiesRecordDlg()
{
}
void CPropertiesRecordDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 1045, m_Name);
    DDX_Control(pDX, 1057, m_Comment);
    DDX_Control(pDX, 1046, m_Parent);
    DDX_Control(pDX, 1061, m_Children);
    DDX_Control(pDX, 1173, m_Path);
    DDX_Control(pDX, 1176, m_Browse);
    DDX_Control(pDX, 1175, m_OpenParent);
}
BOOL CPropertiesRecordDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    m_Name.Init();
    m_Comment.Init();
    m_Parent.Init();
    m_Path.Init();
    m_Name.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Comment.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Parent.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Path.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Comment.SetEventMask(ENM_CHANGE);
    m_Browse.SendMessage(WM_SETFONT, (WPARAM)GetStockObject(SYSTEM_FONT), TRUE);
    m_OpenParent.SendMessage(WM_SETFONT, (WPARAM)GetStockObject(SYSTEM_FONT), TRUE);
    LoadProperties();
    m_Tip.Create(this);
    m_Tip.Activate(TRUE);
    m_Tip.AddTool(&m_Browse, L"Find Local File");
    m_Tip.AddTool(&m_OpenParent, L"Open Referencer Record");
    return FALSE;
}
bool CPropertiesRecordDlg::LoadProperties()
{
    if (!m_pObject) return false;
    SETTEXTEX Text;
    std::wstring sPath;
    theApp.m_GDBEditMgr.GetRecordPath(m_pObject, sPath);
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Name.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(sPath.c_str()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Comment.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetComment()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    if (*m_pObject->GetFileName())
    {
        m_Path.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetFileName()));
        m_Browse.EnableWindow();
    }
    else
    {
        m_Path.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)L"-- not saved --");
    }
    if (m_pObject->GetParentRecord())
    {
        std::wstring sParent;
        theApp.m_GDBEditMgr.GetRecordPath(m_pObject->GetParentRecord(), sParent);
        Text.codepage=1200;
        Text.flags=ST_DEFAULT;
        m_Parent.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(sParent.c_str()));
        m_OpenParent.EnableWindow();
    }
    std::wstring sChild;
    for (uint32 i = 0; i < m_pObject->m_aChildren.size(); ++i)
    {
        theApp.m_GDBEditMgr.GetRecordPath(m_pObject->m_aChildren[i], sChild);
        int nItem = m_Children.AddString(sChild.c_str());
        m_Children.SetItemDataPtr(nItem, m_pObject->m_aChildren[i]);
    }
    return true;
}
BOOL CPropertiesRecordDlg::OnApply()
{
    std::wstring sText;
    GetText(m_Comment, sText);
    m_pObject->SetComment(sText.c_str());
    return CPropertyPage::OnApply();
}
void CPropertiesRecordDlg::OnChanged()
{
    SetModified(TRUE);
}
void CPropertiesRecordDlg::OnBrowse()
{
    if (*m_pObject->GetFileName())
    {
        std::wstring sCommand(L"/n,/select,\"");
        sCommand += m_pObject->GetFileName();
        sCommand += L"\"";
        ShellExecute(AfxGetMainWnd()->GetSafeHwnd(),NULL,L"explorer.exe",sCommand.c_str(),NULL,SW_SHOWNORMAL);
    }
}
void CPropertiesRecordDlg::OnParent()
{
    if (m_pObject->GetParentRecord()) ((CMainFrame*)AfxGetMainWnd())->OpenRecord(m_pObject->GetParentRecord(), true);
}
void CPropertiesRecordDlg::OnChild()
{
    int nItem = m_Children.GetCurSel();
    if (nItem != LB_ERR)
    {
        CGDBEditRecord* pRecord = (CGDBEditRecord*)m_Children.GetItemDataPtr(nItem);
        if (pRecord) ((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
    }
}
BOOL CPropertiesRecordDlg::PreTranslateMessage(MSG* pMsg)
{
    if (IsWindow(m_Tip.GetSafeHwnd())) m_Tip.RelayEvent(pMsg);
    return CPropertyPage::PreTranslateMessage(pMsg);
}
void CPropertiesRecordDlg::GetText(CRichEditCtrl& Ctrl,std::wstring& sText)
{
    GETTEXTLENGTHEX Length;
    Length.codepage=1200;
    Length.flags=GTL_DEFAULT;
    DWORD nBytes=2*Ctrl.SendMessage(EM_GETTEXTLENGTHEX,(WPARAM)&Length)+2;
    char* szText=new char[nBytes];
    GETTEXTEX Text = { 0 };
    Text.cb = nBytes;
    Text.codepage = 1200;
    Text.flags = GT_DEFAULT;
    Ctrl.SendMessage(EM_GETTEXTEX,(WPARAM)&Text,(LPARAM)szText);
    sText=(const wchar_t*)szText;
    delete [] szText;
}
