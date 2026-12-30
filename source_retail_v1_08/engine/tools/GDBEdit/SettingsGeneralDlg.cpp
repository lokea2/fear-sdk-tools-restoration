#include "stdafx.h"
#include "GDBEdit.h"
#include "ThemeMgr.h"
#include "SettingsGeneralDlg.h"



IMPLEMENT_DYNAMIC(CSettingsGeneralDlg,CPropertyPage)
BEGIN_MESSAGE_MAP(CSettingsGeneralDlg,CPropertyPage)
    ON_CONTROL_RANGE(BN_CLICKED,1074,1079,OnFlag)
END_MESSAGE_MAP()
CSettingsGeneralDlg::CSettingsGeneralDlg() : CPropertyPage(172,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
}
CSettingsGeneralDlg::~CSettingsGeneralDlg()
{
}
void CSettingsGeneralDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1075,m_Expand);
    DDX_Control(pDX,1074,m_OpenLast);
    DDX_Control(pDX,1077,m_SingleActivate);
    DDX_Control(pDX,1076,m_TrackSelect);
    DDX_Control(pDX,1078,m_SingleExpand);
    DDX_Control(pDX,1079,m_Prompt);
}
void CSettingsGeneralDlg::OnFlag(UINT nID)
{
    SetModified(TRUE);
}
BOOL CSettingsGeneralDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    ReadSettings();
    return TRUE;
}
BOOL CSettingsGeneralDlg::OnApply()
{
    WriteSettings();
    theApp.Notify(1, NULL);
    return CPropertyPage::OnApply();
}
bool CSettingsGeneralDlg::ReadSettings()
{
    bool bOpenLast = theApp.GetProfileInt(L"General", L"OpenLast", 1) != 0;
    m_OpenLast.SetCheck(bOpenLast != false);
    bool bExpand = theApp.GetProfileInt(L"General", L"Expand", 1) != 0;
    m_Expand.SetCheck(bExpand != false);
    bool bActivate = theApp.GetProfileInt(L"Tree Control", L"Single.Click.Activate", 1) != 0;
    m_SingleActivate.SetCheck(bActivate != false);
    bool bExpandTree = theApp.GetProfileInt(L"Tree Control", L"Single.Click.Expand", 0) != 0;
    m_SingleExpand.SetCheck(bExpandTree != false);
    bool bTrack = theApp.GetProfileInt(L"Tree Control", L"Track.Select", 1) != 0;
    m_TrackSelect.SetCheck(bTrack != false);
    return true;
}
bool CSettingsGeneralDlg::WriteSettings()
{
    theApp.WriteProfileInt(L"General",L"OpenLast",m_OpenLast.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(L"General",L"Expand",m_Expand.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(L"Tree Control",L"Single.Click.Activate",m_SingleActivate.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(L"Tree Control",L"Single.Click.Expand",m_SingleExpand.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(L"Tree Control",L"Track.Select",m_TrackSelect.GetCheck()==BST_CHECKED);
    if(m_Prompt.GetCheck()==BST_CHECKED)
    {
        theApp.WriteProfileInt(L"Source Control",L"Synchronize.Dialog.Ask",0);
        theApp.WriteProfileInt(L"Source Control",L"WorkOffline.Dialog.ForceAsk",1);
    }
    return true;
}
