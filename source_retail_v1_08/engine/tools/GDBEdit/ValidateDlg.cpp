#include "stdafx.h"
#include "resource.h"
#include "GDBEdit.h"
#include "ValidateDlg.h"
#include "GDBEditRecord.h"
#include "GDBEditType.h"

#include "MainFrm.h"
#include "ClipboardUtils.h"

IMPLEMENT_DYNAMIC(CValidateDlg,CDialog)
BEGIN_MESSAGE_MAP(CValidateDlg,CDialog)
    ON_WM_SIZE()
    ON_BN_CLICKED(1069,OnScan)
    ON_NOTIFY(LVN_ITEMACTIVATE,1068,OnOpen)
    ON_NOTIFY(LVN_DELETEITEM,1068,OnItemChanging)
    ON_NOTIFY(HDN_ITEMCLICK,0,OnColumnClick)
    ON_WM_DESTROY()
    ON_BN_CLICKED(1262,OnSave)
    ON_BN_CLICKED(1263,OnCopy)
    ON_WM_SIZING()
END_MESSAGE_MAP()
CValidateDlg::CValidateDlg(CWnd* pParent) : CDialog(IDD_VALIDATE,pParent)
{
    //Note: m_nWidth and m_nBuild are not initialised here (as in the original)
    theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify,this);
}
CValidateDlg::~CValidateDlg()
{
    theApp.m_GDBEditMgr.RemoveNotify(OnDatabaseNotify,this);
}
void CValidateDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1067,m_Grip);
    DDX_Control(pDX,1068,m_List);
    DDX_Control(pDX,1069,m_Scan);
    DDX_Control(pDX,1262,m_Save);
    DDX_Control(pDX,1263,m_Copy);
    DDX_Control(pDX,2,m_Close);
}
bool CValidateDlg::BuildImages()
{
    m_Images.DeleteImageList();
    m_Images.Create(16,16,ILC_COLOR24|ILC_MASK,2,0);
    m_Images.SetBkColor(GetSysColor(COLOR_WINDOW));
    HICON hWarning = (HICON)LoadImage(NULL,IDI_WARNING,IMAGE_ICON,16,16,LR_SHARED);
    HICON hError = (HICON)LoadImage(NULL,IDI_ERROR,IMAGE_ICON,16,16,LR_SHARED);
    if(hWarning)
        m_Images.Add(hWarning);
    if(hError)
        m_Images.Add(hError);
    return true;
}
void CValidateDlg::OnItemChanging(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult = 0;
}
int CValidateDlg::DoModal(CValidationCore* pVCore,int nBuild)
{
    m_nBuild = nBuild;
    m_VCore.Clear();
    m_VCore = *pVCore;
    return CDialog::DoModal();
}
void CValidateDlg::PopulateList(CValidationCore* pVCore)
{
#line 272
    LTASSERT(pVCore,"CValidateDlg::PopulateList");
    if(pVCore != &m_VCore)
    {
        m_VCore.Clear();
        m_VCore = *pVCore;
    }
    m_List.DeleteAllItems();
    std::wstring sPath;
    const wchar_t* pszSeverity[] = {L"Warning",L"Critical"};
    CString sAttrib;
    uint32 nResults = m_VCore.m_Results.size();
    for (uint32 i = 0; i < nResults; ++i)
    {
        int nItem = m_List.InsertItem(m_List.GetItemCount(),pszSeverity[m_VCore.m_Results[i].m_nSeverity],m_VCore.m_Results[i].m_nSeverity);
        m_List.SetItemText(nItem,1,m_VCore.m_Results[i].m_sError.c_str());
        m_List.SetItemText(nItem,6,m_VCore.m_Results[i].m_sDescription.c_str());
        m_List.SetItemData(nItem,i);
        if(m_VCore.m_Results[i].m_pAttrib)
        {
            theApp.m_GDBEditMgr.GetRecordPath(m_VCore.m_Results[i].m_pAttrib->GetParentRecord(),sPath);
            m_List.SetItemText(nItem,2,static_cast<CGDBEditType*>(m_VCore.m_Results[i].m_pAttrib)->GetDisplayTypeName());
            m_VCore.m_Results[i].m_pAttrib->GetFullName(sAttrib,L".");
            m_List.SetItemText(nItem,4,sAttrib);
            m_List.SetItemText(nItem,3,sPath.c_str());
            CString sValue;
            sValue.Format(L"%d",m_VCore.m_Results[i].m_nValue+1);
            m_List.SetItemText(nItem,5,sValue);
        }
    }
}
BOOL CValidateDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    BuildImages();
    m_Copy.SetIcon((HICON)LoadImage(AfxGetInstanceHandle(),MAKEINTRESOURCE(270),IMAGE_ICON,16,16,0));
    m_Save.SetIcon((HICON)LoadImage(AfxGetInstanceHandle(),MAKEINTRESOURCE(269),IMAGE_ICON,16,16,0));
    m_Close.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Scan.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Grip.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_List.InsertColumn(0,L"",LVCFMT_CENTER,20);
    m_List.InsertColumn(1,L"Error",LVCFMT_LEFT,150);
    m_List.InsertColumn(2,L"Type",LVCFMT_LEFT,100);
    m_List.InsertColumn(3,L"Record",LVCFMT_LEFT,250);
    m_List.InsertColumn(4,L"Attribute",LVCFMT_LEFT,100);
    m_List.InsertColumn(5,L"Value",LVCFMT_LEFT,50);
    m_List.InsertColumn(6,L"Description",LVCFMT_LEFT,300);
    m_List.SetImageList(&m_Images,LVSIL_NORMAL);
    m_List.SetImageList(&m_Images,LVSIL_SMALL);
    m_List.SetExtendedStyle(LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_LABELTIP);
    m_ToolTip.Create(this);
    m_ToolTip.Activate(TRUE);
    m_ToolTip.AddTool(&m_Copy,L"Copy");
    m_ToolTip.AddTool(&m_Save,L"Save");
    CRect rc;
    GetClientRect(&rc);
    RepositionControls(rc.Width(),rc.Height());
    if(!m_VCore.m_Results.empty())
        PopulateList(&m_VCore);
    RestoreWindowPosition();
    return TRUE;
}
void CValidateDlg::OnScan()
{
    CWaitCursor Wait;
    CValidationCore VCore;
    VCore.Validate(m_nBuild);
    PopulateList(&VCore);
}
void CValidateDlg::GetText(std::wstring& sText)
{
    const wchar_t* szSeverity[]={L"?",L"!"};
    std::wstring sPath;
    CHeaderCtrl* pHeader=m_List.GetHeaderCtrl();
    if(!pHeader) return;
    for (uint32 i = 0; i < (uint32)pHeader->GetItemCount();)
    {
        wchar_t szText[256];
        HDITEM Item;
        Item.mask=HDI_TEXT;
        Item.pszText=szText;
        Item.cchTextMax=LTARRAYSIZE(szText);
        pHeader->GetItem(i,&Item);
        sText+=szText;
        sText += (++i == (uint32)pHeader->GetItemCount()) ? L"\n" : L"\t";
    }
    for (uint32 i = 0; i < m_VCore.m_Results.size(); ++i)
    {
        sText+=szSeverity[m_VCore.m_Results[i].m_nSeverity];
        sText += L"\t";
        sText += m_VCore.m_Results[i].m_sError.c_str();
        sText+=L"\t";
        if(m_VCore.m_Results[i].m_pAttrib) sText+=m_VCore.m_Results[i].m_pAttrib->GetDisplayTypeName();
        sText+=L"\t";
        if(m_VCore.m_Results[i].m_pAttrib)
        {
            theApp.m_GDBEditMgr.GetRecordPath(m_VCore.m_Results[i].m_pAttrib->GetParentRecord(),sPath);
            sText += sPath;
        }
        sText+=L"\t";
        if(m_VCore.m_Results[i].m_pAttrib)
        {
            sText+=m_VCore.m_Results[i].m_pAttrib->GetName();
        }
        sText+=L"\t";
        if(m_VCore.m_Results[i].m_pAttrib)
        {
            CString sValue;
            sValue.Format(L"%d",m_VCore.m_Results[i].m_nValue+1);
            sText+=(LPCTSTR)sValue;
        }
        sText += L"\t";
        sText += m_VCore.m_Results[i].m_sDescription;
        sText+=L"\r\n";
    }
}
void CValidateDlg::OnSave()
{
    CFileDialog dlg(FALSE,L"txt",NULL,0x880006,L"Text Files (*.txt)|*.txt|All Files (*.*)|*.*|",this);
    if(dlg.DoModal()==IDOK)
    {
        std::wstring sText;
        GetText(sText);
        FILE* pFile=_wfopen(dlg.GetPathName(),L"wb");
        if (!pFile)
        {
            if (!theApp.m_bSilent)
            {
                CString sError;
                sError.Format(L"Failed to open the following file for writing.\n\n%s", dlg.GetPathName());
                MessageBox(sError, L"File Open Failed", MB_ICONERROR);
            }
            return;
        }
        uint32 nByteOrder = 0xFEFF;
        fwrite(&nByteOrder, sizeof(wchar_t), 1, pFile);
        size_t nLength = LTStrLen(sText.c_str());
        fwrite(sText.c_str(), sizeof(wchar_t), nLength, pFile);
        fclose(pFile);
    }
}
void CValidateDlg::OnCopy()
{
    std::wstring sText;
    GetText(sText);
    SetClipboardText(sText.c_str());
}
int CValidateDlg::OnDatabaseNotify(uint32 nMsg,void* pData,void* pUser)
{
    CValidateDlg* pDlg=(CValidateDlg*)pUser;
    if(nMsg==GDBEDIT_NOTIFY_BUILD_CHANGED && pDlg)
        pDlg->m_nBuild=theApp.m_GDBEditMgr.m_nBuild;
    return 0;
}
void CValidateDlg::OnOpen(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    int nItem=m_List.GetSelectionMark();
    if(nItem!=-1)
    {
        uint32 nResult=m_List.GetItemData(nItem);
        if (nResult < m_VCore.m_Results.size())
        {
            CGDBEditType* pAttrib = m_VCore.m_Results[nResult].m_pAttrib;
            if (pAttrib)
            {
                CGDBEditRecord* pRecord = pAttrib->GetParentRecord();
                ((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, false);
            }
        }
    }
}
int CALLBACK CValidateDlg::Compare(LPARAM a,LPARAM b,LPARAM pUser)
{
    CValidateDlg* pDlg=(CValidateDlg*)pUser;
    switch (pDlg->m_nWidth)
    {
    case 1:
        return pDlg->m_VCore.m_Results[a].m_nSeverity - pDlg->m_VCore.m_Results[b].m_nSeverity;
    case 2:
        return pDlg->m_VCore.m_Results[b].m_nSeverity - pDlg->m_VCore.m_Results[a].m_nSeverity;
    case 3:
        return LTStrICmp(pDlg->m_VCore.m_Results[a].m_sError.c_str(), pDlg->m_VCore.m_Results[b].m_sError.c_str());
    case 4:
        return LTStrICmp(pDlg->m_VCore.m_Results[b].m_sError.c_str(), pDlg->m_VCore.m_Results[a].m_sError.c_str());
    case 5:
        return LTStrICmp(pDlg->m_VCore.m_Results[a].m_pAttrib->GetDisplayTypeName(), pDlg->m_VCore.m_Results[b].m_pAttrib->GetDisplayTypeName());
    case 6:
        return LTStrICmp(pDlg->m_VCore.m_Results[b].m_pAttrib->GetDisplayTypeName(), pDlg->m_VCore.m_Results[a].m_pAttrib->GetDisplayTypeName());
    case 7:
        return LTStrICmp(pDlg->m_VCore.m_Results[a].m_pAttrib->GetParentRecord()->GetName(), pDlg->m_VCore.m_Results[b].m_pAttrib->GetParentRecord()->GetName());
    case 8:
        return LTStrICmp(pDlg->m_VCore.m_Results[b].m_pAttrib->GetParentRecord()->GetName(), pDlg->m_VCore.m_Results[a].m_pAttrib->GetParentRecord()->GetName());
    case 9:
        return LTStrICmp(pDlg->m_VCore.m_Results[a].m_pAttrib->GetName(), pDlg->m_VCore.m_Results[b].m_pAttrib->GetName());
    case 10:
        return LTStrICmp(pDlg->m_VCore.m_Results[b].m_pAttrib->GetName(), pDlg->m_VCore.m_Results[a].m_pAttrib->GetName());
    case 11:
        return pDlg->m_VCore.m_Results[a].m_nValue - pDlg->m_VCore.m_Results[b].m_nValue;
    case 12:
        return pDlg->m_VCore.m_Results[b].m_nValue - pDlg->m_VCore.m_Results[a].m_nValue;
    case 13:
        return LTStrICmp(pDlg->m_VCore.m_Results[a].m_sDescription.c_str(), pDlg->m_VCore.m_Results[b].m_sDescription.c_str());
    case 14:
        return LTStrICmp(pDlg->m_VCore.m_Results[b].m_sDescription.c_str(), pDlg->m_VCore.m_Results[a].m_sDescription.c_str());
    }
    return 0;
}
void CValidateDlg::ClearSort()
{
    HDITEM Item = { 0 };
    Item.mask = HDI_FORMAT;
    Item.fmt = HDF_STRING;
    switch (m_nWidth)
    {
    case 1:
    case 2:
        m_List.GetHeaderCtrl()->SetItem(0, &Item);
        break;
    case 3:
    case 4:
        m_List.GetHeaderCtrl()->SetItem(1, &Item);
        break;
    case 5:
    case 6:
        m_List.GetHeaderCtrl()->SetItem(2, &Item);
        break;
    case 7:
    case 8:
        m_List.GetHeaderCtrl()->SetItem(3, &Item);
        break;
    case 9:
    case 10:
        m_List.GetHeaderCtrl()->SetItem(4, &Item);
        break;
    case 11:
    case 12:
        m_List.GetHeaderCtrl()->SetItem(5, &Item);
        break;
    case 13:
    case 14:
        m_List.GetHeaderCtrl()->SetItem(6, &Item);
        break;
    }
}
void CValidateDlg::OnColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
    *pResult = 0;
    ClearSort();
    const int nSortUp = 0x0400;
    const int nSortDown = 0x0200;
    HDITEM Item = { 0 };
    Item.mask = HDI_FORMAT;
    Item.fmt = HDF_STRING;
    switch (((NMHEADER*)pNMHDR)->iItem)
    {
    case 0:
        if (m_nWidth == 1)
        {
            m_nWidth = 2;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 1;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    case 1:
        if (m_nWidth == 3)
        {
            m_nWidth = 4;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 3;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    case 2:
        if (m_nWidth == 5)
        {
            m_nWidth = 6;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 5;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    case 3:
        if (m_nWidth == 7)
        {
            m_nWidth = 8;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 7;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    case 4:
        if (m_nWidth == 9)
        {
            m_nWidth = 10;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 9;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    case 5:
        if (m_nWidth == 11)
        {
            m_nWidth = 12;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 11;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    case 6:
        if (m_nWidth == 13)
        {
            m_nWidth = 14;
            Item.fmt = HDF_STRING | nSortDown;
        }
        else
        {
            m_nWidth = 13;
            Item.fmt = HDF_STRING | nSortUp;
        }
        break;
    }
    m_List.SortItems(Compare, (DWORD_PTR)this);
    m_List.GetHeaderCtrl()->SetItem(((NMHEADER*)pNMHDR)->iItem, &Item);
}

void CValidateDlg::RepositionControls(int cx,int cy)
{
    CRect rc;
    if(::IsWindow(m_Grip.GetSafeHwnd()))
    {
        m_Grip.GetWindowRect(&rc);
        m_Grip.SetWindowPos(NULL,cx-rc.Width(),cy-rc.Height(),0,0,SWP_NOSIZE|SWP_NOZORDER);
        m_Grip.ShowWindow(IsZoomed()?SW_HIDE:SW_SHOW);
    }
    if(::IsWindow(m_List.GetSafeHwnd()))
        m_List.SetWindowPos(NULL,11,11,cx-22,cy-60,SWP_NOZORDER);
    if(::IsWindow(m_Scan.GetSafeHwnd()))
    {
        m_Scan.GetWindowRect(&rc);
        m_Scan.SetWindowPos(NULL,cx-2*rc.Width()-15,cy-35,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Close.GetSafeHwnd()))
    {
        m_Close.GetWindowRect(&rc);
        m_Close.SetWindowPos(NULL,cx-rc.Width()-10,cy-35,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Save.GetSafeHwnd()))
    {
        m_Save.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Save.SetWindowPos(NULL,rc.left,cy-35,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Copy.GetSafeHwnd()))
    {
        m_Copy.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Copy.SetWindowPos(NULL,rc.left,cy-35,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
}
void CValidateDlg::OnSize(UINT nType,int cx,int cy)
{
    CDialog::OnSize(nType,cx,cy);
    RepositionControls(cx,cy);
}
void CValidateDlg::RestoreWindowPosition()
{
    CRect rc;
    GetWindowRect(&rc);
    rc.left=theApp.GetProfileInt(L"Dialogs\\Validate",L"Window.Left",rc.left);
    rc.right=theApp.GetProfileInt(L"Dialogs\\Validate",L"Window.Right",rc.right);
    rc.top=theApp.GetProfileInt(L"Dialogs\\Validate",L"Window.Top",rc.top);
    rc.bottom=theApp.GetProfileInt(L"Dialogs\\Validate",L"Window.Bottom",rc.bottom);
    SetWindowPos(NULL,rc.left,rc.top,rc.Width(),rc.Height(),SWP_NOZORDER);
}
void CValidateDlg::SaveWindowPosition()
{
    CRect rc;
    GetWindowRect(&rc);
    if(!IsZoomed() && !IsIconic())
    {
        theApp.WriteProfileInt(L"Dialogs\\Validate",L"Window.Left",rc.left);
        theApp.WriteProfileInt(L"Dialogs\\Validate",L"Window.Right",rc.right);
        theApp.WriteProfileInt(L"Dialogs\\Validate",L"Window.Top",rc.top);
        theApp.WriteProfileInt(L"Dialogs\\Validate",L"Window.Bottom",rc.bottom);
    }
    if (!IsIconic())
        theApp.WriteProfileInt(L"Dialogs\\Validate", L"Zoomed", IsZoomed() == TRUE);
}
void CValidateDlg::OnDestroy()
{
    CDialog::OnDestroy();
    SaveWindowPosition();
}
BOOL CValidateDlg::PreTranslateMessage(MSG* pMsg)
{
    if(::IsWindow(m_ToolTip.GetSafeHwnd()))
        m_ToolTip.RelayEvent(pMsg);
    return CDialog::PreTranslateMessage(pMsg);
}
void CValidateDlg::OnSizing(UINT nSide,LPRECT pRect)
{
    Default();
    switch(nSide)
    {
    case WMSZ_LEFT:
        pRect->left=LTMIN(pRect->right-300,pRect->left);
        break;
    case WMSZ_RIGHT:
        pRect->right=LTMAX(pRect->left+300,pRect->right);
        break;
    case WMSZ_TOP:
        pRect->top=LTMIN(pRect->bottom-150,pRect->top);
        break;
    case WMSZ_TOPLEFT:
        pRect->top=LTMIN(pRect->bottom-150,pRect->top);
        pRect->left=LTMIN(pRect->right-300,pRect->left);
        break;
    case WMSZ_TOPRIGHT:
        pRect->top=LTMIN(pRect->bottom-150,pRect->top);
        pRect->right=LTMAX(pRect->left+300,pRect->right);
        break;
    case WMSZ_BOTTOM:
        pRect->bottom=LTMAX(pRect->top+150,pRect->bottom);
        break;
    case WMSZ_BOTTOMLEFT:
        pRect->left=LTMIN(pRect->right-300,pRect->left);
        pRect->bottom=LTMAX(pRect->top+150,pRect->bottom);
        break;
    case WMSZ_BOTTOMRIGHT:
        pRect->right=LTMAX(pRect->left+300,pRect->right);
        pRect->bottom=LTMAX(pRect->top+150,pRect->bottom);
        break;
    }
}
