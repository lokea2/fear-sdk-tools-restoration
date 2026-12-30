#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "resource.h"
#include "FileFilter.h"
#include "ThemeMgr.h"
#include "BuildDlg.h"
#include "WarningAdvancedSettingsDlg.h"



IMPLEMENT_DYNAMIC(CBuildDlg, CDialog)
BEGIN_MESSAGE_MAP(CBuildDlg,CDialog)
    ON_BN_CLICKED(1219,OnBrowse)
    ON_BN_CLICKED(3,OnAdvanced)
    ON_BN_CLICKED(1224,OnActiveBuild)
    ON_BN_CLICKED(1225,OnGameBuild)
    ON_EN_KILLFOCUS(1223,OnBuildFocus)
    ON_CONTROL_RANGE(BN_CLICKED,1226,1227,OnLocation)
    ON_CONTROL_RANGE(BN_CLICKED,1228,1231,OnAdvancedFlag)
END_MESSAGE_MAP()
CBuildDlg::CBuildDlg(CWnd* pParent) : CDialog(IDD_COMPILE,pParent)
{
    AfxInitRichEdit2();
}
CBuildDlg::~CBuildDlg()
{
}
void CBuildDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1220,m_File);
    DDX_Control(pDX,1219,m_Browse);
    DDX_Control(pDX,1228,m_Sync);
    DDX_Control(pDX,3,m_Advanced);
    DDX_Control(pDX,1221,m_Divider);
    DDX_Control(pDX,1224,m_ActiveBuild);
    DDX_Control(pDX,1225,m_GameBuild);
    DDX_Control(pDX,1223,m_Build);
    DDX_Control(pDX,1229,m_Submit);
    DDX_Control(pDX,1230,m_Save);
    DDX_Control(pDX,1231,m_DisplayModified);
}
int CBuildDlg::DoModal(DWORD dwFlags,int nBuild,LPCTSTR pszFile)
{
    m_dwFlags = dwFlags;
    m_nBuild = nBuild;
    if (pszFile)
        m_sFile = pszFile;
    else
        m_sFile = theApp.m_GDBEditMgr.m_sPackedFile.c_str();
    return CDialog::DoModal();
}
void CBuildDlg::OnBrowse()
{
    std::wstring sFilter;
    BuildFileFilter(sFilter,2,eFileFilter_GameDatabasePacked,eFileFilter_All);
    CString sFile;
    m_File.GetWindowText(sFile);
    CFileDialog dlg(FALSE,L"Gamdb00p",sFile,0x880006,sFilter.c_str(),this);
    if(dlg.DoModal() == IDOK)
        m_File.SetWindowText(dlg.GetPathName());
}
void CBuildDlg::OnAdvanced()
{
    if(m_bAdvanced)
    {
        SetWindowPos(NULL,0,0,m_rcSimple.Width(),m_rcSimple.Height(),SWP_NOMOVE|SWP_NOZORDER);
        m_Advanced.SetWindowText(L"Advanced >");
    }
    else
    {
        SetWindowPos(NULL,0,0,m_rcFull.Width(),m_rcFull.Height(),SWP_NOMOVE|SWP_NOZORDER);
        m_Advanced.SetWindowText(L"< Hide");
    }
    m_bAdvanced = !m_bAdvanced;
}
bool CBuildDlg::ConfirmAdvanced()
{
    CWarningAdvancedSettingsDlg dlg;
    return dlg.DoModal() == IDOK;
}
void CBuildDlg::OnActiveBuild()
{
    if(ConfirmAdvanced())
    {
        CString sBuild;
        sBuild.Format(L"%d",theApp.m_GDBEditMgr.m_nBuild);
        m_Build.SetWindowText(sBuild);
    }
}
void CBuildDlg::OnGameBuild()
{
    if(ConfirmAdvanced())
    {
        CString sBuild;
        sBuild.Format(L"%d",theApp.m_GDBEditMgr.GetBuildNumber(NULL));
        m_Build.SetWindowText(sBuild);
    }
}
BOOL CBuildDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    GetWindowRect(&m_rcFull);
    ScreenToClient(&m_rcFull);
    m_Divider.GetWindowRect(&m_rcSimple);
    ScreenToClient(&m_rcSimple);
    m_rcSimple.left = m_rcFull.left;
    m_rcSimple.right = m_rcFull.right;
    m_rcSimple.top = m_rcFull.top;
    m_bAdvanced = true;
    OnAdvanced();
    CThemeMgr::DisableTheme(&m_ActiveBuild);
    CThemeMgr::DisableTheme(&m_GameBuild);
    CRect Rect;
    m_ActiveBuild.GetWindowRect(&Rect);
    m_Build.SetWindowPos(NULL,0,0,Rect.Width(),Rect.Height(),SWP_NOMOVE|SWP_NOZORDER);
    CString sActive;
    sActive.Format(L"%d",theApp.m_GDBEditMgr.m_nBuild);
    m_ActiveBuild.SetWindowText(sActive);
    CString sGame;
    sGame.Format(L"%d",theApp.m_GDBEditMgr.GetBuildNumber(NULL));
    m_GameBuild.SetWindowText(sGame);
    if(theApp.GetProfileInt(L"Build",L"Force.Save",1))
        m_dwFlags |= 8;
    if(m_nBuild == -1)
    {
        if(theApp.GetProfileInt(L"Build",L"Default.Game.Build",1))
            m_nBuild = theApp.m_GDBEditMgr.GetBuildNumber(NULL);
        else
            m_nBuild = theApp.m_GDBEditMgr.m_nBuild;
    }
    CString sBuild;
    sBuild.Format(L"%d",m_nBuild);
    m_Build.SetWindowText(sBuild);
    if(m_dwFlags & 1)
    {
        CheckRadioButton(1226,1227,1227);
        m_nLocation=1227;
    }
    else
    {
        CheckRadioButton(1226,1227,1226);
        m_nLocation=1226;
    }
    if(m_dwFlags&8) m_Save.SetCheck(BST_CHECKED);
    if(m_dwFlags&2) m_Sync.SetCheck(BST_CHECKED);
    if(m_dwFlags&4) m_Submit.SetCheck(BST_CHECKED);
    if((theApp.m_dwFlags&OPTION_ALL_BUILDS) && (m_dwFlags&16)) m_DisplayModified.SetCheck(BST_CHECKED);
    else if(!(theApp.m_dwFlags&OPTION_ALL_BUILDS)) m_DisplayModified.ShowWindow(SW_HIDE);
    LoadSettings();
    if(m_dwFlags & 0x10000)
        m_File.SetWindowText(m_sFile);
    if(m_File.GetCount()<1)
    {
        m_File.AddString(m_sFile);
        m_File.SetCurSel(0);
    }
    return TRUE;
}
void CBuildDlg::LoadSettings()
{
    CString sKey;
    int i=0;
    sKey.Format(L"File%d",i);
    for(;theApp.m_GDBEditMgr.GetSettings().IsKey(L"Build",sKey);sKey.Format(L"File%d",++i))
    {
        std::wstring sFile;
        theApp.m_GDBEditMgr.GetSettings().ReadString(L"Build",sKey,sFile);
        m_Files.push_back(sFile.c_str());
        m_File.AddString(sFile.c_str());
    }
    m_File.SetCurSel(0);
    if((theApp.m_dwFlags&OPTION_ALL_BUILDS) && theApp.GetProfileInt(L"Build",L"Display.Modified",0))
        m_DisplayModified.SetCheck(BST_CHECKED);
}
void CBuildDlg::OnBuildFocus()
{
    ConfirmAdvanced();
}
void CBuildDlg::OnLocation(UINT nID)
{
    if(!ConfirmAdvanced()) CheckRadioButton(1226,1227,m_nLocation);
    else m_nLocation=nID;
}
void CBuildDlg::OnAdvancedFlag(UINT nID)
{
    if(!ConfirmAdvanced())
    {
        if(((CButton*)GetDlgItem(nID))->GetCheck()==BST_CHECKED)
            ((CButton*)GetDlgItem(nID))->SetCheck(BST_UNCHECKED);
        else
            ((CButton*)GetDlgItem(nID))->SetCheck(BST_CHECKED);
    }
}
void CBuildDlg::WriteSettings()
{
    m_File.GetWindowText(m_sFile);
    for(unsigned int i=0;i<m_Files.size();++i)
    {
        if(LTStrIEquals(m_Files[i].c_str(),m_sFile))
        {
            m_Files.erase(m_Files.begin()+i);
            break;
        }
    }
    m_Files.insert(m_Files.begin(), 1, (const wchar_t*)m_sFile);
    CString sKey;
    for(unsigned int i=0;i<min(m_Files.size(),8u);++i)
    {
        sKey.Format(L"File%d",i);
        const wchar_t* szFile = m_Files[i].c_str();
        theApp.m_GDBEditMgr.GetSettings().WriteString(L"Build",sKey,szFile);
    }
    theApp.m_GDBEditMgr.SaveSettings();
    if (m_Sync.GetCheck() == BST_CHECKED)
        m_dwFlags |= 2;
    else
        m_dwFlags &= ~2;
    if (m_Submit.GetCheck() == BST_CHECKED)
        m_dwFlags |= 4;
    else
        m_dwFlags &= ~4;
    if (m_Save.GetCheck() == BST_CHECKED)
        m_dwFlags |= 8;
    else
        m_dwFlags &= ~8;
    if (m_DisplayModified.GetCheck() == BST_CHECKED)
        m_dwFlags |= 16;
    else
        m_dwFlags &= ~16;
    UINT nLocation = GetCheckedRadioButton(1226,1227);
    switch(nLocation)
    {
    case 1226: m_dwFlags &= ~1; break;
    case 1227: m_dwFlags |= 1; break;
    }
    CString sBuild;
    m_Build.GetWindowText(sBuild);
    m_nBuild = _wtoi(sBuild);
    theApp.WriteProfileInt(L"Build",L"Display.Modified",m_DisplayModified.GetCheck()==BST_CHECKED);
}
void CBuildDlg::OnOK()
{
    WriteSettings();
    CDialog::OnOK();
}
