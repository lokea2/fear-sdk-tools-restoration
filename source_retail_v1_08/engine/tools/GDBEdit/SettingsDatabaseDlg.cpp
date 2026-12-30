#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "ThemeMgr.h"
#include "SettingsDatabaseDlg.h"




IMPLEMENT_DYNAMIC(CSettingsDatabaseDlg,CPropertyPage)
BEGIN_MESSAGE_MAP(CSettingsDatabaseDlg,CPropertyPage)
    ON_BN_CLICKED(1233,OnGameBuild)
    ON_EN_CHANGE(1199,OnFlag)
    ON_BN_CLICKED(1202,OnUseGameBuild)
END_MESSAGE_MAP()
CSettingsDatabaseDlg::CSettingsDatabaseDlg() : CPropertyPage(246,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
}
CSettingsDatabaseDlg::~CSettingsDatabaseDlg()
{
}
void CSettingsDatabaseDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1233,m_GameBuild);
    DDX_Control(pDX,1199,m_ActiveBuild);
    DDX_Control(pDX,1202,m_UseGameBuild);
}
void CSettingsDatabaseDlg::ReadSettings()
{
    CString sGame;
    sGame.Format(L"%d",theApp.m_GDBEditMgr.GetBuildNumber(NULL));
    m_GameBuild.SetWindowText(sGame);
    CString sActive;
    sActive.Format(L"%d",theApp.m_GDBEditMgr.m_nBuild);
    m_ActiveBuild.SetWindowText(sActive);
    if(theApp.m_dwFlags&0x20)
    {
        m_UseGameBuild.SetCheck(theApp.m_GDBEditMgr.GetSettings().ReadBoolean(L"Database",L"Use.Game.Build")!=0);
        m_UseGameBuild.EnableWindow(TRUE);
    }
    else
    {
        m_UseGameBuild.SetCheck(BST_CHECKED);
        m_UseGameBuild.EnableWindow(FALSE);
    }
}
void CSettingsDatabaseDlg::WriteSettings()
{
    theApp.m_GDBEditMgr.GetSettings().WriteInteger(L"Database",L"Version",theApp.m_GDBEditMgr.m_nVersion);
    CString sBuild;
    m_ActiveBuild.GetWindowText(sBuild);
    theApp.m_GDBEditMgr.GetSettings().WriteInteger(L"Database",L"Active.Build",_wtoi(sBuild));
    theApp.m_GDBEditMgr.SaveSettings();
}
BOOL CSettingsDatabaseDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    CRect rc;
    m_GameBuild.GetWindowRect(&rc);
    m_ActiveBuild.SetWindowPos(NULL,0,0,rc.Width(),rc.Height(),SWP_NOMOVE|SWP_NOZORDER);
    CThemeMgr::DisableTheme(&m_GameBuild);
    ReadSettings();
    return TRUE;
}
BOOL CSettingsDatabaseDlg::OnSetActive()
{
    m_ActiveBuild.EnableWindow((theApp.m_dwFlags&0x20)==0x20);
    m_GameBuild.EnableWindow((theApp.m_dwFlags&0x20)==0x20);
    if(theApp.m_dwFlags&0x20)
    {
        bool bUse = theApp.m_GDBEditMgr.GetSettings().ReadBoolean(L"Database",L"Use.Game.Build");
        m_UseGameBuild.SetCheck(bUse!=0);
        m_UseGameBuild.EnableWindow(TRUE);
        m_ActiveBuild.EnableWindow(!bUse);
    }
    else
    {
        m_UseGameBuild.SetCheck(BST_CHECKED);
        m_UseGameBuild.EnableWindow(FALSE);
    }
    return CPropertyPage::OnSetActive();
}
BOOL CSettingsDatabaseDlg::OnApply()
{
    WriteSettings();
    theApp.Notify(3, NULL);
    return CPropertyPage::OnApply();
}
void CSettingsDatabaseDlg::OnGameBuild()
{
    CString sBuild;
    m_GameBuild.GetWindowText(sBuild);
    m_ActiveBuild.SetWindowText(sBuild);
    SetModified(TRUE);
}
void CSettingsDatabaseDlg::OnFlag()
{
    SetModified(TRUE);
}
void CSettingsDatabaseDlg::OnUseGameBuild()
{
    if(m_UseGameBuild.GetCheck()==BST_CHECKED)
    {
        OnGameBuild();
        m_ActiveBuild.EnableWindow(FALSE);
        theApp.m_GDBEditMgr.GetSettings().WriteBoolean(L"Database",L"Use.Game.Build",true);
    }
    else
    {
        m_ActiveBuild.EnableWindow(TRUE);
        theApp.m_GDBEditMgr.GetSettings().WriteBoolean(L"Database",L"Use.Game.Build",false);
    }
    SetModified(TRUE);
}
