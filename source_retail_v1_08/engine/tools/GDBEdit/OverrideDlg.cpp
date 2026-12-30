#include "stdafx.h"
#include "OverrideDlg.h"
#include "GDBEdit.h"
#include "GDBEditMgr.h"
#include "UnicodeFileParse.h"
#include "resource.h"

IMPLEMENT_DYNAMIC(COverrideDlg,CDialog)
BEGIN_MESSAGE_MAP(COverrideDlg,CDialog)
    ON_BN_CLICKED(1264,OnBrowseDatabase)
    ON_BN_CLICKED(1222,OnBrowseConstraints)
END_MESSAGE_MAP()
bool COverrideDlg::ValidatePaths()
{
    m_Database.GetWindowText(m_sDatabase);
    DWORD dwAttributes=GetFileAttributes(m_sDatabase);
    if(dwAttributes==INVALID_FILE_ATTRIBUTES)
    {
        FILE* pFile=_wfopen(m_sDatabase,L"w");
        if(!pFile)
        {
            if(!theApp.m_bSilent)
            {
                CString sMessage;
                sMessage.Format(L"The following path is invalid and cannot be used as a target file.\n\n%s",m_sDatabase);
                MessageBox(sMessage,L"Invalid Database Path",MB_ICONHAND);
            }
            return false;
        }
        fclose(pFile);
    }
    m_Constraints.GetWindowText(m_sConstraints);
    dwAttributes=GetFileAttributes(m_sConstraints);
    if(dwAttributes==INVALID_FILE_ATTRIBUTES)
    {
        FILE* pFile=_wfopen(m_sConstraints,L"w");
        if(!pFile)
        {
            if(!theApp.m_bSilent)
            {
                CString sMessage;
                sMessage.Format(L"The following path is invalid and cannot be used as a target file.\n\n%s",m_sConstraints);
                MessageBox(sMessage,L"Invalid Constraints Path",MB_ICONHAND);
            }
            return false;
        }
        fclose(pFile);
    }
    return true;
}
void COverrideDlg::OnBrowseDatabase()
{
    wchar_t szFilter[]=L"Text Files (*.txt)|*.txt|All Files (*.*)|*.*|";
    CString sPath;
    m_Database.GetWindowText(sPath);
    CFileDialog Dlg(FALSE,L"txt",sPath,0x880006,szFilter,this);
    if(Dlg.DoModal()==IDOK)
        m_Database.SetWindowText(Dlg.GetPathName());
}
void COverrideDlg::OnBrowseConstraints()
{
    wchar_t szFilter[]=L"Data Files (*.dat)|*.dat|All Files (*.*)|*.*|";
    CString sPath;
    m_Constraints.GetWindowText(sPath);
    CFileDialog Dlg(FALSE,L"dat",sPath,0x880006,szFilter,this);
    if(Dlg.DoModal()==IDOK)
        m_Constraints.SetWindowText(Dlg.GetPathName());
}
void COverrideDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1263,m_Database);
    DDX_Control(pDX,1221,m_Constraints);
    DDX_Control(pDX,1264,m_BrowseDatabase);
    DDX_Control(pDX,1222,m_BrowseConstraints);
}
int COverrideDlg::DoModal(const wchar_t* szDatabase,const wchar_t* szConstraints)
{
    if(szDatabase)
        m_sDatabase=szDatabase;
    else
        m_sDatabase=theApp.m_GDBEditMgr.GetOverrideDatabasePath();
    if(szConstraints)
        m_sConstraints=szConstraints;
    else
        m_sConstraints=theApp.m_GDBEditMgr.GetOverrideConstraintsPath();
    return CDialog::DoModal();
}
void COverrideDlg::ReadPaths()
{
    CString sKey;
    int i=0;
    sKey.Format(L"File%d",i);
    while(theApp.m_GDBEditMgr.GetSettings().IsKey(L"Override.Database",sKey))
    {
        {
            std::wstring sPath;
            theApp.m_GDBEditMgr.GetSettings().ReadString(L"Override.Database",sKey,sPath);
            m_Database.AddString(sPath.c_str());
        }
        sKey.Format(L"File%d",++i);
    }
    m_Database.SetCurSel(0);
    i=0;
    sKey.Format(L"File%d",i);
    while(theApp.m_GDBEditMgr.GetSettings().IsKey(L"Override.Constraints",sKey))
    {
        {
            std::wstring sPath;
            theApp.m_GDBEditMgr.GetSettings().ReadString(L"Override.Constraints",sKey,sPath);
            m_Constraints.AddString(sPath.c_str());
        }
        sKey.Format(L"File%d",++i);
    }
    m_Constraints.SetCurSel(0);
}
BOOL COverrideDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    ReadPaths();
    if(m_Database.GetCount()<1)
    {
        m_Database.AddString(m_sDatabase);
        m_Database.SetCurSel(0);
    }
    if(m_Constraints.GetCount()<1)
    {
        m_Constraints.AddString(m_sConstraints);
        m_Constraints.SetCurSel(0);
    }
    return TRUE;
}
COverrideDlg::COverrideDlg(CWnd* pParent) : CDialog(IDD_CREATE_OVERRIDE_OUTPUT,pParent)
{
}
COverrideDlg::~COverrideDlg()
{
}
void COverrideDlg::WritePaths()
{
    m_Database.GetWindowText(m_sDatabase);
    for(uint32 i=0;i<m_aDatabasePaths.size();++i)
    {
        if(LTStrIEquals(m_aDatabasePaths[i], m_sDatabase))
        {
            m_aDatabasePaths.erase(m_aDatabasePaths.begin()+i);
            break;
        }
    }
    m_aDatabasePaths.insert(m_aDatabasePaths.begin(),m_sDatabase);
    m_Constraints.GetWindowText(m_sConstraints);
    for(uint32 j=0;j<m_aConstraintsPaths.size();++j)
    {
        if(LTStrIEquals(m_aConstraintsPaths[j], m_sConstraints))
        {
            m_aConstraintsPaths.erase(m_aConstraintsPaths.begin()+j);
            break;
        }
    }
    m_aConstraintsPaths.insert(m_aConstraintsPaths.begin(),m_sConstraints);
    CString sKey;
    for(uint32 i=0;i<min(m_aDatabasePaths.size(),8u);++i)
    {
        sKey.Format(L"File%d",i);
        const wchar_t* szPath = m_aDatabasePaths[i];
        theApp.m_GDBEditMgr.GetSettings().WriteString(L"Override.Database", sKey, szPath);
    }
    for(uint32 j=0;j<min(m_aConstraintsPaths.size(),8u);++j)
    {
        sKey.Format(L"File%d",j);
        const wchar_t* szPath = m_aConstraintsPaths[j];
        theApp.m_GDBEditMgr.GetSettings().WriteString(L"Override.Constraints", sKey, szPath);
    }
    theApp.m_GDBEditMgr.SaveSettings();
}
void COverrideDlg::OnOK()
{
    if(ValidatePaths())
    {
        WritePaths();
        CDialog::OnOK();
    }
}
