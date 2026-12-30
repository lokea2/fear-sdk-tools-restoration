#include "stdafx.h"
#include <atlbase.h>
#include <atlsafe.h>
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"
#include "ThemeMgr.h"
#include "PropertiesSourceControlDlg.h"

IMPLEMENT_DYNAMIC(CPropertiesSourceControlDlg, CPropertyPage)
BEGIN_MESSAGE_MAP(CPropertiesSourceControlDlg, CPropertyPage)
    ON_BN_CLICKED(1178, OnMenu)
    ON_BN_CLICKED(1177, OnHistory)
END_MESSAGE_MAP()
CPropertiesSourceControlDlg::CPropertiesSourceControlDlg(CGDBEditRecord* pObject) : CPropertyPage(225,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
    m_pObject = pObject;
}
CPropertiesSourceControlDlg::~CPropertiesSourceControlDlg()
{
}
void CPropertiesSourceControlDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 1047, m_Path);
    DDX_Control(pDX, 1174, m_Status);
    DDX_Control(pDX, 1172, m_Users);
    DDX_Control(pDX, 1175, m_Comment);
    DDX_Control(pDX, 1178, m_Menu);
    DDX_Control(pDX, 1173, m_History);
    DDX_Control(pDX, 1177, m_HistoryButton);
}
BOOL CPropertiesSourceControlDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    m_Path.Init();
    m_Status.Init();
    m_Comment.Init();
    m_Path.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Status.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Comment.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_HistoryButton.SendMessage(WM_SETFONT, (WPARAM)GetStockObject(SYSTEM_FONT), TRUE);
    m_Menu.SendMessage(WM_SETFONT, (WPARAM)GetStockObject(SYSTEM_FONT), TRUE);
    m_Users.InsertColumn(0, L"User", LVCFMT_LEFT, 100);
    m_Users.InsertColumn(1, L"Comment", LVCFMT_LEFT, 256);
    m_Users.SetExtendedStyle(LVS_EX_FULLROWSELECT);
    m_History.InsertColumn(0, L"Version", LVCFMT_LEFT, 60);
    m_History.InsertColumn(1, L"User", LVCFMT_LEFT, 56);
    m_History.InsertColumn(2, L"Comment", LVCFMT_LEFT, 85);
    m_History.InsertColumn(3, L"Date", LVCFMT_LEFT, 140);
    m_History.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
    LoadProperties();
    m_Tip.Create(this);
    m_Tip.Activate(TRUE);
    m_Tip.AddTool(&m_HistoryButton, L"Display History Dialog");
    m_Tip.AddTool(&m_Menu, L"Display Source Control Menu");
    return FALSE;
}
bool CPropertiesSourceControlDlg::LoadProperties()
{
    if (!m_pObject) return false;
    SETTEXTEX Text;
    if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL)) return false;
    CGDBEditSourceControl& Control = theApp.m_GDBEditMgr.GetSourceControl();
    ISourceControlProviderPtr pProvider = Control.GetProvider();
    if (pProvider == NULL) return false;
    try
    {
        CComBSTR sServer;
        pProvider->MapPathLocalToServer(m_pObject->GetFileName(), &sServer);
        Text.codepage=1200;
        Text.flags=ST_DEFAULT;
        m_Path.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(sServer));
        DWORD dwSupport=0;
        pProvider->GetSupportFlags(&dwSupport);
        if (dwSupport & eSupportFlags_LaunchServerFile) m_Menu.EnableWindow(TRUE);
        if (dwSupport & eSupportFlags_HistoryDialog) m_HistoryButton.EnableWindow(TRUE);
        const wchar_t* aStatus[]={L"Checked in",L"Checked out for edit",L"Not under source control",
            L"Checked out by another user",L"Checked out by you and other users",L"Checked out by multiple other users",
            L"Checked out for delete",L"Imported/Created",L"Imported/Created, Checked out for edit"};
        Text.codepage = 1200;
        Text.flags = ST_DEFAULT;
        try
        {
            DWORD dwStatus;
            pProvider->GetFileStatus((const wchar_t*)sServer,&dwStatus);
            int nStatus=0;
            if(dwStatus&0x10000)
            {
                if(Control.GetCheckOut(m_pObject)!=3)
                {
                    if(dwStatus&8) nStatus=8;
                    else nStatus=1;
                }
                else nStatus=6;
            }
            else if(dwStatus&0x20000) nStatus=3;
            else if(dwStatus&8) nStatus=7;
            m_Status.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)aStatus[nStatus]);
        }
        catch(_com_error&)
        {
            m_Status.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)L"Checked in");
        }
        try
        {
            CComBSTR sComment;
            pProvider->GetLatestVersionComment((const wchar_t*)sServer,&sComment);
            Text.codepage=1200;
            Text.flags=ST_DEFAULT;
            m_Comment.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)sComment);
        }
        catch(_com_error&)
        {
        }
        SAFEARRAY* pCheckOutUsers=NULL;
        pProvider->GetAllCheckOutUsers((const wchar_t*)sServer,&pCheckOutUsers);
        if(pCheckOutUsers)
        {
            CComSafeArray<BSTR> Users;
            Users.Attach(pCheckOutUsers);
            for(int i=0;i<(int)Users.GetCount();++i)
            {
                int nItem=m_Users.InsertItem(0,(const wchar_t*)Users.GetAt(i));
                try
                {
                    CComBSTR sUserComment;
                    pProvider->GetCheckOutComment((const wchar_t*)sServer,(const wchar_t*)Users.GetAt(i),&sUserComment);
                    m_Users.SetItemText(nItem,1,sUserComment);
                }
                catch(_com_error&)
                {
                }
            }
            Users.Detach();
            SafeArrayDestroy(pCheckOutUsers);
        }
        try
        {
            SAFEARRAY* pNames = NULL;
            SAFEARRAY* pUsers = NULL;
            SAFEARRAY* pComments = NULL;
            SAFEARRAY* pDates = NULL;
            pProvider->GetHistoryVersions((const wchar_t*)sServer,&pNames,&pComments,&pUsers,&pDates);
            if(pNames)
            {
                CComSafeArray<BSTR> Names;
                CComSafeArray<BSTR> Comments;
                CComSafeArray<BSTR> Users;
                CComSafeArray<DATE,VT_DATE> Dates;
                Names.Attach(pNames);
                Comments.Attach(pComments);
                Users.Attach(pUsers);
                Dates.Attach(pDates);
                std::wstring sDateTime;
                for(int i=0;i<(int)Names.GetCount();++i)
                {
                    int nItem=m_History.InsertItem(0,(const wchar_t*)Names.GetAt(i));
                    m_History.SetItemText(nItem,1,(const wchar_t*)Users.GetAt(i));
                    m_History.SetItemText(nItem,2,(const wchar_t*)Comments.GetAt(i));
                    UDATE Date;
                    FILETIME FileTime,LocalFileTime;
                    wchar_t szDate[300],szTime[300];
                    VarUdateFromDate(Dates.GetAt(i),0,&Date);
                    SystemTimeToFileTime(&Date.st,&FileTime);
                    FileTimeToLocalFileTime(&FileTime,&LocalFileTime);
                    FileTimeToSystemTime(&LocalFileTime,&Date.st);
                    GetDateFormat(LOCALE_USER_DEFAULT,DATE_SHORTDATE,&Date.st,NULL,szDate,300);
                    GetTimeFormat(LOCALE_USER_DEFAULT,0,&Date.st,NULL,szTime,300);
                    sDateTime=szDate;
                    sDateTime+=L" ";
                    sDateTime+=szTime;
                    m_History.SetItemText(nItem,3,sDateTime.c_str());
                }
                Names.Detach();
                Comments.Detach();
                Users.Detach();
                Dates.Detach();
            }
            if (pNames) SafeArrayDestroy(pNames);
            if (pComments) SafeArrayDestroy(pComments);
            if (pUsers) SafeArrayDestroy(pUsers);
            if (pDates) SafeArrayDestroy(pDates);
        }
        catch(_com_error&)
        {
        }
    }
    catch(_com_error&)
    {
    }
    return true;
}
void CPropertiesSourceControlDlg::OnMenu()
{
    ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if (pProvider == NULL)
        return;
    try
    {
        CComBSTR sServer;
        pProvider->MapPathLocalToServer(m_pObject->GetFileName(), &sServer);
        HMENU hMenu = NULL;
        pProvider->CreateMenu((const wchar_t*)sServer, 1000, (void**)&hMenu);
        CRect Rect;
        m_Menu.GetWindowRect(&Rect);
        UINT nCommand = ::TrackPopupMenu(hMenu, TPM_VERTICAL | TPM_RETURNCMD, Rect.left, Rect.bottom, 0, GetSafeHwnd(), NULL);
        if (nCommand) pProvider->ExecuteMenuCommand((const wchar_t*)sServer, nCommand);
        DestroyMenu(hMenu);
    }
    catch(_com_error&)
    {
    }
}
void CPropertiesSourceControlDlg::OnHistory()
{
    ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if (pProvider == NULL)
        return;
    try
    {
        CComBSTR sServer;
        pProvider->MapPathLocalToServer(m_pObject->GetFileName(), &sServer);
        pProvider->DisplayHistoryDialog((const wchar_t*)sServer);
    }
    catch(_com_error&)
    {
    }
}
BOOL CPropertiesSourceControlDlg::PreTranslateMessage(MSG* pMsg)
{
    if (IsWindow(m_Tip.GetSafeHwnd())) m_Tip.RelayEvent(pMsg);
    return CPropertyPage::PreTranslateMessage(pMsg);
}
