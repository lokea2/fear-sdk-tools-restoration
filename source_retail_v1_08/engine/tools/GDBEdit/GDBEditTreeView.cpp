#include "stdafx.h"
#include "sys/win/mpstrconv.h"
#include "GDBEditTreeView.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "MainFrm.h"
#include "RecordCopyDlg.h"
#include <atlbase.h>

IMPLEMENT_DYNCREATE(CGDBEditTreeView,CTreeView)

CGDBEditTreeView::STreeData::STreeData(HTREEITEM hItem,int nType,CGDBEditRef* pObject)
{
    m_hItem=hItem;
    m_nType=nType;
    m_pObject=pObject;
    switch(m_nType)
    {
    case CATEGORY:
    case RECORD:
        m_pObject->AddRef();
        break;
    }
}
CGDBEditTreeView::CGDBEditTreeView()
{
    m_pCutObject=NULL;
    m_bDrag=false;
    m_bLoading=false;
    m_bUpdating=false;
    m_pDragImageList=NULL;
    memset(&m_HitTest,0,sizeof(m_HitTest));
    m_nRecordClipboardFormat=RegisterClipboardFormat(L"GDBEditTreeRecord");
    m_nCategoryClipboardFormat=RegisterClipboardFormat(L"GDBEditTreeCategory");
}
CGDBEditTreeView::~CGDBEditTreeView()
{
    if(m_pCutObject)
    {
        m_pCutObject->Release();
        m_pCutObject=NULL;
    }
    if(::IsWindow(GetSafeHwnd()))
        GetTreeCtrl().DeleteAllItems();
}
void CGDBEditTreeView::CreateImages()
{
    m_Images.Create(16,16,ILC_COLOR24|ILC_MASK,11,0);
    m_Images.SetBkColor(GetSysColor(COLOR_WINDOW));
    m_nImages[0]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(134),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[1]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(140),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[4]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(137),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[5]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(139),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[2]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(136),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[3]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(141),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[6]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(214),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[7]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(138),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[8]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(213),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[9]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(223),IMAGE_ICON,16,16,LR_SHARED));
    m_nImages[10]=m_Images.Add((HICON)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(224),IMAGE_ICON,16,16,LR_SHARED));
    m_StateImages.Create(142,7,0,RGB(255,0,255));
}
void CGDBEditTreeView::ApplySettings()
{
    m_bDoubleClick=theApp.GetProfileInt(L"Tree Control",L"Single.Click.Activate",1)!=0;
    if(theApp.GetProfileInt(L"Tree Control",L"Track.Select",1))
        ModifyStyle(0,TVS_TRACKSELECT,SWP_FRAMECHANGED);
    else
        ModifyStyle(TVS_TRACKSELECT,0,SWP_FRAMECHANGED);
    if(theApp.GetProfileInt(L"Tree Control",L"Single.Click.Expand",0))
        ModifyStyle(0,TVS_SINGLEEXPAND,SWP_FRAMECHANGED);
    else
        ModifyStyle(TVS_SINGLEEXPAND,0,SWP_FRAMECHANGED);
}
bool CGDBEditTreeView::IsItemVisible(HTREEITEM hItem)
{
    for(HTREEITEM hParent=GetTreeCtrl().GetParentItem(hItem);hParent;hParent=GetTreeCtrl().GetParentItem(hParent))
    {
        if(!(GetTreeCtrl().GetItemState(hParent,TVIS_EXPANDED)&TVIS_EXPANDED))
            return false;
    }
    return true;
}
void CGDBEditTreeView::DisplayCutAllChildren(HTREEITEM hItem,bool bCut)
{
#line 638
    LTASSERT(hItem,"CGDBEditTreeView::DisplayCutAllChildren");
    GetTreeCtrl().SetItemState(hItem,bCut ? TVIS_CUT : 0,TVIS_CUT);
    for(HTREEITEM hChild=GetTreeCtrl().GetChildItem(hItem);hChild;hChild=GetTreeCtrl().GetNextSiblingItem(hChild))
        DisplayCutAllChildren(hChild,bCut);
}
// Categories before records, then by name
int CALLBACK CGDBEditTreeView::CompareItems(LPARAM lParam1,LPARAM lParam2,LPARAM lParamSort)
{
    STreeData* pA=(STreeData*)lParam1;
    STreeData* pB=(STreeData*)lParam2;
    switch(pA->m_nType)
    {
    case STreeData::DATABASE:
    case STreeData::CATEGORY:
        switch(pB->m_nType)
        {
        case STreeData::DATABASE:
        case STreeData::CATEGORY:
            {
                CGDBEditCategory* pObjectA=static_cast<CGDBEditCategory*>(pA->m_pObject);
                CGDBEditCategory* pObjectB=static_cast<CGDBEditCategory*>(pB->m_pObject);
                return LTStrICmp(pObjectA->GetName(),pObjectB->GetName());
            }
        }
        return -1;
    default:
        switch(pB->m_nType)
        {
        case STreeData::DATABASE:
        case STreeData::CATEGORY:
            return 1;
        }
        CGDBEditRecord* pObjectA=static_cast<CGDBEditRecord*>(pA->m_pObject);
        CGDBEditRecord* pObjectB=static_cast<CGDBEditRecord*>(pB->m_pObject);
        return LTStrICmp(pObjectA->GetName(),pObjectB->GetName());
    }
}
void CGDBEditTreeView::SortChildren(HTREEITEM hParent, LPARAM lParamSort)
{
    TVSORTCB Sort;
    Sort.hParent=hParent;
    Sort.lParam=lParamSort;
    Sort.lpfnCompare=CompareItems;
    GetTreeCtrl().SortChildrenCB(&Sort);
}
HTREEITEM CGDBEditTreeView::FindItem(CGDBEditRef* pObject)
{
    std::vector<STreeItem>::iterator it=std::find(m_Items.begin(),m_Items.end(),pObject);
    if(it==m_Items.end())
        return NULL;
    return it->m_hItem;
}

// The icon of a category, by its kind and whether it is open
bool CGDBEditTreeView::UpdateItemImage(CGDBEditCategory* pCategory)
{
    if(pCategory->GetSpecialID())
        return true;
    HTREEITEM hItem=FindItem(pCategory);
    if(!hItem)
        return false;
    if(GetTreeCtrl().GetItemState(hItem,TVIS_EXPANDED) & TVIS_EXPANDED)
    {
        if(pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
            GetTreeCtrl().SetItemImage(hItem,m_nImages[5],m_nImages[5]);
        else
            GetTreeCtrl().SetItemImage(hItem,m_nImages[1],m_nImages[1]);
    }
    else
    {
        if(pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
            GetTreeCtrl().SetItemImage(hItem,m_nImages[4],m_nImages[4]);
        else
            GetTreeCtrl().SetItemImage(hItem,m_nImages[0],m_nImages[0]);
    }
    return true;
}

// A category without children left is not open any more
bool CGDBEditTreeView::UpdateItemChildren(CGDBEditCategory* pCategory)
{
    HTREEITEM hItem=FindItem(pCategory);
    if(!hItem)
        return false;
    if(!GetTreeCtrl().GetChildItem(hItem))
    {
        GetTreeCtrl().SetItemState(hItem,0,TVIS_EXPANDED);
        UpdateItemImage(pCategory);
    }
    return true;
}

// The state in source control, as the picture in the tree shows it
int CGDBEditTreeView::GetItemState(CGDBEditCategory* pCategory)
{
    if(pCategory->GetSpecialID())
        return ITEM_STATE_UNKNOWN;
    HTREEITEM hItem=FindItem(pCategory);
    if(!hItem)
        return ITEM_STATE_UNKNOWN;
    switch(GetTreeCtrl().GetItemState(hItem,TVIS_STATEIMAGEMASK)>>12)
    {
    case 1:
        return ITEM_STATE_CHECKED_IN;
    case 3:
        return ITEM_STATE_NOT_MANAGED;
    case 4:
        return ITEM_STATE_OTHER_USER;
    case 2:
    case 8:
        return ITEM_STATE_CHECKED_OUT;
    case 9:
        return ITEM_STATE_IMPORTED_CHECKED_OUT;
    case 10:
        return ITEM_STATE_IMPORTED;
    }
    return ITEM_STATE_UNKNOWN;
}
int CGDBEditTreeView::GetItemState(CGDBEditRecord* pRecord)
{
    HTREEITEM hItem=FindItem(pRecord);
    if(!hItem)
        return ITEM_STATE_UNKNOWN;
    switch(GetTreeCtrl().GetItemState(hItem,TVIS_STATEIMAGEMASK)>>12)
    {
    case 1:
        return ITEM_STATE_CHECKED_IN;
    case 3:
        return ITEM_STATE_NOT_MANAGED;
    case 4:
        return ITEM_STATE_OTHER_USER;
    case 2:
    case 8:
        return ITEM_STATE_CHECKED_OUT;
    case 9:
        return ITEM_STATE_IMPORTED_CHECKED_OUT;
    case 10:
        return ITEM_STATE_IMPORTED;
    }
    return ITEM_STATE_UNKNOWN;
}

// The state in source control, asked from the server
int CGDBEditTreeView::GetItemSourceState(CGDBEditCategory* pCategory)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        return ITEM_STATE_UNKNOWN;
    ISourceControlProviderPtr pProvider=theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if(pProvider==NULL)
        return ITEM_STATE_UNKNOWN;
    if(!pCategory->GetFileName()[0])
        return ITEM_STATE_NOT_MANAGED;
    try
    {
        CComBSTR bstrServer;
        unsigned long dwStatus;
        VARIANT_BOOL bCheckedOut;
        pProvider->MapPathLocalToServer(pCategory->GetFileName(),&bstrServer);
        pProvider->GetFileStatus((const wchar_t*)bstrServer,&dwStatus);
        pProvider->FileCheckedOutByThisUser(pCategory->GetFileName(),&bCheckedOut);
        if(bCheckedOut==VARIANT_TRUE)
            return ITEM_STATE_CHECKED_OUT;
        pProvider->FileCheckedOutByAnotherUser(pCategory->GetFileName(),&bCheckedOut);
        if(bCheckedOut==VARIANT_TRUE)
            return ITEM_STATE_OTHER_USER;
        if(dwStatus & eStatusFlags_Imported)
            return ITEM_STATE_IMPORTED;
        VARIANT_BOOL bExists;
        pProvider->ExistsLocalOnServer(pCategory->GetFileName(),&bExists);
        if(bExists==VARIANT_TRUE)
            return ITEM_STATE_CHECKED_IN;
        return ITEM_STATE_NOT_MANAGED;
    }
    catch(_com_error&)
    {
        return ITEM_STATE_UNKNOWN;
    }
}
int CGDBEditTreeView::GetItemSourceState(CGDBEditRecord* pRecord)
{
    if(pRecord->IsCompare())
        return ITEM_STATE_UNKNOWN;
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        return ITEM_STATE_UNKNOWN;
    ISourceControlProviderPtr pProvider=theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if(pProvider==NULL)
        return ITEM_STATE_UNKNOWN;
    if(!pRecord->GetFileName()[0])
        return ITEM_STATE_NOT_MANAGED;
    try
    {
        CComBSTR bstrServer;
        unsigned long dwStatus;
        VARIANT_BOOL bCheckedOut;
        pProvider->MapPathLocalToServer(pRecord->GetFileName(),&bstrServer);
        pProvider->GetFileStatus((const wchar_t*)bstrServer,&dwStatus);
        pProvider->FileCheckedOutByThisUser(pRecord->GetFileName(),&bCheckedOut);
        if(bCheckedOut==VARIANT_TRUE)
            return ITEM_STATE_CHECKED_OUT;
        pProvider->FileCheckedOutByAnotherUser(pRecord->GetFileName(),&bCheckedOut);
        if(bCheckedOut==VARIANT_TRUE)
            return ITEM_STATE_OTHER_USER;
        if(dwStatus & eStatusFlags_Imported)
            return ITEM_STATE_IMPORTED;
        VARIANT_BOOL bExists;
        pProvider->ExistsLocalOnServer(pRecord->GetFileName(),&bExists);
        if(bExists==VARIANT_TRUE)
            return ITEM_STATE_CHECKED_IN;
        return ITEM_STATE_NOT_MANAGED;
    }
    catch(_com_error&)
    {
        return ITEM_STATE_UNKNOWN;
    }
}

// The name and the state of an item
void CGDBEditTreeView::UpdateItemText(CGDBEditRecord* pRecord,bool bForce)
{
    HTREEITEM hItem=FindItem(pRecord);
    if(hItem)
    {
        GetTreeCtrl().SetItemText(hItem,pRecord->GetName());
        UpdateItem(pRecord,bForce);
    }
}
void CGDBEditTreeView::UpdateItemText(CGDBEditCategory* pCategory,bool bForce)
{
    HTREEITEM hItem=FindItem(pCategory);
    if(hItem)
    {
        GetTreeCtrl().SetItemText(hItem,pCategory->GetName());
        UpdateItem(pCategory,bForce);
    }
}

// The menu of the right button for the state of the item
CMenu* CGDBEditTreeView::GetRecordMenu(CGDBEditRecord* pRecord)
{
    switch(GetItemSourceState(pRecord))
    {
    case ITEM_STATE_NOT_MANAGED:
        return &m_RecordMenuNotManaged;
    case ITEM_STATE_CHECKED_IN:
        return &m_RecordMenuCheckedIn;
    case ITEM_STATE_CHECKED_OUT:
        return &m_RecordMenuCheckedOut;
    case ITEM_STATE_OTHER_USER:
        return &m_RecordMenuOtherUser;
    case ITEM_STATE_IMPORTED:
        return &m_RecordMenuImported;
    }
    return &m_RecordMenu;
}
CMenu* CGDBEditTreeView::GetCategoryMenu(CGDBEditCategory* pCategory)
{
    if(pCategory->GetSpecialID() || !pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
        return &m_CategoryMenu;
    switch(GetItemSourceState(pCategory))
    {
    case ITEM_STATE_NOT_MANAGED:
        return &m_CategoryMenuNotManaged;
    case ITEM_STATE_CHECKED_IN:
        return &m_CategoryMenuCheckedIn;
    case ITEM_STATE_CHECKED_OUT:
        return &m_CategoryMenuCheckedOut;
    case ITEM_STATE_OTHER_USER:
        return &m_CategoryMenuOtherUser;
    case ITEM_STATE_IMPORTED:
        return &m_CategoryMenuImported;
    }
    return &m_CategoryMenu;
}

// The name of the item as text for other programs
bool CGDBEditTreeView::SetClipboardText(const char* szText)
{
    HGLOBAL hData=GlobalAlloc(GMEM_MOVEABLE,strlen(szText)+1);
    if(!hData)
        return false;
    char* pText=(char*)GlobalLock(hData);
    if(!pText)
    {
        GlobalFree(hData);
        return false;
    }
    LTStrCpy(pText,szText,strlen(szText)+1);
    GlobalUnlock(hData);
    return SetClipboardData(CF_TEXT,hData)!=NULL;
}
bool CGDBEditTreeView::SetClipboardText(const wchar_t* szText)
{
    HGLOBAL hData=GlobalAlloc(GMEM_MOVEABLE,(wcslen(szText)+1)*sizeof(wchar_t));
    if(!hData)
        return false;
    wchar_t* pText=(wchar_t*)GlobalLock(hData);
    if(!pText)
    {
        GlobalFree(hData);
        return false;
    }
    LTStrCpy(pText,szText,wcslen(szText)+1);
    GlobalUnlock(hData);
    SetClipboardData(CF_UNICODETEXT,hData);
    return SetClipboardText(MPW2A(szText));
}

// Whether the item of the clipboard can be pasted at an item
bool CGDBEditTreeView::IsCompatibleClipboardFormat(STreeData* pItemData)
{
    if(!pItemData)
    {
#line 1763
        LTASSERT(pItemData,"CGDBEditTreeView::IsCompatibleClipboardFormat");
        return false;
    }
    CGDBEditCategory* pCategory=NULL;
    switch(pItemData->m_nType)
    {
    case STreeData::DATABASE:
        return false;
    case STreeData::CATEGORY:
        pCategory=static_cast<CGDBEditCategory*>(pItemData->m_pObject);
        break;
    case STreeData::RECORD:
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pItemData->m_pObject);
            if(!pRecord)
                return false;
            pCategory=pRecord->m_pParent;
        }
        break;
    }
    if(!pCategory)
        return false;
    if(IsClipboardFormatAvailable(m_nCategoryClipboardFormat))
    {
        if(!OpenClipboard())
            return false;
        HANDLE hData=GetClipboardData(m_nCategoryClipboardFormat);
        if(!hData)
        {
            CloseClipboard();
            return false;
        }
        {
            SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
            if(pData && pData->m_nProcessId==GetCurrentProcessId())
            {
                bool bValid=IsDestinationValid(static_cast<CGDBEditCategory*>(pData->m_pObject),pCategory,pData->m_nOperation);
                CloseClipboard();
                return bValid;
            }
        }
        CloseClipboard();
        return false;
    }
    if(IsClipboardFormatAvailable(m_nRecordClipboardFormat))
    {
        if(!OpenClipboard())
            return false;
        HANDLE hData=GetClipboardData(m_nRecordClipboardFormat);
        if(hData)
        {
            SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
            if(pData && pData->m_nProcessId==GetCurrentProcessId() && pData->m_pObject)
            {
                bool bValid=IsDestinationValid(static_cast<CGDBEditRecord*>(pData->m_pObject),pCategory,pData->m_nOperation);
                CloseClipboard();
                return bValid;
            }
        }
        CloseClipboard();
        return false;
    }
    return false;
}

// Pasting. The category of the selected item is the destination
bool CGDBEditTreeView::CopyCategory(SClipboardData* pData)
{
    if(pData->m_nOperation!=CLIPBOARD_COPY)
        return false;
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return false;
    STreeData* pItemData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pItemData)
        return false;
    CGDBEditCategory* pDest;
    switch(pItemData->m_nType)
    {
    case STreeData::CATEGORY:
    {
        pDest=static_cast<CGDBEditCategory*>(pItemData->m_pObject);
        break;
    }
    case STreeData::RECORD:
    {
        pDest=static_cast<CGDBEditRecord*>(pItemData->m_pObject)->m_pParent;
        break;
    }
    default:
        return false;
    }
    int nMethod;
    if(pData->m_nOperation==CLIPBOARD_CUT || (GetAsyncKeyState(VK_SHIFT) & 0x8000))
        nMethod=0;
    else
    {
        CRecordCopyDlg Dlg;
        if(Dlg.DoModal()!=IDOK)
            return false;
        nMethod=Dlg.m_nCopyMethod;
    }
    CGDBEditCategory* pNewCategory=NULL;
    switch(nMethod)
    {
    case 0:
    {
        pNewCategory=theApp.m_GDBEditMgr.CopyCategory_Clone(pDest,static_cast<CGDBEditCategory*>(pData->m_pObject),true);
        if(!pNewCategory)
        {
            if(!theApp.m_bSilent)
                MessageBox(L"Unknown Error.",L"Category Paste Failed",MB_ICONERROR);
            return false;
        }
        break;
    }
    case 1:
    {
        pNewCategory=theApp.m_GDBEditMgr.CopyCategory_Reference(pDest,static_cast<CGDBEditCategory*>(pData->m_pObject),true);
        if(!pNewCategory)
        {
            if(!theApp.m_bSilent)
                MessageBox(L"Unknown Error.",L"Category Paste Failed",MB_ICONERROR);
            return false;
        }
        break;
    }
    }
    if(!pNewCategory)
        return false;
    return true;
}
bool CGDBEditTreeView::MoveCategory(SClipboardData* pData)
{
    if(pData->m_nOperation!=CLIPBOARD_CUT)
        return false;
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return false;
    STreeData* pItemData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pItemData)
        return false;
    CGDBEditCategory* pDest;
    switch(pItemData->m_nType)
    {
    case STreeData::CATEGORY:
        pDest=static_cast<CGDBEditCategory*>(pItemData->m_pObject);
        break;
    case STreeData::RECORD:
        pDest=static_cast<CGDBEditRecord*>(pItemData->m_pObject)->m_pParent;
        break;
    default:
        return false;
    }
    CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData->m_pObject);
    if(pDest==pCategory->m_pParent)
    {
        if(!theApp.m_bSilent)
            MessageBox(L"The destination and source categories are the same.",L"Category Paste Failed",MB_ICONERROR);
        DisplayCutAllChildren(TVI_ROOT,false);
        return false;
    }
    if(!theApp.m_GDBEditMgr.MoveCategory(pDest,pCategory))
    {
        if(!theApp.m_bSilent)
            MessageBox(L"Invalid destination category.",L"Category Paste Failed",MB_ICONERROR);
        DisplayCutAllChildren(TVI_ROOT,false);
        return false;
    }
    return true;
}
bool CGDBEditTreeView::CopyRecord(SClipboardData* pData)
{
    if(pData->m_nOperation!=CLIPBOARD_COPY)
        return false;
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return false;
    STreeData* pItemData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pItemData)
        return false;
    CGDBEditCategory* pDest;
    switch(pItemData->m_nType)
    {
    case STreeData::CATEGORY:
    {
        pDest=static_cast<CGDBEditCategory*>(pItemData->m_pObject);
        break;
    }
    case STreeData::RECORD:
    {
        pDest=static_cast<CGDBEditRecord*>(pItemData->m_pObject)->m_pParent;
        break;
    }
    default:
        return false;
    }
    int nMethod;
    if(pData->m_nOperation==CLIPBOARD_CUT || (GetAsyncKeyState(VK_SHIFT) & 0x8000))
        nMethod=0;
    else
    {
        CRecordCopyDlg Dlg;
        if(Dlg.DoModal()!=IDOK)
            return false;
        nMethod=Dlg.m_nCopyMethod;
    }
    CGDBEditRecord* pNewRecord=NULL;
    switch(nMethod)
    {
    case 0:
    {
        pNewRecord=theApp.m_GDBEditMgr.CopyRecord_Clone(pDest,static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        if(!pNewRecord)
        {
            if(!theApp.m_bSilent)
                MessageBox(L"The destination category may be of the incorrect schema.",L"Record Paste Failed",MB_ICONERROR);
            return false;
        }
        break;
    }
    case 1:
    {
        pNewRecord=theApp.m_GDBEditMgr.CopyRecord_Reference(pDest,static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        if(!pNewRecord)
        {
            if(!theApp.m_bSilent)
                MessageBox(L"The destination category may be of the incorrect schema.",L"Record Paste Failed",MB_ICONERROR);
            return false;
        }
        break;
    }
    }
    if(!pNewRecord)
        return false;
    return true;
}
bool CGDBEditTreeView::MoveRecord(SClipboardData* pData)
{
    if(pData->m_nOperation!=CLIPBOARD_CUT)
        return false;
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return false;
    STreeData* pItemData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pItemData)
        return false;
    CGDBEditCategory* pDest;
    switch(pItemData->m_nType)
    {
    case STreeData::CATEGORY:
        pDest=static_cast<CGDBEditCategory*>(pItemData->m_pObject);
        break;
    case STreeData::RECORD:
        pDest=static_cast<CGDBEditRecord*>(pItemData->m_pObject)->m_pParent;
        break;
    default:
        return false;
    }
    CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pData->m_pObject);
    if(pDest==pRecord->m_pParent)
    {
        if(!theApp.m_bSilent)
            MessageBox(L"The destination and source categories are the same.",L"Record Paste Failed",MB_ICONERROR);
        DisplayCutAllChildren(TVI_ROOT,false);
        return false;
    }
    theApp.m_GDBEditMgr.MoveRecord(pDest,pRecord,false);
    return true;
}
bool CGDBEditTreeView::IsDestinationValid(CGDBEditCategory* pCategorySrc,CGDBEditCategory* pCategoryDest,int nOperation)
{
#line 1866
    LTASSERT(pCategorySrc,"CGDBEditTreeView::IsDestinationValid (CGDBEditCategory)");
    LTASSERT(pCategoryDest,"CGDBEditTreeView::IsDestinationValid (CGDBEditCategory)");
    if(!pCategorySrc || !pCategoryDest)
        return false;
    if(pCategorySrc->m_dwFlags & CATEGORY_FLAG_SYSTEM)
    {
        if((pCategoryDest->m_dwFlags & CATEGORY_FLAG_SYSTEM)==CATEGORY_FLAG_SYSTEM)
            return true;
        return false;
    }
    CGDBEditCategory* pParent=pCategoryDest;
    while(pParent)
    {
        if(pParent==pCategorySrc)
            return false;
        pParent=pParent->m_pParent;
    }
    CGDBEditCategory* pSystemSrc=theApp.m_GDBEditMgr.GetSystemCategory(pCategorySrc);
    CGDBEditCategory* pSystemDest=theApp.m_GDBEditMgr.GetSystemCategory(pCategoryDest);
    if(pSystemSrc!=pSystemDest)
        return false;
    if(pCategorySrc->m_pParent==pCategoryDest && nOperation==1)
        return false;
    return true;
}
bool CGDBEditTreeView::IsDestinationValid(CGDBEditRecord* pRecordSrc,CGDBEditCategory* pCategoryDest,int nOperation)
{
#line 1911
    LTASSERT(pRecordSrc,"CGDBEditTreeView::IsDestinationValid (CGDBEditRecord)");
    LTASSERT(pCategoryDest,"CGDBEditTreeView::IsDestinationValid (CGDBEditRecord)");
    if(!pRecordSrc || !pCategoryDest)
        return false;
    CGDBEditCategory* pSrc=theApp.m_GDBEditMgr.GetSystemCategory(pRecordSrc->m_pParent);
    CGDBEditCategory* pDest=theApp.m_GDBEditMgr.GetSystemCategory(pCategoryDest);
    if(pSrc==pDest)
    {
        if(pRecordSrc->m_pParent==pCategoryDest && nOperation==1)
            return false;
        return true;
    }
    if(pSrc->m_pSchema==pDest->m_pSchema)
        return true;
    return false;
}
HTREEITEM CGDBEditTreeView::InsertCategory(CGDBEditCategory* pCategory,HTREEITEM hParent)
{
    const wchar_t* szName=pCategory->GetName();
    char bExpanded=false;
    if(!pCategory->m_aCategories.empty() || !pCategory->m_aRecords.empty())
    {
        // Both ways are the same in the original too
        if(hParent==TVI_ROOT || !GetTreeCtrl().GetParentItem(hParent))
            bExpanded=false;
    }
    int nImage;
    switch(pCategory->GetSpecialID())
    {
    case 1:
        nImage=5;
        bExpanded=true;
        break;
    default:
        nImage=pCategory->TestFlag(CATEGORY_FLAG_SYSTEM)==true ? 4 : 0;
        break;
    }
    if(pCategory->TestFlag(CATEGORY_FLAG_SYSTEM))
        nImage=m_nImages[nImage+bExpanded];
    else if(!pCategory->m_pSchema)
        nImage=m_nImages[nImage+bExpanded];
    else
        nImage=m_nImages[nImage+bExpanded];
    HTREEITEM hItem=GetTreeCtrl().InsertItem(szName,nImage,nImage,hParent==TVI_ROOT ? m_hRoot : hParent,TVI_LAST);
    GetTreeCtrl().SetItemData(hItem,(DWORD)new STreeData(hItem,STreeData::CATEGORY,pCategory));
    GetTreeCtrl().SetItemState(hItem,bExpanded ? TVIS_EXPANDED : 0,TVIS_EXPANDED);
    STreeItem Item={hItem,pCategory};
    m_Items.push_back(Item);
    UpdateItem(pCategory,false);
    const std::vector<CGDBEditCategory*>& aCategories=pCategory->GetCategoryList();
    for(uint32 i=0;i<aCategories.size();++i)
        InsertCategory(aCategories[i],hItem);
    const std::vector<CGDBEditRecord*>& aRecords=pCategory->GetRecordList();
    for(uint32 i=0;i<aRecords.size();++i)
        InsertRecord(aRecords[i],hItem);
    if(hParent!=TVI_ROOT)
        SortChildren(hParent);
    return hItem;
}
HTREEITEM CGDBEditTreeView::InsertRecord(CGDBEditRecord* pRecord,HTREEITEM hParent)
{
    const wchar_t* szName=pRecord->GetName();
    int nImage;
    switch(pRecord->IsCompare())
    {
    case TRUE:
        nImage=8;
        break;
    default:
        nImage=7;
        break;
    }
    // Dead code of the authors, thrown away by the compiler. The exe proves that it stood in front of the `new` below:
    // the exception table of the function (4e3934) has four states without an action that nest as provider, try,
    // path argument, catch, and the frame keeps the 4 bytes of the pointer. One call with one path, no more.
    // Which call it was, the condition and the exact place are not known: these are ours.
    if(false)
    {
        ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
        if(pProvider!=NULL)
        {
            try
            {
                VARIANT_BOOL bExists;
                pProvider->ExistsLocalOnServer(pRecord->GetFileName(),&bExists);
                if(bExists == VARIANT_FALSE)
                    nImage=7;
            }
            catch(_com_error&)
            {
            }
        }
    }
    HTREEITEM hItem=GetTreeCtrl().InsertItem(szName,m_nImages[nImage],m_nImages[nImage],hParent,TVI_LAST);
    GetTreeCtrl().SetItemData(hItem,(DWORD)new STreeData(hItem,STreeData::RECORD,pRecord));
    STreeItem Item={hItem,pRecord};
    m_Items.push_back(Item);
    UpdateItemText(pRecord,false);
    SortChildren(hParent);
    return hItem;
}
void CGDBEditTreeView::OnUpdate(CView* pSender,LPARAM lHint,CObject* pHint)
{
    CTreeView::OnUpdate(pSender,lHint,pHint);
}
bool CGDBEditTreeView::BuildTree()
{
    m_bLoading=true;
    GetTreeCtrl().DeleteAllItems();
    if(!theApp.m_GDBEditMgr.m_aSchemas.empty())
    {
        m_hRoot=GetTreeCtrl().InsertItem(theApp.m_GDBEditMgr.GetDatabaseName(),m_nImages[3],m_nImages[3]);
        GetTreeCtrl().SetItemData(m_hRoot,(DWORD)new STreeData(m_hRoot));
        GetTreeCtrl().SetItemState(m_hRoot,0xF0,0xF0);
        for(uint32 i=0;i<theApp.m_GDBEditMgr.m_aCategories.size();++i)
            InsertCategory(theApp.m_GDBEditMgr.m_aCategories[i],m_hRoot);
    }
    m_bLoading=false;
    return true;
}
void CGDBEditTreeView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    SetRedraw(FALSE);
    BuildTree();
    SetRedraw(TRUE);
    ApplySettings();
}
int CGDBEditTreeView::OnDatabaseNotify(uint32 nMessage,void* pData,void* pUser)
{
    CGDBEditTreeView* pTree=static_cast<CGDBEditTreeView*>(pUser);
    switch(nMessage)
    {
    case GDBEDIT_NOTIFY_OPENING:
        pTree->m_bLoading=true;
        break;
    case GDBEDIT_NOTIFY_OPENED:
        pTree->m_bLoading=false;
        break;
    case GDBEDIT_NOTIFY_REFRESHING:
        pTree->m_bUpdating=true;
        break;
    case GDBEDIT_NOTIFY_REFRESHED:
        pTree->m_bUpdating=false;
        break;
    case GDBEDIT_NOTIFY_CLOSED:
        pTree->GetTreeCtrl().DeleteAllItems();
        break;
    case GDBEDIT_NOTIFY_RECORD_CREATED:
        if(!pTree->m_bLoading)
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pData);
            HTREEITEM hItem=pTree->FindItem(pRecord);
            if(hItem && !pTree->m_bUpdating)
                pTree->UpdateItem(pRecord,true);
            else
            {
                HTREEITEM hParent=pTree->FindItem(pRecord->m_pParent);
                if(!hParent)
                    break;
                hItem=pTree->InsertRecord(pRecord,hParent);
                pTree->UpdateItemImage(pRecord->m_pParent);
                pTree->UpdateItem(pRecord,true);
                if(pTree->m_bUpdating)
                    break;
            }
            HTREEITEM hParent=pTree->GetTreeCtrl().GetParentItem(hItem);
            if(hParent!=TVI_ROOT)
                pTree->GetTreeCtrl().Expand(hParent,TVE_EXPAND);
            pTree->GetTreeCtrl().EditLabel(hItem);
        }
        break;
    case GDBEDIT_NOTIFY_RECORD_ADDED:
        if(!pTree->m_bLoading)
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pData);
            if(pTree->FindItem(pRecord))
                break;
            HTREEITEM hParent=pTree->FindItem(pRecord->m_pParent);
            if(hParent)
            {
                pTree->InsertRecord(pRecord,hParent);
                pTree->UpdateItemImage(pRecord->m_pParent);
            }
        }
        break;
    case GDBEDIT_NOTIFY_RECORD_DELETED:
        if(!pTree->m_bLoading && !(theApp.m_dwFlags & (OPTION_QUIET_CLOSE|OPTION_REFRESHING)))
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pData);
            HTREEITEM hItem=pTree->FindItem(pRecord);
            if(hItem)
            {
                CGDBEditCategory* pParent=pRecord->m_pParent;
                pTree->RemoveItem(pRecord);
                pTree->GetTreeCtrl().DeleteItem(hItem);
                if(pParent)
                    pTree->UpdateItemChildren(pParent);
            }
        }
        break;
    case GDBEDIT_NOTIFY_RECORD_MOVED:
        if(!pTree->m_bLoading)
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pData);
            HTREEITEM hItem=pTree->FindItem(pRecord);
            if(hItem)
            {
                CGDBEditCategory* pParent=pRecord->m_pParent;
                CGDBEditCategory* pOldParent=NULL;
                HTREEITEM hOldParent=pTree->GetTreeCtrl().GetParentItem(hItem);
                // An error of the authors: this is the STreeData of the item, not its category, and it is never found
                if(hOldParent)
                    pOldParent=(CGDBEditCategory*)pTree->GetTreeCtrl().GetItemData(hItem);
                pTree->RemoveItem(pRecord);
                pTree->GetTreeCtrl().DeleteItem(hItem);
                if(pOldParent)
                    pTree->UpdateItemChildren(pOldParent);
                pTree->InsertRecord(pRecord,pTree->FindItem(pRecord->m_pParent));
                if(pParent)
                    pTree->UpdateItemChildren(pParent);
                pTree->UpdateItem(pRecord,true);
            }
        }
        break;
    case GDBEDIT_NOTIFY_CATEGORY_CREATED:
        if(!pTree->m_bLoading)
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData);
            HTREEITEM hItem=pTree->FindItem(pCategory);
            if(!hItem || pTree->m_bUpdating)
            {
                HTREEITEM hParent=pTree->FindItem(pCategory->m_pParent);
                if(!hParent)
                    break;
                hItem=pTree->InsertCategory(pCategory,hParent);
                pTree->UpdateItemImage(pCategory->m_pParent);
                if(pTree->m_bUpdating)
                    break;
            }
            HTREEITEM hParent=pTree->GetTreeCtrl().GetParentItem(hItem);
            if(hParent!=TVI_ROOT)
                pTree->GetTreeCtrl().Expand(hParent,TVE_EXPAND);
            pTree->GetTreeCtrl().EditLabel(hItem);
        }
        break;
    case GDBEDIT_NOTIFY_CATEGORY_ADDED:
        if(!pTree->m_bLoading)
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData);
            if(pTree->FindItem(pCategory))
                break;
            HTREEITEM hParent;
            if(pCategory->m_pParent)
                hParent=pTree->FindItem(pCategory->m_pParent);
            else
                hParent=TVI_ROOT;
            if(!hParent)
                break;
            pTree->InsertCategory(pCategory,hParent);
            if(pCategory->m_pParent)
                pTree->UpdateItemImage(pCategory->m_pParent);
        }
        break;
    case GDBEDIT_NOTIFY_CATEGORY_DELETED:
        if(!pTree->m_bLoading)
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData);
            HTREEITEM hItem=pTree->FindItem(pCategory);
            if(hItem)
            {
                CGDBEditCategory* pParent=pCategory->m_pParent;
                pTree->RemoveItem(pCategory);
                pTree->GetTreeCtrl().DeleteItem(hItem);
                if(pParent)
                    pTree->UpdateItemChildren(pParent);
            }
        }
        break;
    case GDBEDIT_NOTIFY_CATEGORY_MOVED:
        if(!pTree->m_bLoading)
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData);
            HTREEITEM hItem=pTree->FindItem(pCategory);
            if(hItem)
            {
                CGDBEditCategory* pParent=pCategory->m_pParent;
                pTree->RemoveItem(pCategory);
                pTree->GetTreeCtrl().DeleteItem(hItem);
                pTree->InsertCategory(pCategory,pTree->FindItem(pCategory->m_pParent));
                if(pParent)
                    pTree->UpdateItemChildren(pParent);
            }
        }
        break;
    case GDBEDIT_NOTIFY_RECORD_RENAMED:
        if(!pTree->m_bLoading)
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditMgr::SRenameRecord*>(pData)->m_pRecord;
            HTREEITEM hItem=pTree->FindItem(pRecord);
            if(hItem)
            {
                pTree->GetTreeCtrl().SetItemText(hItem,pRecord->GetName());
                HTREEITEM hParent=pTree->GetTreeCtrl().GetParentItem(hItem);
                if(hParent)
                    pTree->SortChildren(hParent);
            }
        }
        break;
    case GDBEDIT_NOTIFY_CATEGORY_RENAMED:
        if(!pTree->m_bLoading)
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditMgr::SRenameCategory*>(pData)->m_pCategory;
            HTREEITEM hItem=pTree->FindItem(pCategory);
            if(hItem)
            {
                pTree->GetTreeCtrl().SetItemText(hItem,pCategory->GetName());
                HTREEITEM hParent=pTree->GetTreeCtrl().GetParentItem(hItem);
                if(hParent)
                    pTree->SortChildren(hParent);
            }
        }
        break;
    case GDBEDIT_NOTIFY_RECORD_ADDED_TO_SOURCE_CONTROL:
    case GDBEDIT_NOTIFY_RECORD_CHECKED_OUT:
    case 42:
    case GDBEDIT_NOTIFY_RECORD_CHECKED_OUT_DELETE:
    case GDBEDIT_NOTIFY_RECORD_CHECKED_IN:
    case GDBEDIT_NOTIFY_RECORD_UNDO_CHECK_OUT:
        pTree->UpdateItemText(static_cast<CGDBEditRecord*>(pData),true);
        break;
    case GDBEDIT_NOTIFY_RECORD_GET_LATEST:
        pTree->UpdateItem(static_cast<CGDBEditRecord*>(pData),true);
        break;
    case GDBEDIT_NOTIFY_CATEGORY_ADDED_TO_SOURCE_CONTROL:
    case GDBEDIT_NOTIFY_CATEGORY_CHECKED_OUT:
    case 49:
    case GDBEDIT_NOTIFY_CATEGORY_CHECKED_OUT_DELETE:
    case GDBEDIT_NOTIFY_CATEGORY_CHECKED_IN:
    case GDBEDIT_NOTIFY_CATEGORY_UNDO_CHECK_OUT:
    case GDBEDIT_NOTIFY_CATEGORY_GET_LATEST:
        pTree->UpdateItemText(static_cast<CGDBEditCategory*>(pData),true);
        break;
    case GDBEDIT_NOTIFY_CHANGE_SET_SUBMITTED:
    case GDBEDIT_NOTIFY_CHANGE_SET_UNDONE:
        pTree->UpdateChildren(NULL);
        break;
    }
    return 0;
}
bool CGDBEditTreeView::UpdateDragCursor()
{
    CPoint ptScreen;
    GetCursorPos(&ptScreen);
    CPoint ptClient=ptScreen;
    ScreenToClient(&ptClient);
    CPoint pt=ptClient;
    HTREEITEM hItem=GetTreeCtrl().HitTest(pt);
    if(hItem)
    {
        CImageList::DragLeave(this);
        GetTreeCtrl().SelectDropTarget(hItem);
        CImageList::DragEnter(this,pt);
        STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
        STreeData* pSource=(STreeData*)GetTreeCtrl().GetItemData(m_hDragItem);
        CGDBEditCategory* pDest=GetDestination(pData);
        if(pDest && pSource &&
            (pSource->m_nType!=STreeData::CATEGORY || IsDestinationValid(static_cast<CGDBEditCategory*>(pSource->m_pObject),pDest,1)) &&
            (pSource->m_nType!=STreeData::RECORD || IsDestinationValid(static_cast<CGDBEditRecord*>(pSource->m_pObject),pDest,1)))
        {
            SetCursor(LoadCursor(NULL,IDC_ARROW));
            return true;
        }
    }
    SetCursor(LoadCursor(NULL,IDC_NO));
    return true;
}
void CGDBEditTreeView::ActivateRecord()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(pData && pData->m_nType==STreeData::RECORD && pData->m_pObject)
    {
        static_cast<CMainFrame*>(AfxGetMainWnd())->SelectRecord(static_cast<CGDBEditRecord*>(pData->m_pObject),!(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & CGDBEditRecord::FLAG_VIRTUAL));

        // The help window shows the name and the comment of the record
        CString sName;
        sName.Format(L"<I>%s</I>",static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName());
        CString sHtml;
        theApp.FormatAttribHtml(sHtml,sName,NULL,NULL,static_cast<CGDBEditRecord*>(pData->m_pObject)->GetComment());
        static_cast<CMainFrame*>(AfxGetMainWnd())->ShowHtml(sHtml);
    }
}

// Refreshes the states of everything below an item, of the whole tree without one
void CGDBEditTreeView::UpdateChildren(HTREEITEM hParent)
{
    if(!hParent)
        hParent = m_hRoot;
    CTreeCtrl& Tree = GetTreeCtrl();
    for(HTREEITEM hItem = Tree.GetChildItem(hParent); hItem; hItem = Tree.GetNextSiblingItem(hItem))
    {
        STreeData* pData = (STreeData*)Tree.GetItemData(hItem);
        if(!pData)
            continue;
        switch(pData->m_nType)
        {
        case STreeData::CATEGORY:
            UpdateItem((CGDBEditCategory*)pData->m_pObject,true);
            if(Tree.GetItemState(hItem,TVIS_EXPANDED) & TVIS_EXPANDED)
                UpdateChildren(hItem);
            break;
        case STreeData::RECORD:
            UpdateItem((CGDBEditRecord*)pData->m_pObject,true);
            break;
        }
    }
}

// The picture of the state in source control
void CGDBEditTreeView::UpdateItem(CGDBEditRecord* pRecord,bool bForce)
{
    if(pRecord->IsCompare() || !(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        return;
    HTREEITEM hItem = FindItem(pRecord);
    if(!hItem || (!bForce && !IsItemVisible(hItem)))
        return;
    ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if(pProvider==NULL)
        return;
    try
    {
        VARIANT_BOOL bExists;
        pProvider->ExistsLocalOnServer(pRecord->GetFileName(),&bExists);
        if(bExists == VARIANT_FALSE)
        {
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(3),TVIS_STATEIMAGEMASK);
            return;
        }
        CComBSTR bstrServer;
        unsigned long dwStatus;
        pProvider->MapPathLocalToServer(pRecord->GetFileName(),&bstrServer);
        pProvider->GetFileStatus((const wchar_t*)bstrServer,&dwStatus);
        if(dwStatus & eStatusFlags_CheckedOut_ThisUser)
        {
            if(dwStatus & eStatusFlags_Imported)
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(9),TVIS_STATEIMAGEMASK);
            else if(theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pRecord) == CGDBEditSourceControl::CHECKOUT_DELETE)
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(8),TVIS_STATEIMAGEMASK);
            else
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(2),TVIS_STATEIMAGEMASK);
        }
        else if(dwStatus & eStatusFlags_CheckedOut_OtherUser)
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(4),TVIS_STATEIMAGEMASK);
        else if(dwStatus & eStatusFlags_CheckedOut)
        {
            if(dwStatus & eStatusFlags_Imported)
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(9),TVIS_STATEIMAGEMASK);
            else
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(2),TVIS_STATEIMAGEMASK);
        }
        else if(dwStatus & eStatusFlags_Imported)
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(10),TVIS_STATEIMAGEMASK);
        else
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(1),TVIS_STATEIMAGEMASK);
    }
    catch(_com_error&)
    {
        GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(3),TVIS_STATEIMAGEMASK);
    }
}
void CGDBEditTreeView::UpdateItem(CGDBEditCategory* pCategory,bool bForce)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL) || pCategory->GetSpecialID() || !(pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM))
        return;
    HTREEITEM hItem = FindItem(pCategory);
    if(!hItem || (pCategory->m_pParent && !bForce && !IsItemVisible(hItem)))
        return;
    ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if(pProvider==NULL)
        return;
    try
    {
        VARIANT_BOOL bExists;
        pProvider->ExistsLocalOnServer(pCategory->GetFileName(),&bExists);
        if(bExists == VARIANT_FALSE)
        {
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(3),TVIS_STATEIMAGEMASK);
            return;
        }
        CComBSTR bstrServer;
        unsigned long dwStatus;
        pProvider->MapPathLocalToServer(pCategory->GetFileName(),&bstrServer);
        pProvider->GetFileStatus((const wchar_t*)bstrServer,&dwStatus);
        if(dwStatus & eStatusFlags_CheckedOut_ThisUser)
        {
            if(dwStatus & eStatusFlags_Imported)
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(9),TVIS_STATEIMAGEMASK);
            else if(theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(pCategory) == CGDBEditSourceControl::CHECKOUT_DELETE)
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(8),TVIS_STATEIMAGEMASK);
            else
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(2),TVIS_STATEIMAGEMASK);
        }
        else if(dwStatus & eStatusFlags_CheckedOut_OtherUser)
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(4),TVIS_STATEIMAGEMASK);
        else if(dwStatus & eStatusFlags_CheckedOut)
        {
            if(dwStatus & eStatusFlags_Imported)
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(9),TVIS_STATEIMAGEMASK);
            else
                GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(2),TVIS_STATEIMAGEMASK);
        }
        else if(dwStatus & eStatusFlags_Imported)
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(10),TVIS_STATEIMAGEMASK);
        else
            GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(1),TVIS_STATEIMAGEMASK);
    }
    catch(_com_error&)
    {
        GetTreeCtrl().SetItemState(hItem,INDEXTOSTATEIMAGEMASK(3),TVIS_STATEIMAGEMASK);
    }
}
