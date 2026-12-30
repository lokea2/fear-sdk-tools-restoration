#include "stdafx.h"
#include "GDBEdit.h"
#include "resource.h"
#include "SourceControlSearchDlg.h"
#include "GDBEditRecord.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditSourceControlFile.h"

IMPLEMENT_DYNAMIC(CSourceControlSearchDlg,CDialog)
BEGIN_MESSAGE_MAP(CSourceControlSearchDlg,CDialog)
    ON_MESSAGE(WM_USER+100,OnSelect)
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_SIZING()
    ON_CBN_SELCHANGE(1203,OnSearchMode)
    ON_BN_CLICKED(1204,OnFind)
    ON_BN_CLICKED(5,OnAdd)
    ON_BN_CLICKED(3,OnSubmit)
    ON_BN_CLICKED(6,OnRevert)
    ON_NOTIFY(LVN_DELETEITEM,1208,OnDeleteItem)
    ON_NOTIFY(NM_CLICK,1208,OnListClick)
    ON_NOTIFY(LVN_KEYDOWN,1208,OnListKey)
    ON_NOTIFY(NM_DBLCLK,1208,OnListClick)
    ON_NOTIFY(HDN_ITEMCLICK,0,OnColumnClick)
END_MESSAGE_MAP()
CSourceControlSearchDlg::CSourceControlSearchDlg(CWnd* pParent) : CDialog(IDD_SOURCE_CONTROL_SEARCH,pParent)
{
    m_nSortMode=0;
}
CSourceControlSearchDlg::~CSourceControlSearchDlg()
{
}
void CSourceControlSearchDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1203,m_FindText);
    DDX_Control(pDX,1204,m_Find);
    DDX_Control(pDX,1205,m_Schemas);
    DDX_Control(pDX,1206,m_Categories);
    DDX_Control(pDX,1207,m_Records);
    DDX_Control(pDX,1248,m_Other);
    DDX_Control(pDX,1208,m_List);
    DDX_Control(pDX,1209,m_SearchLine);
    DDX_Control(pDX,1210,m_ResultLine);
    DDX_Control(pDX,1099,m_Grip);
    DDX_Control(pDX,2,m_Close);
    DDX_Control(pDX,5,m_Add);
    DDX_Control(pDX,3,m_Submit);
    DDX_Control(pDX,6,m_Revert);
}
bool CSourceControlSearchDlg::RestoreWindowPosition()
{
    CRect rc;
    GetWindowRect(&rc);
    const wchar_t* pszSection=L"Dialogs\\Source Control Search";
    rc.left=theApp.GetProfileInt(pszSection,L"Window.Left",rc.left);
    rc.right=theApp.GetProfileInt(pszSection,L"Window.Right",rc.right);
    rc.top=theApp.GetProfileInt(pszSection,L"Window.Top",rc.top);
    rc.bottom=theApp.GetProfileInt(pszSection,L"Window.Bottom",rc.bottom);
    SetWindowPos(NULL,rc.left,rc.top,rc.Width(),rc.Height(),SWP_NOZORDER);
    if(theApp.GetProfileInt(pszSection,L"Zoomed",0)) ShowWindow(SW_MAXIMIZE);
    int nSchemas=theApp.GetProfileInt(pszSection,L"Schemas",1);
    m_Schemas.SetCheck(nSchemas!=0);
    int nCategories=theApp.GetProfileInt(pszSection,L"Categories",1);
    m_Categories.SetCheck(nCategories!=0);
    int nRecords=theApp.GetProfileInt(pszSection,L"Records",1);
    m_Records.SetCheck(nRecords!=0);
    int nOther=theApp.GetProfileInt(pszSection,L"Other",1);
    m_Other.SetCheck(nOther!=0);
    return true;
}
bool CSourceControlSearchDlg::SaveWindowPosition()
{
    CRect rc;
    GetWindowRect(&rc);
    const wchar_t* pszSection=L"Dialogs\\Source Control Search";
    if(!IsZoomed() && !IsIconic())
    {
        theApp.WriteProfileInt(pszSection,L"Window.Left",rc.left);
        theApp.WriteProfileInt(pszSection,L"Window.Right",rc.right);
        theApp.WriteProfileInt(pszSection,L"Window.Top",rc.top);
        theApp.WriteProfileInt(pszSection,L"Window.Bottom",rc.bottom);
    }
    if(!IsIconic())
        theApp.WriteProfileInt(pszSection,L"Zoomed",IsZoomed()==TRUE);
    theApp.WriteProfileInt(pszSection,L"Schemas",m_Schemas.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(pszSection,L"Categories",m_Categories.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(pszSection,L"Records",m_Records.GetCheck()==BST_CHECKED);
    theApp.WriteProfileInt(pszSection,L"Other",m_Other.GetCheck()==BST_CHECKED);
    return true;
}
BOOL CSourceControlSearchDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_SearchLine.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_ResultLine.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Grip.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Close.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Close.SetWindowPos(&wndTop,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
    m_FindText.SetCurSel(0);
    m_List.SetExtendedStyle(16420);
    m_List.InsertColumn(0,L"Object",LVCFMT_LEFT,100);
    m_List.InsertColumn(1,L"Name",LVCFMT_LEFT,160);
    m_List.InsertColumn(2,L"Status",LVCFMT_LEFT,140);
    m_List.InsertColumn(3,L"File",LVCFMT_LEFT,250);
    CRect rc;
    GetWindowRect(&rc);
    m_MinSize=rc.Size();
    SetWindowPos(NULL,0,0,m_MinSize.cx,m_MinSize.cy,SWP_NOMOVE|SWP_NOZORDER);
    m_MinSize.cy-=140;
    RestoreWindowPosition();
    CRect rcClient;
    GetClientRect(&rcClient);
    RepositionControls(rcClient.Width(),rcClient.Height());
    return TRUE;
}
static const wchar_t* g_szStatus[]={L"Unknown",L"Not under source control",L"Checked out for edit",L"Checked out for delete",L"Checked out by another user",L"Checked in"};
bool CSourceControlSearchDlg::AddRecord(CGDBEditRecord* pRecord,int nStatus)
{
    if(!pRecord)
    {
#line 813
        LTASSERT(pRecord,"CSourceControlSearchDlg::AddRecord");
        return false;
    }
    std::wstring sName;
    theApp.m_GDBEditMgr.GetRecordPath(pRecord,sName);
    int nActual=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pRecord);
    if(nStatus==-1) nStatus=nActual;
    int nItem=m_List.GetItemCount();
    nItem=m_List.InsertItem(LVIF_TEXT,nItem,L"Record",0,0,0,0);
    m_List.SetItemText(nItem,1,sName.c_str());
    m_List.SetItemText(nItem,3,pRecord->GetFileName());
    m_List.SetItemText(nItem,2,g_szStatus[nStatus]);
    SItem* pItem=new SItem(ITEM_RECORD,pRecord);
    m_List.SetItem(nItem,0,LVIF_PARAM,NULL,0,0,0,(LPARAM)pItem);
    return true;
}
bool CSourceControlSearchDlg::AddCategory(CGDBEditCategory* pCategory,int nStatus)
{
    if(!pCategory)
    {
#line 838
        LTASSERT(pCategory,"CSourceControlSearchDlg::AddCategory");
        return false;
    }
    std::wstring sName;
    theApp.m_GDBEditMgr.GetCategoryPath(pCategory,sName);
    int nActual=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pCategory);
    if(nStatus==-1) nStatus=nActual;
    int nItem=m_List.GetItemCount();
    nItem=m_List.InsertItem(LVIF_TEXT,nItem,L"Category",0,0,0,0);
    m_List.SetItemText(nItem,1,sName.c_str());
    m_List.SetItemText(nItem,3,pCategory->GetFileName());
    m_List.SetItemText(nItem,2,g_szStatus[nStatus]);
    SItem* pItem=new SItem(ITEM_CATEGORY,pCategory);
    m_List.SetItem(nItem,0,LVIF_PARAM,NULL,0,0,0,(LPARAM)pItem);
    return true;
}
bool CSourceControlSearchDlg::AddSchema(CGDBEditSchema* pSchema,int nStatus)
{
    if(!pSchema)
    {
#line 863
        LTASSERT(pSchema,"CSourceControlSearchDlg::AddSchema");
        return false;
    }
    if(nStatus==-1) nStatus=2;
    int nItem=m_List.GetItemCount();
    nItem=m_List.InsertItem(LVIF_TEXT,nItem,L"Schema",0,0,0,0);
    m_List.SetItemText(nItem,1,pSchema->GetName());
    m_List.SetItemText(nItem,3,pSchema->GetFileName());
    m_List.SetItemText(nItem,2,g_szStatus[nStatus]);
    SItem* pItem=new SItem(ITEM_SCHEMA,pSchema);
    m_List.SetItem(nItem,0,LVIF_PARAM,NULL,0,0,0,(LPARAM)pItem);
    return true;
}
bool CSourceControlSearchDlg::AddOtherFile(CGDBEditSourceControlFile* pFile,int nStatus)
{
    if(!pFile)
    {
#line 884
        LTASSERT(pFile,"CSourceControlSearchDlg::AddOtherFile");
        return false;
    }
    std::wstring sPath;
    pFile->GetFileName(sPath);
    int nActual=theApp.m_GDBEditMgr.GetSourceControl().GetStatus(sPath.c_str());
    if(nStatus==-1) nStatus=nActual;
    std::wstring sType;
    pFile->GetTypeName(sType);
    if(sType.empty() || !sType[0]) sType=L"Unknown File";
    const wchar_t* szType=sType.c_str();
    int nItem=m_List.GetItemCount();
    nItem=m_List.InsertItem(LVIF_TEXT,nItem,szType,0,0,0,0);
    std::wstring sName;
    pFile->GetName(sName);
    m_List.SetItemText(nItem,1,sName.c_str());
    m_List.SetItemText(nItem,3,sPath.c_str());
    m_List.SetItemText(nItem,2,g_szStatus[nStatus]);
    SItem* pItem=new SItem(ITEM_FILE,pFile);
    m_List.SetItem(nItem,0,LVIF_PARAM,NULL,0,0,0,(LPARAM)pItem);
    return true;
}
void CSourceControlSearchDlg::OnDeleteItem(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    SItem* pItem=(SItem*)m_List.GetItemData(((NMLISTVIEW*)pNMHDR)->iItem);
    if(pItem)
        delete pItem;
}
void CSourceControlSearchDlg::OnListClick(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    CPoint pt;
    GetCursorPos(&pt);
    m_List.ScreenToClient(&pt);
    UINT nFlags;
    int nItem=m_List.HitTest(pt,&nFlags);
    if(nFlags==LVHT_ONITEMSTATEICON)
    {
        LPARAM flags=0;
        if(GetAsyncKeyState(VK_CONTROL)&0x8000) flags|=2;
        if(GetAsyncKeyState(VK_SHIFT)&0x8000) flags|=1;
        if(GetAsyncKeyState(VK_SPACE)&0x8000) flags|=4;
        m_List.LockWindowUpdate();
        PostMessage(WM_USER+100,nItem,flags);
    }
}
void CSourceControlSearchDlg::OnListKey(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    switch(((NMLVKEYDOWN*)pNMHDR)->wVKey)
    {
    case VK_SPACE:
    {
        LPARAM flags=0;
        if(GetAsyncKeyState(VK_CONTROL)&0x8000) flags|=2;
        if(GetAsyncKeyState(VK_SHIFT)&0x8000) flags|=1;
        if(GetAsyncKeyState(VK_SPACE)&0x8000) flags|=4;
        m_List.LockWindowUpdate();
        PostMessage(WM_USER+100,m_List.GetSelectionMark(),flags);
        break;
    }
    case 'A':
        if(GetAsyncKeyState(VK_CONTROL)&0x8000)
            for(int i=0;i<m_List.GetItemCount();++i) m_List.SetItemState(i,LVIS_SELECTED,LVIS_SELECTED);
        break;
    case 'Q':
        if(GetAsyncKeyState(VK_CONTROL)&0x8000)
            for(int i=0;i<m_List.GetItemCount();++i) m_List.SetItemState(i,0,LVIS_SELECTED|LVIS_FOCUSED);
        break;
    }
}
LRESULT CSourceControlSearchDlg::OnSelect(WPARAM wParam,LPARAM lParam)
{
    bool bCheck = m_List.GetCheck((int)wParam) != 0;
    if(m_List.GetItemState((int)wParam,LVIS_SELECTED)&LVIS_SELECTED)
    {
        int nItem=-1;
        for(unsigned int i=0;i<m_List.GetSelectedCount();++i)
        {
            nItem=m_List.GetNextItem(nItem,LVNI_SELECTED);
            m_List.SetCheck(nItem,bCheck);
        }
    }
    else
    {
        for(int i=0;i<m_List.GetItemCount();++i)
            m_List.SetItemState(i,0,LVIS_SELECTED|LVIS_FOCUSED);
        m_List.SetItemState((int)wParam,LVIS_SELECTED,LVIS_SELECTED);
    }
    ::LockWindowUpdate(NULL);
    return 0;
}
void CSourceControlSearchDlg::OnDestroy()
{
    CDialog::OnDestroy();
    SaveWindowPosition();
}
void CSourceControlSearchDlg::OnFind()
{
    CWaitCursor Wait;
    ClearSort();
    m_List.DeleteAllItems();
    m_Submit.EnableWindow(FALSE);
    m_Revert.EnableWindow(FALSE);
    m_Add.EnableWindow(FALSE);
    switch(m_FindText.GetCurSel())
    {
    case 0:
        FindCheckedOut();
        break;
    case 1:
        FindNotManaged();
        break;
    }
    if(m_List.GetItemCount()>0)
    {
        m_Submit.EnableWindow(TRUE);
        m_Revert.EnableWindow(TRUE);
        m_Add.EnableWindow(TRUE);
    }
}
void CSourceControlSearchDlg::OnSearchMode()
{
    ClearSort();
    m_List.DeleteAllItems();
    m_Submit.EnableWindow(FALSE);
    m_Revert.EnableWindow(FALSE);
    m_Add.EnableWindow(FALSE);
    switch(m_FindText.GetCurSel())
    {
    case 0:
        m_Submit.ShowWindow(SW_SHOW);
        m_Revert.ShowWindow(SW_SHOW);
        m_Add.ShowWindow(SW_HIDE);
        break;
    case 1:
        m_Submit.ShowWindow(SW_HIDE);
        m_Revert.ShowWindow(SW_HIDE);
        m_Add.ShowWindow(SW_SHOW);
        break;
    }
}
void CSourceControlSearchDlg::FindCheckedOut()
{
    if(m_Schemas.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateSchemas(FindCheckedOutSchema,this);
    if(m_Categories.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateCategories(FindCheckedOutCategory,this);
    if(m_Records.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateRecords(FindCheckedOutRecord,this);
    if(m_Other.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateCustomFiles(FindCheckedOutFile,this);
}
void CSourceControlSearchDlg::FindNotManaged()
{
    if(m_Schemas.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateSchemas(FindNotManagedSchema,this);
    if(m_Categories.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateCategories(FindNotManagedCategory,this);
    if(m_Records.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateRecords(FindNotManagedRecord,this);
    if(m_Other.GetCheck()&BST_CHECKED)
        theApp.m_GDBEditMgr.EnumerateCustomFiles(FindNotManagedFile,this);
}
bool CSourceControlSearchDlg::FindCheckedOutSchema(CGDBEditSchema* pSchema,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    if(theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pSchema))
        pDlg->AddSchema(pSchema,-1);
    return true;
}
bool CSourceControlSearchDlg::FindCheckedOutCategory(CGDBEditCategory* pCategory,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    if(theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pCategory))
        pDlg->AddCategory(pCategory,-1);
    return true;
}
bool CSourceControlSearchDlg::FindCheckedOutRecord(CGDBEditRecord* pRecord,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    if(theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(pRecord))
        pDlg->AddRecord(pRecord,-1);
    return true;
}
bool CSourceControlSearchDlg::FindCheckedOutFile(CGDBEditSourceControlFile* pFile,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    uint32 nStatus=pFile->GetStatus();
    if(!(nStatus & CGDBEditSourceControlFile::STATUS_MANAGED))
        return false;
    if(nStatus & CGDBEditSourceControlFile::STATUS_CHECKED_OUT)
        pDlg->AddOtherFile(pFile,-1);
    return true;
}
bool CSourceControlSearchDlg::FindNotManagedSchema(CGDBEditSchema* pSchema,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    if(!theApp.m_GDBEditMgr.GetSourceControl().IsUnderSourceControl(pSchema))
        pDlg->AddSchema(pSchema,1);
    return true;
}
bool CSourceControlSearchDlg::FindNotManagedCategory(CGDBEditCategory* pCategory,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    if(!theApp.m_GDBEditMgr.GetSourceControl().IsUnderSourceControl(pCategory))
        pDlg->AddCategory(pCategory,1);
    return true;
}
bool CSourceControlSearchDlg::FindNotManagedRecord(CGDBEditRecord* pRecord,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    if(!theApp.m_GDBEditMgr.GetSourceControl().IsUnderSourceControl(pRecord))
        pDlg->AddRecord(pRecord,1);
    return true;
}
bool CSourceControlSearchDlg::FindNotManagedFile(CGDBEditSourceControlFile* pFile,void* pUser)
{
    CSourceControlSearchDlg* pDlg=(CSourceControlSearchDlg*)pUser;
    uint32 nStatus=pFile->GetStatus();
    if(!(nStatus & CGDBEditSourceControlFile::STATUS_MANAGED))
        return false;
    if(!(nStatus & (CGDBEditSourceControlFile::STATUS_CHECKED_OUT | 4 | CGDBEditSourceControlFile::STATUS_AVAILABLE)))
        pDlg->AddOtherFile(pFile,1);
    return true;
}
void CSourceControlSearchDlg::MoveLine(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(&wndBottom, 0, 0, nWidth - rc.left - 16, rc.Height(), SWP_NOMOVE);
	}
}
void CSourceControlSearchDlg::MoveButton(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, nWidth - rc.Width() - 16, rc.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}
void CSourceControlSearchDlg::ResizeCombo(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, 0, 0, nWidth - rc.left - 102, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}
void CSourceControlSearchDlg::RepositionControls(int cx,int cy)
{
    CRect rc;
    if(::IsWindow(m_Grip.GetSafeHwnd()))
    {
        m_Grip.GetWindowRect(&rc);
        m_Grip.SetWindowPos(NULL,cx-rc.Width(),cy-rc.Height(),0,0,SWP_NOSIZE|SWP_NOZORDER);
        m_Grip.ShowWindow(IsZoomed()?SW_HIDE:SW_SHOW);
    }
    MoveLine(&m_SearchLine,cx,cy);
    MoveLine(&m_ResultLine,cx,cy);
    MoveButton(&m_Find,cx,cy);
    ResizeCombo(&m_FindText,cx,cy);
    if(::IsWindow(m_List.GetSafeHwnd()))
    {
        m_List.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_List.SetWindowPos(NULL,0,0,cx-rc.left-16,cy-rc.top-50,SWP_NOMOVE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Close.GetSafeHwnd()))
    {
        m_Close.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Close.SetWindowPos(NULL,cx-rc.Width()-16,cy-rc.Height()-12,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Submit.GetSafeHwnd()))
    {
        m_Submit.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Submit.SetWindowPos(NULL,rc.left,cy-rc.Height()-12,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Revert.GetSafeHwnd()))
    {
        m_Revert.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Revert.SetWindowPos(NULL,rc.left,cy-rc.Height()-12,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Add.GetSafeHwnd()))
    {
        m_Add.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Add.SetWindowPos(NULL,rc.left,cy-rc.Height()-12,0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
}
void CSourceControlSearchDlg::OnSize(UINT nType,int cx,int cy)
{
    CDialog::OnSize(nType,cx,cy);
    RepositionControls(cx,cy);
}
void CSourceControlSearchDlg::OnSizing(UINT nSide,LPRECT pRect)
{
    CDialog::OnSizing(nSide,pRect);
    pRect->right=max(pRect->left+m_MinSize.cx,pRect->right);
    pRect->bottom=max(pRect->top+m_MinSize.cy,pRect->bottom);
}
// The authors return the text of a local string for a file that is not in the tree.
const wchar_t* CSourceControlSearchDlg::SItem::GetFileName()
{
    switch(m_eType)
    {
    case ITEM_CATEGORY:
        return GetCategory()->GetFileName();
    case ITEM_RECORD:
        return GetRecord()->GetFileName();
    case ITEM_SCHEMA:
        return GetSchema()->GetFileName();
    case ITEM_FILE:
        {
            std::wstring sFileName;
            GetFile()->GetFileName(sFileName);
            return sFileName.c_str();
        }
    }
    return NULL;
}
// ... and the file name here too, not the name.
const wchar_t* CSourceControlSearchDlg::SItem::GetName()
{
    switch(m_eType)
    {
    case ITEM_CATEGORY:
        return GetCategory()->GetName();
    case ITEM_RECORD:
        return GetRecord()->GetName();
    case ITEM_SCHEMA:
        return GetSchema()->GetName();
    case ITEM_FILE:
        {
            std::wstring sFileName;
            GetFile()->GetFileName(sFileName);
            return sFileName.c_str();
        }
    }
    return NULL;
}
int CSourceControlSearchDlg::CompareStatus(SItem* pItem1,SItem* pItem2)
{
    int nStatus1=CGDBEditSourceControl::CHECKOUT_UNKNOWN;
    int nStatus2=CGDBEditSourceControl::CHECKOUT_UNKNOWN;
    int aOrder[]={3,2,1,0};
    switch(pItem1->m_eType)
    {
    case ITEM_CATEGORY:
        nStatus1=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem1->GetCategory());
        break;
    case ITEM_RECORD:
        nStatus1=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem1->GetRecord());
        break;
    case ITEM_SCHEMA:
        nStatus1=CGDBEditSourceControl::CHECKOUT_EDIT;
        break;
    case ITEM_FILE:
        nStatus1=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem1->GetFileName());
        break;
    }
    switch(pItem2->m_eType)
    {
    case ITEM_CATEGORY:
        nStatus2=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem2->GetCategory());
        break;
    case ITEM_RECORD:
        nStatus2=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem2->GetRecord());
        break;
    case ITEM_SCHEMA:
        nStatus2=CGDBEditSourceControl::CHECKOUT_EDIT;
        break;
    case ITEM_FILE:
        nStatus2=theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem2->GetFileName());
        break;
    }
    return aOrder[nStatus1]-aOrder[nStatus2];
}
int CALLBACK CSourceControlSearchDlg::CompareItems(SItem* pItem1,SItem* pItem2,CSourceControlSearchDlg* pDlg)
{
    switch(pDlg->m_nSortMode)
    {
    case SORT_TYPE_UP:
        return pItem1->m_eType-pItem2->m_eType;
    case SORT_TYPE_DOWN:
        return pItem2->m_eType-pItem1->m_eType;
    case SORT_NAME_UP:
        return LTStrICmp(pItem1->GetName(),pItem2->GetName());
    case SORT_NAME_DOWN:
        return LTStrICmp(pItem2->GetName(),pItem1->GetName());
    case SORT_STATUS_UP:
        return pDlg->CompareStatus(pItem1,pItem2);
    case SORT_STATUS_DOWN:
        return pDlg->CompareStatus(pItem2,pItem1);
    case SORT_FILE_UP:
        return LTStrICmp(pItem1->GetFileName(),pItem2->GetFileName());
    case SORT_FILE_DOWN:
        return LTStrICmp(pItem2->GetFileName(),pItem1->GetFileName());
    }
    return 0;
}
void CSourceControlSearchDlg::ClearSort()
{
    HDITEM Item={0};
    Item.mask=HDI_FORMAT;
    Item.fmt=HDF_STRING;
    switch(m_nSortMode)
    {
    case SORT_TYPE_UP:
    case SORT_TYPE_DOWN:
        m_List.GetHeaderCtrl()->SetItem(0,&Item);
        break;
    case SORT_NAME_UP:
    case SORT_NAME_DOWN:
        m_List.GetHeaderCtrl()->SetItem(1,&Item);
        break;
    case SORT_STATUS_UP:
    case SORT_STATUS_DOWN:
        m_List.GetHeaderCtrl()->SetItem(2,&Item);
        break;
    case SORT_FILE_UP:
    case SORT_FILE_DOWN:
        m_List.GetHeaderCtrl()->SetItem(3,&Item);
        break;
    }
}
// 0x200 and 0x400 are HDF_SORTDOWN and HDF_SORTUP, which the headers have only for Windows XP
void CSourceControlSearchDlg::OnColumnClick(NMHDR* pNMHDR,LRESULT* pResult)
{
    NMHEADER* pHeader=(NMHEADER*)pNMHDR;
    *pResult=0;
    ClearSort();
    HDITEM Item={0};
    Item.mask=HDI_FORMAT;
    Item.fmt=HDF_STRING;
    switch(pHeader->iItem)
    {
    case 0:
        if(m_nSortMode==SORT_TYPE_UP)
        {
            m_nSortMode=SORT_TYPE_DOWN;
            Item.fmt|=0x200;
        }
        else
        {
            m_nSortMode=SORT_TYPE_UP;
            Item.fmt|=0x400;
        }
        break;
    case 1:
        if(m_nSortMode==SORT_NAME_UP)
        {
            m_nSortMode=SORT_NAME_DOWN;
            Item.fmt|=0x200;
        }
        else
        {
            m_nSortMode=SORT_NAME_UP;
            Item.fmt|=0x400;
        }
        break;
    case 3:
        if(m_nSortMode==SORT_FILE_UP)
        {
            m_nSortMode=SORT_FILE_DOWN;
            Item.fmt|=0x200;
        }
        else
        {
            m_nSortMode=SORT_FILE_UP;
            Item.fmt|=0x400;
        }
        break;
    case 2:
        if(m_nSortMode==SORT_STATUS_UP)
        {
            m_nSortMode=SORT_STATUS_DOWN;
            Item.fmt|=0x200;
        }
        else
        {
            m_nSortMode=SORT_STATUS_UP;
            Item.fmt|=0x400;
        }
        break;
    }
    m_List.SortItems((PFNLVCOMPARE)CompareItems,(DWORD_PTR)this);
    m_List.GetHeaderCtrl()->SetItem(pHeader->iItem,&Item);
}
void CSourceControlSearchDlg::OnAdd()
{
    CGDBEditSourceControl::TCategoryList aCategories;
    CGDBEditSourceControl::TRecordList aRecords;
    CGDBEditSourceControl::TFileList aFiles;
    for(int i=m_List.GetItemCount()-1;i>=0;--i)
    {
        if(!m_List.GetCheck(i))
            continue;
        SItem* pItem=(SItem*)m_List.GetItemData(i);
        if(pItem)
        {
            switch(pItem->m_eType)
            {
            case ITEM_RECORD:
                if(!theApp.m_GDBEditMgr.SaveRecord(pItem->GetRecord(),false))
                    continue;
                aRecords.push_back(pItem->GetRecord());
                break;
            case ITEM_CATEGORY:
                if(!theApp.m_GDBEditMgr.SaveCategory(pItem->GetCategory(),NULL))
                    continue;
                aCategories.push_back(pItem->GetCategory());
                break;
            }
            aFiles.push_back(pItem->GetFileName());
        }
        m_List.DeleteItem(i);
    }
    uint32 nFiles=aFiles.size();
    if(nFiles)
    {
        if(theApp.m_GDBEditMgr.GetSourceControl().AddMultiple(aFiles,L"",0)==true)
        {
            for(uint32 i=0;i<aRecords.size();++i)
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_ADDED_TO_SOURCE_CONTROL,aRecords[i]);
            for(uint32 i=0;i<aCategories.size();++i)
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_ADDED_TO_SOURCE_CONTROL,aCategories[i]);
        }
    }
}
void CSourceControlSearchDlg::OnSubmit()
{
    CGDBEditSourceControl::TSchemaList aSchemas;
    CGDBEditSourceControl::TCategoryList aCategories;
    CGDBEditSourceControl::TCategoryList aDeletedCategories;
    CGDBEditSourceControl::TRecordList aRecords;
    CGDBEditSourceControl::TRecordList aDeletedRecords;
    TOtherFileList aOther;
    CGDBEditSourceControl::TFileList aFiles;
    CGDBEditSourceControl::TFileList aDeletedFiles;
    for(int i=m_List.GetItemCount()-1;i>=0;--i)
    {
        if(!m_List.GetCheck(i))
            continue;
        SItem* pItem=(SItem*)m_List.GetItemData(i);
        if(pItem)
        {
            switch(pItem->m_eType)
            {
            case ITEM_RECORD:
                if(!theApp.m_GDBEditMgr.SaveRecord(pItem->GetRecord(),false))
                    continue;
                if(theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem->GetRecord())!=CGDBEditSourceControl::CHECKOUT_DELETE)
                {
                    aFiles.push_back(pItem->GetFileName());
                    aRecords.push_back(pItem->GetRecord());
                }
                else
                    aDeletedRecords.push_back(pItem->GetRecord());
                break;
            case ITEM_CATEGORY:
                if(!theApp.m_GDBEditMgr.SaveCategory(pItem->GetCategory(),NULL))
                    continue;
                if(theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pItem->GetCategory())!=CGDBEditSourceControl::CHECKOUT_DELETE)
                {
                    aFiles.push_back(pItem->GetFileName());
                    aCategories.push_back(pItem->GetCategory());
                }
                else
                    aDeletedCategories.push_back(pItem->GetCategory());
                break;
            case ITEM_SCHEMA:
                if(!theApp.m_GDBEditMgr.SaveSchema(pItem->GetSchema()))
                    continue;
                aFiles.push_back(pItem->GetFileName());
                aSchemas.push_back(pItem->GetSchema());
                break;
            case ITEM_FILE:
                if(!pItem->GetFile()->Save())
                    continue;
                aOther.push_back(pItem->GetFile());
                break;
            }
        }
        m_List.DeleteItem(i);
    }
    uint32 nFiles=aFiles.size();
    if(nFiles)
    {
        if(theApp.m_GDBEditMgr.GetSourceControl().CheckInMultiple(aFiles,L"",0)==true)
        {
            for(uint32 i=0;i<aRecords.size();++i)
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHECKED_IN,aRecords[i]);
            for(uint32 i=0;i<aCategories.size();++i)
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_CHECKED_IN,aCategories[i]);
            for(uint32 i=0;i<aSchemas.size();++i)
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_SCHEMA_CHECKED_IN,aSchemas[i]);
        }
    }
    if(aDeletedRecords.size() || aDeletedCategories.size())
    {
        for(uint32 i=0;i<aDeletedRecords.size();++i)
        {
            aDeletedRecords[i]->AddRef();
            if(theApp.m_GDBEditMgr.DeleteRecord(aDeletedRecords[i],true))
                aDeletedFiles.push_back(aDeletedRecords[i]->GetFileName());
            aDeletedRecords[i]->Release();
        }
        for(uint32 i=0;i<aDeletedCategories.size();++i)
        {
            aDeletedCategories[i]->AddRef();
            if(theApp.m_GDBEditMgr.DeleteCategory(aDeletedCategories[i],true))
                aDeletedFiles.push_back(aDeletedCategories[i]->GetFileName());
            aDeletedCategories[i]->Release();
        }
        theApp.m_GDBEditMgr.GetSourceControl().DeleteMultiple(aDeletedFiles,0);
    }
    if(aOther.size())
        for(uint32 i=0;i<aOther.size();++i)
            aOther[i]->SaveAndCheckIn();
}
void CSourceControlSearchDlg::OnRevert()
{
    CGDBEditSourceControl::TSchemaList aSchemas;
    CGDBEditSourceControl::TCategoryList aCategories;
    CGDBEditSourceControl::TRecordList aRecords;
    TOtherFileList aOther;
    CGDBEditSourceControl::TFileList aFiles;
    for(int i=m_List.GetItemCount()-1;i>=0;--i)
    {
        if(!m_List.GetCheck(i))
            continue;
        SItem* pItem=(SItem*)m_List.GetItemData(i);
        if(pItem)
        {
            switch(pItem->m_eType)
            {
            case ITEM_RECORD:
                aRecords.push_back(pItem->GetRecord());
                aFiles.push_back(pItem->GetFileName());
                break;
            case ITEM_CATEGORY:
                aCategories.push_back(pItem->GetCategory());
                aFiles.push_back(pItem->GetFileName());
                break;
            case ITEM_SCHEMA:
                aSchemas.push_back(pItem->GetSchema());
                aFiles.push_back(pItem->GetFileName());
                break;
            case ITEM_FILE:
                aOther.push_back(pItem->GetFile());
                break;
            }
        }
        m_List.DeleteItem(i);
    }
    uint32 nFiles=aFiles.size();
    if(nFiles)
    {
        if(theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOutMultiple(aFiles,L"",0)==true)
        {
            for(uint32 i=0;i<aSchemas.size();++i)
            {
                aSchemas[i]->Reload();
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_SCHEMA_UNDO_CHECK_OUT,aSchemas[i]);
            }
            for(uint32 i=0;i<aCategories.size();++i)
            {
                aCategories[i]->LoadFromFile();
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_CATEGORY_UNDO_CHECK_OUT,aCategories[i]);
            }
            for(uint32 i=0;i<aRecords.size();++i)
            {
                aRecords[i]->LoadFromFile();
                aRecords[i]->ResolveParentRecord();
                theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_UNDO_CHECK_OUT,aRecords[i]);
            }
        }
    }
    if(aOther.size())
        for(uint32 i=0;i<aOther.size();++i)
            aOther[i]->UndoIfCheckedOut();
}
