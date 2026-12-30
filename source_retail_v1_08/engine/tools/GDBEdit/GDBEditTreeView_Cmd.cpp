#include "stdafx.h"
#include "GDBEditTreeView.h"
#include "GDBEdit.h"
#include "MainFrm.h"
#include "UndoMgr.h"
#include "InsertCategoryDlg.h"
#include "PropertiesBaseDlg.h"
#include "PropertiesCategoryDlg.h"
#include "PropertiesCompareDlg.h"
#include "PropertiesRecordDlg.h"
#include "PropertiesSchemaDlg.h"
#include "PropertiesSourceControlDlg.h"
#include "GDBEditRecordCompare.h"
#include "resource.h"

void CGDBEditTreeView::OnExpand()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    NM_TREEVIEW Notify={0};
    Notify.itemNew.hItem=hItem;
    Notify.itemNew.lParam=(LPARAM)pData;
    if(pData->m_nType!=STreeData::RECORD)
    {
        GetTreeCtrl().Expand(hItem,TVE_TOGGLE);
        Notify.action=(GetTreeCtrl().GetItemState(hItem,TVIS_EXPANDED) & TVIS_EXPANDED) ? TVE_EXPAND : TVE_COLLAPSE;
        LRESULT nResult=0;
        OnItemExpanded(&Notify.hdr,&nResult);
    }
}

void CGDBEditTreeView::OnRename()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        if(!(static_cast<CGDBEditCategory*>(pData->m_pObject)->m_dwFlags & 3))
            GetTreeCtrl().EditLabel(hItem);
        break;
    case STreeData::RECORD:
        GetTreeCtrl().EditLabel(hItem);
        break;
    }
}

void CGDBEditTreeView::OnDelete()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    if(theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
    {
        // What is on the server is only marked: it goes with the check in
        switch(pData->m_nType)
        {
        case STreeData::RECORD:
            {
                int nState=GetItemSourceState(static_cast<CGDBEditRecord*>(pData->m_pObject));
                if(nState!=ITEM_STATE_UNKNOWN && nState!=ITEM_STATE_NOT_MANAGED)
                {
                    OnCheckOutForDelete();
                    return;
                }
            }
            break;
        case STreeData::CATEGORY:
            {
                int nState=GetItemSourceState(static_cast<CGDBEditCategory*>(pData->m_pObject));
                if(nState!=ITEM_STATE_UNKNOWN && nState!=ITEM_STATE_NOT_MANAGED)
                {
                    OnCheckOutForDelete();
                    return;
                }
            }
            break;
        }
    }
#line 295
    g_UndoMgr.BeginGroup(__FILE__,__LINE__);
    switch(pData->m_nType)
    {
    case STreeData::RECORD:
        {
            CGDBEditRecord* pRecord=static_cast<CGDBEditRecord*>(pData->m_pObject);
            if(theApp.m_GDBEditMgr.DeleteRecord(pRecord,true))
            {
                CString sUndo;
                sUndo.Format(L"[%s]\tRecord Deleted",pRecord->GetName());
                g_UndoMgr.AcceptGroup(sUndo);
            }
            else
                g_UndoMgr.CancelGroup();
        }
        break;
    case STreeData::CATEGORY:
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData->m_pObject);
            if(!pCategory->TestFlag(CATEGORY_FLAG_SYSTEM) || (theApp.m_dwFlags & OPTION_ALL_BUILDS))
            {
                if(theApp.m_GDBEditMgr.DeleteCategory(pCategory,true))
                {
                    CString sUndo;
                    sUndo.Format(L"[%s]\tCategory Deleted",pCategory->GetName());
                    g_UndoMgr.AcceptGroup(sUndo);
                }
                else
                    g_UndoMgr.CancelGroup();
            }
            else
                g_UndoMgr.CancelGroup();
        }
        break;
    default:
        g_UndoMgr.CancelGroup();
        break;
    }
}

CGDBEditTreeView::STreeData* CGDBEditTreeView::GetSelectedData()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    return hItem ? (STreeData*)GetTreeCtrl().GetItemData(hItem) : NULL;
}

void CGDBEditTreeView::OnOpen()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    if(pData->m_nType==STreeData::RECORD && pData->m_pObject)
    {
        static_cast<CMainFrame*>(AfxGetMainWnd())->SelectRecord(static_cast<CGDBEditRecord*>(pData->m_pObject),!(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & CGDBEditRecord::FLAG_VIRTUAL));
        CString sName;
        sName.Format(L"<I>%s</I>",static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName());
        CString sHtml;
        theApp.FormatAttribHtml(sHtml,sName,NULL,NULL,static_cast<CGDBEditRecord*>(pData->m_pObject)->GetComment());
        static_cast<CMainFrame*>(AfxGetMainWnd())->ShowHtml(sHtml);
    }
}

void CGDBEditTreeView::OnOpenWindow()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    if(pData->m_nType==STreeData::RECORD)
        static_cast<CMainFrame*>(AfxGetMainWnd())->OpenRecord(static_cast<CGDBEditRecord*>(pData->m_pObject),!(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & CGDBEditRecord::FLAG_VIRTUAL));
}

void CGDBEditTreeView::OnUpdateExpand(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!GetTreeCtrl().ItemHasChildren(hItem))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pData->m_nType!=STreeData::RECORD)
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}

void CGDBEditTreeView::OnUpdateOpen(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pData->m_nType!=STreeData::RECORD)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnUpdateRename(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        if(!(static_cast<CGDBEditCategory*>(pData->m_pObject)->m_dwFlags & 3))
        {
            pCmdUI->Enable(TRUE);
            return;
        }
        break;
    case STreeData::RECORD:
        pCmdUI->Enable(TRUE);
        return;
    }
    pCmdUI->Enable(FALSE);
}

void CGDBEditTreeView::OnUpdateDelete(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        {
            CGDBEditCategory* pCategory=static_cast<CGDBEditCategory*>(pData->m_pObject);
            if(pCategory->m_aCategories.empty() && pCategory->m_aRecords.empty())
            {
                if((theApp.m_dwFlags & OPTION_ALL_BUILDS) || !(pCategory->m_dwFlags & CATEGORY_FLAG_SYSTEM))
                {
                    pCmdUI->Enable(TRUE);
                    return;
                }
            }
        }
        break;
    case STreeData::RECORD:
        pCmdUI->Enable(TRUE);
        return;
    }
    pCmdUI->Enable(FALSE);
}

void CGDBEditTreeView::OnInsertCategory()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    CGDBEditCategory* pParent=NULL;
    switch(pData->m_nType)
    {
    case STreeData::DATABASE:
        break;
    case STreeData::CATEGORY:
        pParent=static_cast<CGDBEditCategory*>(pData->m_pObject);
        break;
    default:
        return;
    }
    if(theApp.m_dwFlags & OPTION_ALL_BUILDS)
    {
        CInsertCategoryDlg Dlg;
        if(Dlg.DoModal(pParent)==IDOK)
        {
            if(Dlg.m_bSystem)
                theApp.m_GDBEditMgr.InsertCategory(pParent,Dlg.m_pSchema);
            else
                theApp.m_GDBEditMgr.CreateVirtualRelativeCategory(pParent,L"New Category");
        }
    }
    else if(pParent)
        theApp.m_GDBEditMgr.CreateVirtualRelativeCategory(pParent,L"New Category");
}

void CGDBEditTreeView::OnUpdateInsertCategory(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::DATABASE:
        if(theApp.m_dwFlags & OPTION_ALL_BUILDS)
        {
            pCmdUI->Enable(TRUE);
            return;
        }
        break;
    case STreeData::CATEGORY:
        pCmdUI->Enable(TRUE);
        return;
    }
    pCmdUI->Enable(FALSE);
}

void CGDBEditTreeView::OnInsertRecord()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        if(static_cast<CGDBEditCategory*>(pData->m_pObject)->GetSchema())
            theApp.m_GDBEditMgr.InsertRecord(static_cast<CGDBEditCategory*>(pData->m_pObject));
        break;
    }
}

void CGDBEditTreeView::OnUpdateInsertRecord(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pData->m_nType!=STreeData::CATEGORY)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!static_cast<CGDBEditCategory*>(pData->m_pObject)->GetSchema())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnProperties()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::RECORD:
        {
            CString sTitle;
            sTitle.Format(L"Properties for %s",static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName());
            CPropertiesBaseDlg Sheet(sTitle,this,0);
            CPropertiesRecordDlg* pRecord=NULL;
            CPropertiesCategoryDlg* pCategory=NULL;
            CPropertiesSchemaDlg* pSchema=NULL;
            CPropertiesCompareDlg* pCompare=NULL;
            CPropertiesSourceControlDlg* pSourceControl=NULL;
            if(pData->m_pObject)
            {
                if(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & CGDBEditRecord::FLAG_COMPARE)
                {
                    pCompare=new CPropertiesCompareDlg(static_cast<CGDBEditRecordCompare*>(pData->m_pObject));
                    Sheet.AddPage(pCompare);
                }
                else
                {
                    pRecord=new CPropertiesRecordDlg(static_cast<CGDBEditRecord*>(pData->m_pObject));
                    Sheet.AddPage(pRecord);
                }
                if(static_cast<CGDBEditRecord*>(pData->m_pObject)->GetParent())
                {
                    pCategory=new CPropertiesCategoryDlg(static_cast<CGDBEditRecord*>(pData->m_pObject)->GetParent());
                    Sheet.AddPage(pCategory);
                    if(static_cast<CGDBEditRecord*>(pData->m_pObject)->GetParent()->GetSchema())
                    {
                        pSchema=new CPropertiesSchemaDlg(static_cast<CGDBEditRecord*>(pData->m_pObject)->GetParent()->GetSchema());
                        Sheet.AddPage(pSchema);
                    }
                }
                if(!(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & CGDBEditRecord::FLAG_COMPARE) && (theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
                {
                    pSourceControl=new CPropertiesSourceControlDlg(static_cast<CGDBEditRecord*>(pData->m_pObject));
                    Sheet.AddPage(pSourceControl);
                }
                Sheet.DoModal();
                delete pRecord;
                delete pCategory;
                delete pSchema;
                delete pCompare;
                delete pSourceControl;
            }
        }
        break;
    case STreeData::CATEGORY:
        {
            CString sTitle;
            sTitle.Format(L"Properties for %s",static_cast<CGDBEditCategory*>(pData->m_pObject)->GetName());
            CPropertiesBaseDlg Sheet(sTitle,this,0);
            CPropertiesCategoryDlg Category(static_cast<CGDBEditCategory*>(pData->m_pObject));
            CPropertiesSchemaDlg Schema(static_cast<CGDBEditCategory*>(pData->m_pObject)->GetSchema());
            if(pData->m_pObject)
                Sheet.AddPage(&Category);
            if(static_cast<CGDBEditCategory*>(pData->m_pObject)->GetSchema())
                Sheet.AddPage(&Schema);
            Sheet.DoModal();
        }
        break;
    }
}

void CGDBEditTreeView::OnUpdateProperties(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pData->m_nType==STreeData::DATABASE)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnValidate()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    if(pData->m_nType==STreeData::RECORD)
    {
        CValidationCore Core;
        static_cast<CGDBEditRecord*>(pData->m_pObject)->Validate(&Core);
        if(!Core.IsEmpty())
        {
            static_cast<CMainFrame*>(AfxGetMainWnd())->m_ValidateDlg.PopulateList(&Core);
            static_cast<CMainFrame*>(AfxGetMainWnd())->m_ValidateDlg.UpdateWindow();
            static_cast<CMainFrame*>(AfxGetMainWnd())->m_ValidateDlg.ShowWindow(SW_SHOW);
        }
        else if(!theApp.m_bSilent)
        {
            CString sText;
            sText.LoadString(135);
            MessageBox(sText,L"No Errors Detected",MB_ICONINFORMATION);
        }
    }
}

void CGDBEditTreeView::OnSave()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.SaveCategory(static_cast<CGDBEditCategory*>(pData->m_pObject),NULL);
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.SaveRecord(static_cast<CGDBEditRecord*>(pData->m_pObject),false);
        break;
    }
}

void CGDBEditTreeView::OnUpdateSave(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    // The authors leave the command as it is in the other cases
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        if(static_cast<CGDBEditCategory*>(pData->m_pObject)->GetSpecialID())
            pCmdUI->Enable(FALSE);
        break;
    case STreeData::RECORD:
        if(static_cast<CGDBEditRecord*>(pData->m_pObject)->IsCompare())
            pCmdUI->Enable(FALSE);
        break;
    }
}

void CGDBEditTreeView::OnQuickClone()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.CopyRecord_Clone(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_pParent,static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        break;
    }
}

void CGDBEditTreeView::OnQuickReference()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.CopyRecord_Reference(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_pParent,static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        break;
    }
}

void CGDBEditTreeView::OnUpdateQuickCopy(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::RECORD:
        if(!static_cast<CGDBEditRecord*>(pData->m_pObject)->IsCompare())
        {
            pCmdUI->Enable(TRUE);
            return;
        }
        break;
    }
    pCmdUI->Enable(FALSE);
}

void CGDBEditTreeView::OnSourceControlReserved()
{
    GetSelectedData();
}

void CGDBEditTreeView::OnCheckIn()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(static_cast<CGDBEditCategory*>(pData->m_pObject));
        UpdateItem(static_cast<CGDBEditCategory*>(pData->m_pObject),true);
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(static_cast<CGDBEditRecord*>(pData->m_pObject));
        UpdateItem(static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        break;
    }
}

void CGDBEditTreeView::OnSubmit()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        {
            // A file that was checked out for delete is gone after this
            bool bDelete=theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutForDelete(static_cast<CGDBEditCategory*>(pData->m_pObject));
            theApp.m_GDBEditMgr.GetSourceControl().CheckIn(static_cast<CGDBEditCategory*>(pData->m_pObject));
            if(!bDelete)
                UpdateItem(static_cast<CGDBEditCategory*>(pData->m_pObject),true);
        }
        break;
    case STreeData::RECORD:
        {
            // A file that was checked out for delete is gone after this
            bool bDelete=theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutForDelete(static_cast<CGDBEditRecord*>(pData->m_pObject));
            theApp.m_GDBEditMgr.GetSourceControl().CheckIn(static_cast<CGDBEditRecord*>(pData->m_pObject));
            if(!bDelete)
                UpdateItem(static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        }
        break;
    }
}

void CGDBEditTreeView::OnUndoCheckOut()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOut(static_cast<CGDBEditCategory*>(pData->m_pObject));
        UpdateItem(static_cast<CGDBEditCategory*>(pData->m_pObject),true);
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.GetSourceControl().UndoCheckOut(static_cast<CGDBEditRecord*>(pData->m_pObject));
        UpdateItem(static_cast<CGDBEditRecord*>(pData->m_pObject),true);
        break;
    }
}

void CGDBEditTreeView::OnGetLatest()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.GetSourceControl().GetLatest(static_cast<CGDBEditCategory*>(pData->m_pObject));
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.GetSourceControl().GetLatest(static_cast<CGDBEditRecord*>(pData->m_pObject));
        break;
    }
}

void CGDBEditTreeView::OnAddToSourceControl()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.GetSourceControl().Add(static_cast<CGDBEditCategory*>(pData->m_pObject));
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.GetSourceControl().Add(static_cast<CGDBEditRecord*>(pData->m_pObject));
        break;
    }
}

void CGDBEditTreeView::OnCheckOut()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(static_cast<CGDBEditCategory*>(pData->m_pObject));
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(static_cast<CGDBEditRecord*>(pData->m_pObject));
        break;
    }
}

void CGDBEditTreeView::OnCheckOutForDelete()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        theApp.m_GDBEditMgr.GetSourceControl().CheckOutForDelete(static_cast<CGDBEditCategory*>(pData->m_pObject));
        break;
    case STreeData::RECORD:
        theApp.m_GDBEditMgr.GetSourceControl().CheckOutForDelete(static_cast<CGDBEditRecord*>(pData->m_pObject));
        break;
    }
}

void CGDBEditTreeView::OnUpdatePendingChanges(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        switch(GetItemState(static_cast<CGDBEditCategory*>(pData->m_pObject)))
        {
        case ITEM_STATE_CHECKED_OUT:
        case ITEM_STATE_IMPORTED:
        case ITEM_STATE_IMPORTED_CHECKED_OUT:
            break;
        default:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    case STreeData::RECORD:
        switch(GetItemState(static_cast<CGDBEditRecord*>(pData->m_pObject)))
        {
        case ITEM_STATE_CHECKED_OUT:
        case ITEM_STATE_IMPORTED:
        case ITEM_STATE_IMPORTED_CHECKED_OUT:
            break;
        default:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    default:
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnUpdateGetLatest(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        switch(GetItemState(static_cast<CGDBEditCategory*>(pData->m_pObject)))
        {
        case ITEM_STATE_IMPORTED:
        case ITEM_STATE_IMPORTED_CHECKED_OUT:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    case STreeData::RECORD:
        switch(GetItemState(static_cast<CGDBEditRecord*>(pData->m_pObject)))
        {
        case ITEM_STATE_IMPORTED:
        case ITEM_STATE_IMPORTED_CHECKED_OUT:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    default:
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnUpdateAddToSourceControl(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        if(GetItemState(static_cast<CGDBEditCategory*>(pData->m_pObject))!=ITEM_STATE_NOT_MANAGED)
        {
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    case STreeData::RECORD:
        if(GetItemState(static_cast<CGDBEditRecord*>(pData->m_pObject))!=ITEM_STATE_NOT_MANAGED)
        {
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    default:
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnUpdateCheckOut(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        switch(GetItemState(static_cast<CGDBEditCategory*>(pData->m_pObject)))
        {
        case ITEM_STATE_CHECKED_IN:
        case ITEM_STATE_IMPORTED:
            break;
        default:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    case STreeData::RECORD:
        switch(GetItemState(static_cast<CGDBEditRecord*>(pData->m_pObject)))
        {
        case ITEM_STATE_CHECKED_IN:
        case ITEM_STATE_IMPORTED:
            break;
        default:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    default:
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnUpdateCheckOutForDelete(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        // Only an empty category can be deleted
        if(!static_cast<CGDBEditCategory*>(pData->m_pObject)->m_aCategories.empty() || !static_cast<CGDBEditCategory*>(pData->m_pObject)->m_aRecords.empty())
        {
            pCmdUI->Enable(FALSE);
            return;
        }
        switch(GetItemState(static_cast<CGDBEditCategory*>(pData->m_pObject)))
        {
        case ITEM_STATE_CHECKED_IN:
        case ITEM_STATE_IMPORTED:
            break;
        default:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    case STreeData::RECORD:
        switch(GetItemState(static_cast<CGDBEditRecord*>(pData->m_pObject)))
        {
        case ITEM_STATE_CHECKED_IN:
        case ITEM_STATE_IMPORTED:
            break;
        default:
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    default:
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnHistory()
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        return;
    ISourceControlProviderPtr pProvider=theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if(pProvider==NULL)
        return;
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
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
    try
    {
        CComBSTR bstrServer;
        pProvider->MapPathLocalToServer(sFileName.c_str(),&bstrServer);
        pProvider->DisplayHistoryDialog((const wchar_t*)bstrServer);
    }
    catch(_com_error&)
    {
    }
}

void CGDBEditTreeView::OnUpdateHistory(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::CATEGORY:
        {
            int nState=GetItemState(static_cast<CGDBEditCategory*>(pData->m_pObject));
            if(nState<ITEM_STATE_CHECKED_IN || nState>ITEM_STATE_OTHER_USER)
            {
                pCmdUI->Enable(FALSE);
                return;
            }
        }
        break;
    case STreeData::RECORD:
        {
            int nState=GetItemState(static_cast<CGDBEditRecord*>(pData->m_pObject));
            if(nState<ITEM_STATE_CHECKED_IN || nState>ITEM_STATE_OTHER_USER)
            {
                pCmdUI->Enable(FALSE);
                return;
            }
        }
        break;
    default:
        pCmdUI->Enable(FALSE);
        return;
    }
    ISourceControlProviderPtr pProvider=theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
    if(pProvider==NULL)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    try
    {
        unsigned long dwFlags=0;
        pProvider->GetSupportFlags(&dwFlags);
        if(!(dwFlags & eSupportFlags_HistoryDialog))
        {
            pCmdUI->Enable(FALSE);
            return;
        }
    }
    catch(_com_error&)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnCut()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pItemData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pItemData)
        return;
    DisplayCutAllChildren(TVI_ROOT,false);
    DisplayCutAllChildren(hItem,true);
    if(!OpenClipboard())
        return;
    if(!EmptyClipboard())
    {
        CloseClipboard();
        return;
    }
    HGLOBAL hData=GlobalAlloc(GMEM_MOVEABLE,sizeof(SClipboardData));
    if(!hData)
    {
        CloseClipboard();
        return;
    }
    SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
    if(!pData)
    {
        GlobalFree(hData);
        CloseClipboard();
        return;
    }
    pData->m_pTree=this;
    pData->m_nOperation=CLIPBOARD_CUT;
    pData->m_nProcessId=GetCurrentProcessId();
    switch(pItemData->m_nType)
    {
    case STreeData::CATEGORY:
        pData->m_pObject=pItemData->m_pObject;
        m_pCutObject=pData->m_pObject;
        m_pCutObject->AddRef();
        GlobalUnlock(hData);
        SetClipboardData(m_nCategoryClipboardFormat,hData);
        SetClipboardText(static_cast<CGDBEditCategory*>(pItemData->m_pObject)->GetName());
        break;
    case STreeData::RECORD:
        pData->m_pObject=pItemData->m_pObject;
        m_pCutObject=pData->m_pObject;
        m_pCutObject->AddRef();
        GlobalUnlock(hData);
        SetClipboardData(m_nRecordClipboardFormat,hData);
        SetClipboardText(static_cast<CGDBEditRecord*>(pItemData->m_pObject)->GetName());
        break;
    }
    CloseClipboard();
}

void CGDBEditTreeView::OnCopy()
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pItemData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pItemData)
        return;
    DisplayCutAllChildren(TVI_ROOT,false);
    if(!OpenClipboard())
        return;
    if(!EmptyClipboard())
    {
        CloseClipboard();
        return;
    }
    HGLOBAL hData=GlobalAlloc(GMEM_MOVEABLE,sizeof(SClipboardData));
    if(!hData)
    {
        CloseClipboard();
        return;
    }
    SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
    if(!pData)
    {
        GlobalFree(hData);
        CloseClipboard();
        return;
    }
    pData->m_pTree=this;
    pData->m_nOperation=CLIPBOARD_COPY;
    pData->m_nProcessId=GetCurrentProcessId();
    switch(pItemData->m_nType)
    {
    case STreeData::CATEGORY:
        pData->m_pObject=pItemData->m_pObject;
        m_pCutObject=pData->m_pObject;
        m_pCutObject->AddRef();
        GlobalUnlock(hData);
        SetClipboardData(m_nCategoryClipboardFormat,hData);
        SetClipboardText(static_cast<CGDBEditCategory*>(pItemData->m_pObject)->GetName());
        break;
    case STreeData::RECORD:
        pData->m_pObject=pItemData->m_pObject;
        m_pCutObject=pData->m_pObject;
        m_pCutObject->AddRef();
        GlobalUnlock(hData);
        SetClipboardData(m_nRecordClipboardFormat,hData);
        SetClipboardText(static_cast<CGDBEditRecord*>(pItemData->m_pObject)->GetName());
        break;
    }
    CloseClipboard();
}

void CGDBEditTreeView::OnUpdateCopyCut(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    switch(pData->m_nType)
    {
    case STreeData::DATABASE:
        pCmdUI->Enable(FALSE);
        return;
    case STreeData::CATEGORY:
        if(static_cast<CGDBEditCategory*>(pData->m_pObject)->m_dwFlags & CATEGORY_FLAG_SYSTEM)
        {
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    case STreeData::RECORD:
        if(static_cast<CGDBEditRecord*>(pData->m_pObject)->m_dwFlags & 2)
        {
            pCmdUI->Enable(FALSE);
            return;
        }
        break;
    }
    pCmdUI->Enable(TRUE);
}

void CGDBEditTreeView::OnPaste()
{
    if(IsClipboardFormatAvailable(m_nCategoryClipboardFormat))
    {
        if(OpenClipboard())
        {
            HANDLE hData=GetClipboardData(m_nCategoryClipboardFormat);
            if(hData)
            {
                SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
                if(pData && pData->m_nProcessId==GetCurrentProcessId())
                {
#line 623
                    g_UndoMgr.BeginGroup(__FILE__,__LINE__);
                    switch(pData->m_nOperation)
                    {
                    case CLIPBOARD_CUT:
                        if(MoveCategory(pData))
                        {
                            CString sUndo;
                            sUndo.Format(L"[%s]\tMoved Category",static_cast<CGDBEditCategory*>(pData->m_pObject)->GetName());
                            g_UndoMgr.AcceptGroup(sUndo);
                        }
                        else
                            g_UndoMgr.CancelGroup();
                        GlobalUnlock(hData);
                        EmptyClipboard();
                        break;
                    case CLIPBOARD_COPY:
                        if(CopyCategory(pData))
                        {
                            CString sUndo;
                            sUndo.Format(L"[%s]\tCopied Category",static_cast<CGDBEditCategory*>(pData->m_pObject)->GetName());
                            g_UndoMgr.AcceptGroup(sUndo);
                        }
                        else
                            g_UndoMgr.CancelGroup();
                        GlobalUnlock(hData);
                        break;
                    default:
                        g_UndoMgr.CancelGroup();
                        break;
                    }
                }
            }
            CloseClipboard();
        }
    }
    else if(IsClipboardFormatAvailable(m_nRecordClipboardFormat))
    {
        if(OpenClipboard())
        {
            HANDLE hData=GetClipboardData(m_nRecordClipboardFormat);
            if(hData)
            {
                SClipboardData* pData=(SClipboardData*)GlobalLock(hData);
                if(pData && pData->m_nProcessId==GetCurrentProcessId())
                {
#line 691
                    g_UndoMgr.BeginGroup(__FILE__,__LINE__);
                    switch(pData->m_nOperation)
                    {
                    case CLIPBOARD_CUT:
                        if(MoveRecord(pData))
                        {
                            CString sUndo;
                            sUndo.Format(L"[%s]\tMoved Record",static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName());
                            g_UndoMgr.AcceptGroup(sUndo);
                        }
                        else
                            g_UndoMgr.CancelGroup();
                        GlobalUnlock(hData);
                        EmptyClipboard();
                        break;
                    case CLIPBOARD_COPY:
                        if(CopyRecord(pData))
                        {
                            CString sUndo;
                            sUndo.Format(L"[%s]\tCopied Record",static_cast<CGDBEditRecord*>(pData->m_pObject)->GetName());
                            g_UndoMgr.AcceptGroup(sUndo);
                        }
                        else
                            g_UndoMgr.CancelGroup();
                        GlobalUnlock(hData);
                        break;
                    default:
                        g_UndoMgr.CancelGroup();
                        break;
                    }
                }
            }
            CloseClipboard();
        }
    }
}

void CGDBEditTreeView::OnUpdatePaste(CCmdUI* pCmdUI)
{
    HTREEITEM hItem=GetTreeCtrl().GetSelectedItem();
    if(!hItem)
        return;
    STreeData* pData=(STreeData*)GetTreeCtrl().GetItemData(hItem);
    if(!pData)
        return;
    if(pData->m_nType!=STreeData::DATABASE)
    {
        if((IsClipboardFormatAvailable(m_nCategoryClipboardFormat) || IsClipboardFormatAvailable(m_nRecordClipboardFormat)) &&
            IsCompatibleClipboardFormat(pData))
            pCmdUI->Enable(TRUE);
        else
            pCmdUI->Enable(FALSE);
    }
    else
        pCmdUI->Enable(FALSE);
}
