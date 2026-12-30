#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"
#include "ThemeMgr.h"
#include "PropertiesSchemaDlg.h"

IMPLEMENT_DYNAMIC(CPropertiesSchemaDlg, CPropertyPage)
BEGIN_MESSAGE_MAP(CPropertiesSchemaDlg, CPropertyPage)
    ON_EN_CHANGE(1042, OnChanged)
    ON_BN_CLICKED(1268, OnBrowse)
END_MESSAGE_MAP()
CPropertiesSchemaDlg::CPropertiesSchemaDlg(CGDBEditSchema* pObject) : CPropertyPage(177,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
    m_pObject = pObject;
}
CPropertiesSchemaDlg::~CPropertiesSchemaDlg()
{
}
void CPropertiesSchemaDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 1041, m_Name);
    DDX_Control(pDX, 1043, m_Parent);
    DDX_Control(pDX, 1042, m_Help);
    DDX_Control(pDX, 1044, m_Path);
    DDX_Control(pDX, 1268, m_Browse);
}
BOOL CPropertiesSchemaDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    m_Name.Init();
    m_Parent.Init();
    m_Help.Init();
    m_Path.Init();
    m_Name.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Parent.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Help.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Path.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Help.SetEventMask(ENM_CHANGE);
    m_Browse.SendMessage(WM_SETFONT, (WPARAM)GetStockObject(SYSTEM_FONT), TRUE);
    LoadProperties();
    m_Tip.Create(this);
    m_Tip.Activate(TRUE);
    m_Tip.AddTool(&m_Browse, L"Find Local File");
    return FALSE;
}
bool CPropertiesSchemaDlg::LoadProperties()
{
    if (!m_pObject) return false;
    SETTEXTEX Text;
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Name.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetName()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Parent.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetParentName()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Help.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetHelpText()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    if (*m_pObject->GetFileName())
    {
        m_Path.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetFileName()));
        m_Browse.EnableWindow();
    }
    else
    {
        m_Path.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)L"[Unknown]");
    }
    if (*m_pObject->GetParentName() && !m_pObject->m_pParent)
    {
        CString sParent;
        sParent.Format(L"%s (NOT FOUND)", m_pObject->GetParentName());
        m_Parent.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(sParent));
    }
    return true;
}
void CPropertiesSchemaDlg::OnChanged()
{
    SetModified(TRUE);
}
void CPropertiesSchemaDlg::OnBrowse()
{
    if (*m_pObject->GetFileName())
    {
        std::wstring sCommand(L"/n,/select,\"");
        sCommand += m_pObject->GetFileName();
        sCommand += L"\"";
        ShellExecute(AfxGetMainWnd()->GetSafeHwnd(),NULL,L"explorer.exe",sCommand.c_str(),NULL,SW_SHOWNORMAL);
    }
}
BOOL CPropertiesSchemaDlg::PreTranslateMessage(MSG* pMsg)
{
    if (IsWindow(m_Tip.GetSafeHwnd())) m_Tip.RelayEvent(pMsg);
    return CPropertyPage::PreTranslateMessage(pMsg);
}
BOOL CPropertiesSchemaDlg::OnApply()
{
    return CPropertyPage::OnApply();
}
