#include "stdafx.h"
#include "sys/win/mpstrconv.h"
#include "GDBEditTreeView.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "UndoMgr.h"
#include "MainFrm.h"
#include <atlbase.h>

BEGIN_MESSAGE_MAP(CGDBEditTreeView,CTreeView)
    ON_NOTIFY_REFLECT(TVN_DELETEITEM,OnDeleteItem)
    ON_NOTIFY_REFLECT(TVN_ITEMEXPANDED,OnItemExpanded)
    ON_NOTIFY_REFLECT(TVN_ITEMEXPANDING,OnItemExpanding)
    ON_NOTIFY_REFLECT(NM_DBLCLK,OnDblClick)
    ON_NOTIFY_REFLECT(NM_RCLICK,OnRClick)
    ON_NOTIFY_REFLECT(TVN_BEGINLABELEDIT,OnBeginLabelEdit)
    ON_NOTIFY_REFLECT(TVN_ENDLABELEDIT,OnEndLabelEdit)
    ON_NOTIFY_REFLECT(TVN_BEGINDRAG,OnBeginDrag)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_COMMAND(0x8062,OnExpand)
    ON_UPDATE_COMMAND_UI(0x8062,OnUpdateExpand)
    ON_COMMAND(0x8055,OnOpen)
    ON_UPDATE_COMMAND_UI(0x8055,OnUpdateOpen)
    ON_COMMAND(0x805e,OnOpenWindow)
    ON_UPDATE_COMMAND_UI(0x805e,OnUpdateOpen)
    ON_COMMAND(0x805c,OnRename)
    ON_UPDATE_COMMAND_UI(0x805c,OnUpdateRename)
    ON_COMMAND(0x805d,OnDelete)
    ON_UPDATE_COMMAND_UI(0x805d,OnUpdateDelete)
    ON_COMMAND(0x8066,OnInsertCategory)
    ON_UPDATE_COMMAND_UI(0x8066,OnUpdateInsertCategory)
    ON_COMMAND(0x8067,OnInsertRecord)
    ON_UPDATE_COMMAND_UI(0x8067,OnUpdateInsertRecord)
    ON_COMMAND(0x800f,OnProperties)
    ON_UPDATE_COMMAND_UI(0x800f,OnUpdateProperties)
    ON_COMMAND(0x809d,OnCheckIn)
    ON_COMMAND(0x809f,OnSubmit)
    ON_UPDATE_COMMAND_UI(0x809f,OnUpdatePendingChanges)
    ON_COMMAND(0x80a0,OnUndoCheckOut)
    ON_UPDATE_COMMAND_UI(0x80a0,OnUpdatePendingChanges)
    ON_COMMAND(0x809e,OnGetLatest)
    ON_UPDATE_COMMAND_UI(0x809e,OnUpdateGetLatest)
    ON_COMMAND(0x80a4,OnAddToSourceControl)
    ON_UPDATE_COMMAND_UI(0x80a4,OnUpdateAddToSourceControl)
    ON_COMMAND(0x80a1,OnCheckOut)
    ON_UPDATE_COMMAND_UI(0x80a1,OnUpdateCheckOut)
    ON_COMMAND(0x80a2,OnSourceControlReserved)
    ON_COMMAND(0x80a3,OnCheckOutForDelete)
    ON_UPDATE_COMMAND_UI(0x80a3,OnUpdateCheckOutForDelete)
    ON_COMMAND(0x80ac,OnHistory)
    ON_UPDATE_COMMAND_UI(0x80ac,OnUpdateHistory)
    ON_COMMAND(ID_EDIT_CUT,OnCut)
    ON_UPDATE_COMMAND_UI(ID_EDIT_CUT,OnUpdateCopyCut)
    ON_COMMAND(ID_EDIT_COPY,OnCopy)
    ON_UPDATE_COMMAND_UI(ID_EDIT_COPY,OnUpdateCopyCut)
    ON_COMMAND(ID_EDIT_PASTE,OnPaste)
    ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE,OnUpdatePaste)
    ON_COMMAND(0x808c,OnValidate)
    ON_COMMAND(0x80a5,OnSave)
    ON_UPDATE_COMMAND_UI(0x80a5,OnUpdateSave)
    ON_COMMAND(0x80b8,OnQuickClone)
    ON_UPDATE_COMMAND_UI(0x80b8,OnUpdateQuickCopy)
    ON_COMMAND(0x80b9,OnQuickReference)
    ON_UPDATE_COMMAND_UI(0x80b9,OnUpdateQuickCopy)
    ON_WM_DESTROYCLIPBOARD()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONUP()
    ON_NOTIFY_REFLECT(TVN_KEYDOWN,OnKeyDown)
    ON_NOTIFY_REFLECT(TVN_GETINFOTIP,OnGetInfoTip)
    ON_NOTIFY_REFLECT(TVN_SELCHANGED,OnSelChanged)
    ON_WM_TIMER()
END_MESSAGE_MAP()

int CGDBEditTreeView::OnCreate(LPCREATESTRUCT pcs)
{
    if(CTreeView::OnCreate(pcs)==-1)
        return -1;
    ModifyStyleEx(WS_EX_CLIENTEDGE,WS_EX_STATICEDGE,SWP_FRAMECHANGED);
    GetTreeCtrl().GetToolTips()->SetDelayTime(TTDT_AUTOMATIC,1000);
    CreateImages();
    GetTreeCtrl().SetImageList(&m_Images,TVSIL_NORMAL);
    GetTreeCtrl().SetImageList(&m_StateImages,TVSIL_STATE);
    m_RecordMenu.LoadMenu(173);
    m_RecordMenu.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_RecordMenuCheckedIn.LoadMenu(221);
    m_RecordMenuCheckedIn.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_RecordMenuCheckedOut.LoadMenu(222);
    m_RecordMenuCheckedOut.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_RecordMenuNotManaged.LoadMenu(226);
    m_RecordMenuNotManaged.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_RecordMenuOtherUser.LoadMenu(227);
    m_RecordMenuOtherUser.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_RecordMenuImported.LoadMenu(271);
    m_RecordMenuImported.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_CategoryMenu.LoadMenu(174);
    m_CategoryMenu.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_CategoryMenuCheckedIn.LoadMenu(235);
    m_CategoryMenuCheckedIn.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_CategoryMenuCheckedOut.LoadMenu(237);
    m_CategoryMenuCheckedOut.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_CategoryMenuNotManaged.LoadMenu(234);
    m_CategoryMenuNotManaged.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_CategoryMenuOtherUser.LoadMenu(236);
    m_CategoryMenuOtherUser.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    m_CategoryMenuImported.LoadMenu(272);
    m_CategoryMenuImported.GetSubMenu(0)->SetDefaultItem(0,TRUE);
    theApp.AddNotify(OnAppNotify,this);
    theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify,this);
    return 0;
}
void CGDBEditTreeView::OnDestroy()
{
    // The clipboard must not keep the address of an object of this tree
    if(IsClipboardFormatAvailable(m_nCategoryClipboardFormat))
    {
        if(OpenClipboard())
        {
            HGLOBAL hData=GetClipboardData(m_nCategoryClipboardFormat);
            SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
            if(pData && pData->m_pTree==this)
            {
                GlobalUnlock(hData);
                EmptyClipboard();
            }
            GlobalUnlock(hData);
            CloseClipboard();
        }
    }
    else if(IsClipboardFormatAvailable(m_nRecordClipboardFormat))
    {
        if(OpenClipboard())
        {
            HGLOBAL hData=GetClipboardData(m_nRecordClipboardFormat);
            SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
            if(pData && pData->m_pTree==this)
            {
                GlobalUnlock(hData);
                EmptyClipboard();
            }
            GlobalUnlock(hData);
            CloseClipboard();
        }
    }
    theApp.m_GDBEditMgr.RemoveNotify(OnDatabaseNotify,this);
    theApp.RemoveNotify(OnAppNotify,this);
    CTreeView::OnDestroy();
}
// The settings of the program have changed
int CGDBEditTreeView::OnAppNotify(uint32 nMessage,void* pData,void* pUser)
{
    switch(nMessage)
    {
    case 1:
        static_cast<CGDBEditTreeView*>(pUser)->ApplySettings();
        break;
    }
    return 0;
}
void CGDBEditTreeView::OnDeleteItem(NMHDR* pNMHDR,LRESULT* pResult)
{
    NM_TREEVIEW* pNotify=(NM_TREEVIEW*)pNMHDR;
    *pResult=0;
    STreeData* pData=(STreeData*)pNotify->itemOld.lParam;
    if(pData)
    {
        if(pData->m_pObject)
            RemoveItem(pData->m_pObject);
        delete pData;
    }
}
void CGDBEditTreeView::OnItemExpanded(NMHDR* pNMHDR,LRESULT* pResult)
{
    NM_TREEVIEW* pNotify=(NM_TREEVIEW*)pNMHDR;
    *pResult=0;
    STreeData* pData=(STreeData*)pNotify->itemNew.lParam;
    switch(pNotify->action)
    {
    case TVE_COLLAPSE:
        switch(pData->m_nType)
        {
        case STreeData::DATABASE:
            GetTreeCtrl().SetItemImage(pNotify->itemNew.hItem,m_nImages[2],m_nImages[2]);
            break;
        case STreeData::CATEGORY:
            UpdateItemImage(static_cast<CGDBEditCategory*>(pData->m_pObject));
            break;
        }
        break;
    case TVE_EXPAND:
        switch(pData->m_nType)
        {
        case STreeData::DATABASE:
            GetTreeCtrl().SetItemImage(pNotify->itemNew.hItem,m_nImages[3],m_nImages[3]);
            break;
        case STreeData::CATEGORY:
            UpdateItemImage(static_cast<CGDBEditCategory*>(pData->m_pObject));
            break;
        }
        break;
    }
}
void CGDBEditTreeView::OnDblClick(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    CPoint pt;
    GetCursorPos(&pt);
    ScreenToClient(&pt);
    UINT nFlags=0;
    GetTreeCtrl().HitTest(pt,&nFlags);
    if((nFlags & TVHT_ONITEM) && !m_bDoubleClick)
        OnOpen();
}
void CGDBEditTreeView::OnRClick(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    CPoint pt;
    GetCursorPos(&pt);
    CPoint ptClient=pt;
    ScreenToClient(&ptClient);
    HTREEITEM hItem=GetTreeCtrl().HitTest(ptClient);
    if(hItem)
    {
        GetTreeCtrl().SelectItem(hItem);
        STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
        if(pData)
        {
            switch(pData->m_nType)
            {
            case STreeData::DATABASE:
                {
                    CMenu* pMenu=&m_CategoryMenu;
                    if(GetTreeCtrl().ItemHasChildren(hItem) && (GetTreeCtrl().GetItemState(hItem,TVIS_EXPANDED) & TVIS_EXPANDED))
                        pMenu->GetSubMenu(0)->ModifyMenu(0,MF_BYPOSITION,0x8062,L"Co&llapse");
                    else
                        pMenu->GetSubMenu(0)->ModifyMenu(0,MF_BYPOSITION,0x8062,L"&Expand");
                    pMenu->GetSubMenu(0)->TrackPopupMenu(TPM_RIGHTBUTTON,pt.x,pt.y,AfxGetMainWnd());
                }
                break;
            case STreeData::CATEGORY:
                {
                    CMenu* pMenu=GetCategoryMenu(static_cast<CGDBEditCategory*>(pData->m_pObject));
                    if(GetTreeCtrl().ItemHasChildren(hItem) && (GetTreeCtrl().GetItemState(hItem,TVIS_EXPANDED) & TVIS_EXPANDED))
                        pMenu->GetSubMenu(0)->ModifyMenu(0,MF_BYPOSITION,0x8062,L"Co&llapse");
                    else
                        pMenu->GetSubMenu(0)->ModifyMenu(0,MF_BYPOSITION,0x8062,L"&Expand");
                    pMenu->GetSubMenu(0)->TrackPopupMenu(TPM_RIGHTBUTTON,pt.x,pt.y,AfxGetMainWnd());
                }
                break;
            case STreeData::RECORD:
                GetRecordMenu(static_cast<CGDBEditRecord*>(pData->m_pObject))->GetSubMenu(0)->TrackPopupMenu(TPM_RIGHTBUTTON,pt.x,pt.y,AfxGetMainWnd());
                break;
            }
        }
    }
}
void CGDBEditTreeView::OnEndLabelEdit(NMHDR* pNMHDR,LRESULT* pResult)
{
    NMTVDISPINFO* pInfo=(NMTVDISPINFO*)pNMHDR;
    *pResult=0;
    STreeData* pData=(STreeData*)pInfo->item.lParam;
    if(pData)
    {
#line 237
        g_UndoMgr.BeginGroup(__FILE__,__LINE__);
        switch(pData->m_nType)
        {
        case STreeData::CATEGORY:
            if(pInfo->item.pszText)
            {
                if(!theApp.m_GDBEditMgr.IsUniqueCategoryName(static_cast<CGDBEditCategory*>(pData->m_pObject)->GetParent(),pInfo->item.pszText) && !LTStrIEquals(MPW2CT(pInfo->item.pszText),static_cast<CGDBEditCategory*>(pData->m_pObject)->GetName()))
                {
                    if(!theApp.m_bSilent)
                    {
                        CString sText;
                        sText.Format(L"Cannot rename %s: A category with the name you specified already exists. Specify a different name.",static_cast<CGDBEditCategory*>(pData->m_pObject)->GetName());
                        MessageBox(sText,L"Error renaming category",MB_ICONERROR);
                    }
                    g_UndoMgr.CancelGroup();
                }
                else
                {
                    CString sUndo;
                    sUndo.Format(L"[%s]\tRenamed Category",pInfo->item.pszText);
                    bool bFailed=!theApp.m_GDBEditMgr.RenameCategory(static_cast<CGDBEditCategory*>(pData->m_pObject),MPW2CT(pInfo->item.pszText));
                    if(bFailed)
                    {
                        // The authors leave here, without the end of the editing below
                        g_UndoMgr.CancelGroup();
                        return;
                    }
                    *pResult=1;
                    g_UndoMgr.AcceptGroup(sUndo);
                }
            }
            else
                g_UndoMgr.CancelGroup();
            break;
        case STreeData::RECORD:
            if(pInfo->item.pszText)
            {
                if(!theApp.m_GDBEditMgr.IsUniqueRecordName(static_cast<CGDBEditRecord*>(pData->m_pObject)->GetParent(),pInfo->item.pszText,NULL) && !LTStrIEquals(MPW2CT(pInfo->item.pszText),static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName()))
                {
                    if(!theApp.m_bSilent)
                    {
                        CString sText;
                        sText.Format(L"Cannot rename %s: A record with the name you specified already exists in the virtual category namespace. Specify a different name.",static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName());
                        MessageBox(sText,L"Error renaming record",MB_ICONERROR);
                    }
                    g_UndoMgr.CancelGroup();
                }
                else
                {
                    CString sUndo;
                    sUndo.Format(L"[%s]\tRenamed Record",pInfo->item.pszText);
                    if(theApp.m_GDBEditMgr.RenameRecord(static_cast<CGDBEditRecord*>(pData->m_pObject),MPW2CT(pInfo->item.pszText)))
                    {
                        *pResult=1;
                        g_UndoMgr.AcceptGroup(sUndo);
                    }
                    else
                        g_UndoMgr.CancelGroup();
                }
            }
            else
                g_UndoMgr.CancelGroup();
            break;
        default:
            g_UndoMgr.CancelGroup();
            break;
        }
        static_cast<CMainFrame*>(AfxGetMainWnd())->m_dwFlags&=~MAINFRAME_EDIT_LABEL;
    }
}
void CGDBEditTreeView::OnBeginDrag(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    NM_TREEVIEW* pNotify=(NM_TREEVIEW*)pNMHDR;
    m_hDragItem=pNotify->itemNew.hItem;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(m_hDragItem);
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        if(static_cast<CGDBEditCategory*>(pData->m_pObject)->m_dwFlags & 1)
            return;
        break;
    case STreeData::RECORD:
        if(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & 2)
            return;
        break;
    }
    m_pDragImageList=GetTreeCtrl().CreateDragImage(pNotify->itemNew.hItem);
    if(m_pDragImageList)
    {
        IMAGEINFO Info;
        m_pDragImageList->GetImageInfo(0,&Info);
        CPoint pt;
        GetCursorPos(&pt);
        ScreenToClient(&pt);
        CPoint ptOrigin=pt;
        CRect rc;
        GetTreeCtrl().GetItemRect(pNotify->itemNew.hItem,&rc,TRUE);
        pt.x+=Info.rcImage.right-Info.rcImage.left-rc.right;
        pt.y=rc.Height()/2;
        ModifyStyle(TVS_TRACKSELECT,0,SWP_FRAMECHANGED);
        SetTimer(1,100,NULL);
        m_pDragImageList->BeginDrag(0,pt);
        CImageList::DragEnter(this,ptOrigin);
        SetCapture();
        m_bDrag=true;
    }
}
void CGDBEditTreeView::OnMouseMove(UINT nFlags,CPoint pt)
{
    if(m_bDrag)
    {
        CImageList::DragMove(pt);
        UpdateDragCursor();
    }
    else
    {
        TVHITTESTINFO HitTest;
        ::GetCursorPos(&HitTest.pt);
        ::ScreenToClient(m_hWnd,&HitTest.pt);
        GetTreeCtrl().HitTest(&HitTest);
        if(HitTest.hItem!=m_HitTest.hItem || HitTest.flags!=m_HitTest.flags)
            GetTreeCtrl().GetToolTips()->Update();
        m_HitTest=HitTest;
    }
    Default();
}
void CGDBEditTreeView::OnLButtonUp(UINT nFlags,CPoint pt)
{
    if(m_bDrag)
    {
        CImageList::EndDrag();
        delete m_pDragImageList;
        m_pDragImageList=NULL;
        GetTreeCtrl().SelectDropTarget(NULL);
        ReleaseCapture();
        KillTimer(1);
        SetCursor(LoadCursor(NULL,IDC_ARROW));
        m_bDrag=false;
        bool bTrack=theApp.GetProfileInt(L"Tree Control",L"Track.Select",1)!=0;
        if(bTrack)
            ModifyStyle(0,TVS_TRACKSELECT,SWP_FRAMECHANGED);
        else
            ModifyStyle(TVS_TRACKSELECT,0,SWP_FRAMECHANGED);
        CPoint ptDrop;
        GetCursorPos(&ptDrop);
        ScreenToClient(&ptDrop);
        HTREEITEM hItem=GetTreeCtrl().HitTest(ptDrop);
        if(hItem)
        {
            STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
            STreeData* pSource=(STreeData*)GetTreeCtrl().GetItemData(m_hDragItem);
            CGDBEditCategory* pDest=GetDestination(pData);
            if(pDest && pSource &&
                (pSource->m_nType!=STreeData::CATEGORY || IsDestinationValid(static_cast<CGDBEditCategory*>(pSource->m_pObject),pDest,1)) &&
                (pSource->m_nType!=STreeData::RECORD || IsDestinationValid(static_cast<CGDBEditRecord*>(pSource->m_pObject),pDest,1)))
            {
                switch(pSource->m_nType)
                {
                case STreeData::RECORD:
                    {
                        CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pSource->m_pObject);
#line 489
                        g_UndoMgr.BeginGroup(__FILE__,__LINE__);
                        if(theApp.m_GDBEditMgr.MoveRecord(pDest,pRecord,false))
                        {
                            CString sName;
                            sName.Format(L"[%s]\tMoved Record",pRecord->GetName());
                            g_UndoMgr.AcceptGroup(sName);
                        }
                        else
                            g_UndoMgr.CancelGroup();
                    }
                    break;
                case STreeData::CATEGORY:
                    {
                        CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pSource->m_pObject);
#line 504
                        g_UndoMgr.BeginGroup(__FILE__,__LINE__);
                        if(theApp.m_GDBEditMgr.MoveCategory(pDest,pCategory))
                        {
                            CString sName;
                            sName.Format(L"[%s]\tMoved Category",pCategory->GetName());
                            g_UndoMgr.AcceptGroup(sName);
                        }
                        else
                            g_UndoMgr.CancelGroup();
                    }
                    break;
                }
            }
            else
                MessageBeep(MB_ICONHAND);
        }
    }
    Default();
}
void CGDBEditTreeView::OnTimer(UINT nIDEvent)
{
    switch(nIDEvent)
    {
    case 1:
        if(!m_pDragImageList)
        {
#line 716
            LTASSERT(m_pDragImageList,"CGDBEditTreeView::OnTimer");
        }
        if(m_pDragImageList)
        {
            CRect rc;
            GetClientRect(&rc);
            CPoint pt;
            GetCursorPos(&pt);
            ScreenToClient(&pt);
            bool bScrolled=false;
            if(pt.y>rc.Height()-GetSystemMetrics(SM_CYHSCROLL))
            {
                CImageList::DragShowNolock(FALSE);
                SendMessage(WM_VSCROLL,SB_LINEDOWN,1);
                CImageList::DragShowNolock(TRUE);
                bScrolled=true;
            }
            else if(pt.y<GetSystemMetrics(SM_CYHSCROLL))
            {
                CImageList::DragShowNolock(FALSE);
                SendMessage(WM_VSCROLL,SB_LINEUP,1);
                CImageList::DragShowNolock(TRUE);
                bScrolled=true;
            }
            if(pt.x>rc.Width()-GetSystemMetrics(SM_CXHSCROLL))
            {
                CImageList::DragShowNolock(FALSE);
                SendMessage(WM_HSCROLL,SB_LINERIGHT,1);
                CImageList::DragShowNolock(TRUE);
                bScrolled=true;
            }
            else if(pt.x<GetSystemMetrics(SM_CXHSCROLL))
            {
                CImageList::DragShowNolock(FALSE);
                SendMessage(WM_HSCROLL,SB_LINELEFT,1);
                CImageList::DragShowNolock(TRUE);
                bScrolled=true;
            }
            if(bScrolled)
                UpdateDragCursor();
        }
    }
    Default();
}

void CGDBEditTreeView::OnItemExpanding(NMHDR* pNMHDR,LRESULT* pResult)
{
    *pResult=0;
    CWaitCursor Wait;
    NM_TREEVIEW* pNotify=(NM_TREEVIEW*)pNMHDR;
    switch(pNotify->action)
    {
    case TVE_EXPAND:
        UpdateChildren(pNotify->itemNew.hItem);
        break;
    }
}

void CGDBEditTreeView::OnBeginLabelEdit(NMHDR* pNMHDR,LRESULT* pResult)
{
    NMTVDISPINFO* pInfo=(NMTVDISPINFO*)pNMHDR;
    *pResult=1;
    STreeData* pData=(STreeData*)pInfo->item.lParam;
    if(!pData || pData->m_nType==STreeData::DATABASE)
        return;
    if(theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
    {
        std::wstring sFileName;
        switch(pData->m_nType)
        {
        case STreeData::CATEGORY:
            sFileName=static_cast<CGDBEditCategory*>(pData->m_pObject)->GetFileName();
            break;
        case STreeData::RECORD:
            sFileName=static_cast<CGDBEditRecord*>(pData->m_pObject)->GetFileName();
            break;
        }
        ISourceControlProviderPtr pProvider=theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
        if(pProvider!=NULL)
        {
            try
            {
                VARIANT_BOOL bCheckedOut;
                pProvider->FileCheckedOutByAnotherUser(sFileName.c_str(),&bCheckedOut);
                if(bCheckedOut==VARIANT_TRUE)
                    return;
            }
            catch(_com_error&)
            {
            }
        }
    }
    *pResult=0;
    static_cast<CMainFrame*>(AfxGetMainWnd())->m_dwFlags|=MAINFRAME_EDIT_LABEL;
}

void CGDBEditTreeView::OnKeyDown(NMHDR* pNMHDR,LRESULT* pResult)
{
    NMTVKEYDOWN* pNotify=(NMTVKEYDOWN*)pNMHDR;
    *pResult=0;
    switch(pNotify->wVKey)
    {
    case VK_TAB:
        {
            CView* pListView=static_cast<CMainFrame*>(AfxGetMainWnd())->m_pListView;
            static_cast<CMainFrame*>(AfxGetMainWnd())->SetActiveView(pListView);
            *pResult=1;
        }
        break;
    case VK_RETURN:
        OnOpen();
        break;
    }
}

void CGDBEditTreeView::OnSelChanged(NMHDR* pNMHDR,LRESULT* pResult)
{
    NM_TREEVIEW* pNotify=(NM_TREEVIEW*)pNMHDR;
    *pResult=0;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(pNotify->itemNew.hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::DATABASE:
    case STreeData::CATEGORY:
        static_cast<CMainFrame*>(AfxGetMainWnd())->ClearHtml();
        break;
    case STreeData::RECORD:
        if(m_bDoubleClick)
            OnOpen();
        break;
    }
}

void CGDBEditTreeView::OnDestroyClipboard()
{
    Default();
    if(::GetOpenClipboardWindow()!=GetSafeHwnd())
        DisplayCutAllChildren(TVI_ROOT,false);
    if(m_pCutObject)
    {
        m_pCutObject->Release();
        m_pCutObject=NULL;
    }
}

void CGDBEditTreeView::OnGetInfoTip(NMHDR* pNMHDR,LRESULT* pResult)
{
    NMTVGETINFOTIP* pTip=(NMTVGETINFOTIP*)pNMHDR;
    *pResult=0;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(pTip->hItem);
    if(!pData)
        return;
    CPoint pt;
    GetCursorPos(&pt);
    ScreenToClient(&pt);
    UINT nFlags=0;
    GetTreeCtrl().HitTest(pt,&nFlags);
    if(nFlags & TVHT_ONITEMICON)
        GetIconTip(pTip,pData);
    else if(nFlags & TVHT_ONITEMSTATEICON)
        GetStateTip(pTip,pData);
}

// The tip of the icon: whether the file of the record is the last version
void CGDBEditTreeView::GetIconTip(NMTVGETINFOTIP* pTip,STreeData* pData)
{
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        return;
    case STreeData::RECORD:
        {
            if(static_cast<CGDBEditRecord*>(pData->m_pObject)->IsCompare() || !(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
                break;
            ISourceControlProviderPtr pProvider=theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
            if(pProvider!=NULL)
            {
                try
                {
                    VARIANT_BOOL bNewer;
                    pProvider->NewerFileOnServer(static_cast<CGDBEditRecord*>(pData->m_pObject)->GetFileName(),&bNewer);
                    if(bNewer==VARIANT_TRUE)
                        LTStrCpy(pTip->pszText,L"Server record is newer than local record",pTip->cchTextMax);
                    else
                        LTStrCpy(pTip->pszText,L"Record is up to date",pTip->cchTextMax);
                }
                catch(_com_error&)
                {
                    LTStrCpy(pTip->pszText,L"Record is up to date",pTip->cchTextMax);
                }
            }
        }
        break;
    }
}

// The tip of the state in source control
void CGDBEditTreeView::GetStateTip(NMTVGETINFOTIP* pTip,STreeData* pItemData)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        return;
    uint32 nState=GetTreeCtrl().GetItemState(pTip->hItem,TVIS_STATEIMAGEMASK)>>12;
    const wchar_t* szStates[]=
    {
        L"",
        L"Checked in",
        L"Checked out for edit",
        L"Not under source control",
        L"Checked out by another user",
        L"",
        L"Checked out by you and other users",
        L"Checked out by multiple other users",
        L"Checked out for delete",
        L"Imported/Created, Checked out for edit",
        L"Imported/Created"
    };
    if(nState==4)
    {
        STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(pTip->hItem);
        if(!pData)
        {
            LTStrCpy(pTip->pszText,L"Checked out by another user",pTip->cchTextMax);
            return;
        }
        std::wstring sFileName;
        CGDBEditSourceControl::TFileList aUsers;
        switch(pData->m_nType)
        {
        case STreeData::CATEGORY:
            sFileName=static_cast<CGDBEditCategory*>(pData->m_pObject)->GetFileName();
            break;
        case STreeData::RECORD:
            sFileName=static_cast<CGDBEditRecord*>(pData->m_pObject)->GetFileName();
            break;
        }
        CGDBEditSourceControl& Source=theApp.m_GDBEditMgr.GetSourceControl();
        Source.GetCheckOutUsers(sFileName.c_str(),aUsers);
        if(aUsers.empty())
            LTStrCpy(pTip->pszText,L"Checked out by another user",pTip->cchTextMax);
        else
        {
            std::wstring sComment;
            Source.GetCheckOutComment(sFileName.c_str(),aUsers[0].c_str(),sComment);
            if(sComment.empty())
                LTSNPrintF(pTip->pszText,pTip->cchTextMax,L"Checked out by %s",aUsers[0].c_str());
            else
            {
                const wchar_t* szComment=sComment.c_str();
                const wchar_t* szUser=aUsers[0].c_str();
                LTSNPrintF(pTip->pszText,pTip->cchTextMax,L"Checked out by %s - %s",szUser,szComment);
                // Dots at the end of a comment that does not fit
                if(LTStrLen(pTip->pszText)==(uint32)(pTip->cchTextMax-1))
                {
                    pTip->pszText[pTip->cchTextMax-1]=0;
                    pTip->pszText[pTip->cchTextMax-2]='.';
                    pTip->pszText[pTip->cchTextMax-3]='.';
                    pTip->pszText[pTip->cchTextMax-4]='.';
                }
            }
        }
    }
    else if(nState<=LTARRAYSIZE(szStates))	// (the authors let one index too many through)
        LTStrCpy(pTip->pszText,szStates[nState],pTip->cchTextMax);
}
