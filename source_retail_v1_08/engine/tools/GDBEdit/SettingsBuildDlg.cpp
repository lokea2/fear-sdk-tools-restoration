#include "stdafx.h"
#include "GDBEdit.h"
#include "ThemeMgr.h"
#include "SettingsBuildDlg.h"



IMPLEMENT_DYNAMIC(CSettingsBuildDlg,CPropertyPage)
BEGIN_MESSAGE_MAP(CSettingsBuildDlg,CPropertyPage)
    ON_CONTROL_RANGE(BN_CLICKED,1231,1232,OnFlag)
    ON_CONTROL_RANGE(BN_CLICKED,1202,1203,OnFlag)
END_MESSAGE_MAP()
CSettingsBuildDlg::CSettingsBuildDlg() : CPropertyPage(233,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
}
CSettingsBuildDlg::~CSettingsBuildDlg()
{
}
void CSettingsBuildDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1202,m_GameBuild);
    DDX_Control(pDX,1203,m_ForceSave);
}
void CSettingsBuildDlg::OnFlag(UINT nID)
{
    SetModified(TRUE);
}
BOOL CSettingsBuildDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    ReadSettings();
    return TRUE;
}
BOOL CSettingsBuildDlg::OnApply()
{
    WriteSettings();
    theApp.Notify(2, NULL);
    return CPropertyPage::OnApply();
}
void CSettingsBuildDlg::ReadSettings()
{
    if (!(theApp.m_dwFlags & OPTION_ALL_BUILDS))
        CheckRadioButton(1231, 1232, 1231);
    else
        CheckRadioButton(1231, 1232, 1232);
    if(theApp.GetProfileInt(L"Build",L"Default.Game.Build",1))
        m_GameBuild.SetCheck(BST_CHECKED);
    if(theApp.GetProfileInt(L"Build",L"Force.Save",1))
        m_ForceSave.SetCheck(BST_CHECKED);
}
void CSettingsBuildDlg::WriteSettings()
{
    if (GetCheckedRadioButton(1231, 1232) == 1231)
        theApp.WriteProfileInt(L"Build", L"User.Interface", 0);
    else
        theApp.WriteProfileInt(L"Build", L"User.Interface", 1);
    theApp.WriteProfileInt(L"Build",L"Default.Game.Build",m_GameBuild.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(L"Build",L"Force.Save",m_ForceSave.GetCheck()==BST_CHECKED);
}
