#include "stdafx.h"
#include "GDBEditListView.h"
#include "GDBEditDoc.h"
#include "GDBEditRecord.h"
#include "GDBEditTypeView.h"
#include "GDBEditSchema.h"
#include "GDBEditCategory.h"
#include "GDBEditRecordCompare.h"
#include "GDBEdit.h"
#include "PropertiesBaseDlg.h"
#include "PropertiesAttributeDlg.h"
#include "PropertiesCategoryDlg.h"
#include "PropertiesCompareDlg.h"
#include "PropertiesRecordDlg.h"
#include "PropertiesSchemaDlg.h"
#include "PropertiesSourceControlDlg.h"
#include "DeferDeleteAttribDlg.h"
#include "DeferDeprecatedAttribDlg.h"
#include "ThemeMgr.h"

IMPLEMENT_DYNCREATE(CGDBEditListView,CView)
BEGIN_MESSAGE_MAP(CGDBEditListView,CView)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_NCCALCSIZE()
    ON_WM_ERASEBKGND()
    ON_WM_VSCROLL()
    ON_MESSAGE(WM_USER+100,OnColumnClick)
    ON_COMMAND(0x800c,OnMoveValueUp)
    ON_UPDATE_COMMAND_UI(0x800c,OnUpdateMoveValueUp)
    ON_COMMAND(0x800d,OnMoveValueDown)
    ON_UPDATE_COMMAND_UI(0x800d,OnUpdateMoveValueDown)
    ON_COMMAND(0x8010,OnEdit)
    ON_UPDATE_COMMAND_UI(0x8010,OnUpdateEdit)
    ON_COMMAND(0x804f,OnCollapseAll)
    ON_UPDATE_COMMAND_UI(0x804f,OnUpdateExpandAll)
    ON_COMMAND(0x804e,OnExpandAll)
    ON_UPDATE_COMMAND_UI(0x804e,OnUpdateExpandAll)
    ON_COMMAND(0x8062,OnExpand)
    ON_UPDATE_COMMAND_UI(0x8062,OnUpdateExpand)
    ON_COMMAND(0x81,OnCollapse)
    ON_UPDATE_COMMAND_UI(0x81,OnUpdateExpand)
    ON_COMMAND(0x800f,OnProperties)
    ON_UPDATE_COMMAND_UI(0x800f,OnUpdateProperties)
    ON_COMMAND(0x805d,OnDeleteValue)
    ON_UPDATE_COMMAND_UI(0x805d,OnUpdateDeleteValue)
    ON_COMMAND(0x8013,OnLock)
    ON_UPDATE_COMMAND_UI(0x8013,OnUpdateLock)
    ON_COMMAND(0x8012,OnPlaceHolder)
    ON_UPDATE_COMMAND_UI(0x8012,OnUpdatePlaceHolder)
    ON_COMMAND(0x8011,OnTodo)
    ON_UPDATE_COMMAND_UI(0x8011,OnUpdateTodo)
    ON_COMMAND(0x8070,OnInherit)
    ON_UPDATE_COMMAND_UI(0x8070,OnUpdateInherit)
    ON_COMMAND(0x80de,OnOverride)
    ON_UPDATE_COMMAND_UI(0x80de,OnUpdateOverride)
    ON_COMMAND(0x80b3,OnDeferDelete)
    ON_UPDATE_COMMAND_UI(0x80b3,OnUpdateDefer)
    ON_COMMAND(0x80b4,OnDeferDeprecate)
    ON_UPDATE_COMMAND_UI(0x80b4,OnUpdateDefer)
    ON_COMMAND(0x80c4,OnDeleteImmediately)
    ON_UPDATE_COMMAND_UI(0x80c4,OnUpdateDefer)
    ON_WM_DESTROY()
END_MESSAGE_MAP()

CGDBEditListView::CGDBEditListView() : m_dwFlags(0), m_pEditView(NULL), m_dwSort(0)
{
}
CGDBEditListView::~CGDBEditListView()
{
    m_List.EndEdit(false,true);
}
void CGDBEditListView::OnDraw(CDC* pDC)
{
}
void CGDBEditListView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    m_List.UpdateScrollBar();
}
bool CGDBEditListView::CreateHeader()
{
    CRect rc;
    GetClientRect(&rc);
    rc.bottom=20;
    m_Header.Create(CGDBEditListViewHeader::m_sClassName,L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,rc,this,1);
    CBitmap Bitmap;
    Bitmap.LoadBitmap(147);
    m_Header.m_Images.Add(&Bitmap,RGB(255,0,255));
    const wchar_t* szNames[]={L"",L"Name",L"Type",L"Build",L"Lock User",L"",L"",L"",L"",L""};
    const wchar_t* szTips[]={NULL,NULL,NULL,NULL,NULL,L"Lock",L"Reference",L"Override",L"Todo",L"Placeholder",NULL};
    int aWidths[]={18,-1,70,90,100,20,20,20,20,20};
    int aImages[]={-1,-1,-1,-1,-1,2,3,4,0,1};
    for(int i=0;i<10;++i)
        m_Header.AddColumn(szNames[i],szTips[i],aWidths[i],aImages[i]);
    return true;
}
bool CGDBEditListView::CreateList()
{
    CRect rc;
    GetClientRect(&rc);
    rc.top+=20;
    m_List.Create(CGDBEditListViewList::m_sClassName,L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,rc,this,2);
    return true;
}
bool CGDBEditListView::CreateScrollBar()
{
    CRect rc;
    GetClientRect(&rc);
    rc.left=rc.right-18;
    m_ScrollBar.Create(WS_CHILD|WS_VISIBLE|SBS_VERT,rc,this,3);
    m_ScrollBar.EnableScrollBar(ESB_DISABLE_BOTH);
    CThemeMgr::DisableTheme(&m_ScrollBar);
    return true;
}
int CGDBEditListView::OnCreate(LPCREATESTRUCT pcs)
{
    if(CView::OnCreate(pcs)==-1)
        return -1;
    ModifyStyle(0,WS_CLIPCHILDREN,SWP_FRAMECHANGED);
    ModifyStyleEx(WS_EX_CLIENTEDGE,WS_EX_STATICEDGE,SWP_FRAMECHANGED);
    CreateHeader();
    CreateList();
    CreateScrollBar();
    m_List.SetHeader(&m_Header);
    m_List.SetScrollBar(&m_ScrollBar);
    if(GetDocument() && GetDocument()->GetRecord())
        GetDocument()->GetRecord()->CreateViews(this);
    return 0;
}
void CGDBEditListView::OnSize(UINT nType,int cx,int cy)
{
    if(::IsWindow(m_Header.GetSafeHwnd()))
    {
        CRect rc;
        GetClientRect(&rc);
        WINDOWPOS pos;
        HDLAYOUT layout={&rc,&pos};
        m_Header.Layout(&layout);
        int nWidth=GetSystemMetrics(SM_CXVSCROLL);
        pos.cx-=nWidth;
        m_Header.SetWindowPos(NULL,pos.x,pos.y,pos.cx,pos.cy,SWP_NOZORDER);
        if(::IsWindow(m_ScrollBar.GetSafeHwnd()))
            m_ScrollBar.SetWindowPos(&wndTop,cx-nWidth,0,nWidth,cy,SWP_NOREDRAW);
        if(::IsWindow(m_List.GetSafeHwnd()))
            m_List.SetWindowPos(NULL,pos.x,pos.y+pos.cy,pos.cx,cy-pos.y-pos.cy,SWP_NOZORDER);
    }
}
BOOL CGDBEditListView::OnEraseBkgnd(CDC* pDC)
{
    return CView::OnEraseBkgnd(pDC);
}
void CGDBEditListView::OnVScroll(UINT nCode,UINT nPos,CScrollBar* pScrollBar)
{
    if(::IsWindow(m_List.GetSafeHwnd()))
        m_List.OnVScroll(nCode,nPos,pScrollBar);
}
void CGDBEditListView::OnUpdate(CView* pSender,LPARAM lHint,CObject* pHint)
{
    switch(lHint)
    {
    case 2:
        m_List.DeleteAll();
        m_List.m_nSelectedColumn=-1;
        if(GetDocument() && GetDocument()->GetRecord())
            GetDocument()->GetRecord()->CreateViews(this);
        m_List.SetSelection(-1);
        break;
    case 3:
        if(GetDocument() && GetDocument()->GetRecord())
            GetDocument()->GetRecord()->DeleteViews(this);
        break;
    case 5:
        if(GetDocument() && GetDocument()->GetRecord())
            GetDocument()->GetRecord()->UpdateView(this);
        break;
    }
}
BOOL CGDBEditListView::PreTranslateMessage(MSG* pMsg)
{
    if(::IsWindow(m_List.GetSafeHwnd()) && m_List.TranslateMessage(pMsg))
        return TRUE;
    return CWnd::PreTranslateMessage(pMsg);
}
// Comparisons use the attribute order when the third sort state is selected.
// Compares two attributes: the low word is the column, the high word is the order
// dwSort: column in the low word, order in the high word (0 up, 1 down, 2 unsorted).
// The exe masks the order after the shift, which HIWORD of the headers of Visual Studio .NET 2003 does not do; the spelling is ours.
static int CompareAttributes(const SListViewRef& A,const SListViewRef& B,uint32 n1,uint32 dwSort)
{
    if(LOWORD(dwSort >> 16) == 2)
        return A.m_nIndex-B.m_nIndex;
    switch(LOWORD(dwSort))
    {
    case COLUMN_NAME:
        if(LOWORD(dwSort >> 16))
            return LTStrICmp(B.m_pView->GetParentType()->GetName(),A.m_pView->GetParentType()->GetName());
        return LTStrICmp(A.m_pView->GetParentType()->GetName(),B.m_pView->GetParentType()->GetName());
    case COLUMN_TYPE:
        if(LOWORD(dwSort >> 16))
            return LTStrICmp(B.m_pView->GetTypeText(),A.m_pView->GetTypeText());
        return LTStrICmp(A.m_pView->GetTypeText(),B.m_pView->GetTypeText());
    case COLUMN_BUILD:
        if(LOWORD(dwSort >> 16))
            return B.m_pView->GetParentType()->m_nBuild-A.m_pView->GetParentType()->m_nBuild;
        return A.m_pView->GetParentType()->m_nBuild-B.m_pView->GetParentType()->m_nBuild;
    case COLUMN_LOCKUSER:
        if(LOWORD(dwSort >> 16))
            return LTStrICmp(B.m_pView->GetParentType()->GetLockUser(),A.m_pView->GetParentType()->GetLockUser());
        return LTStrICmp(A.m_pView->GetParentType()->GetLockUser(),B.m_pView->GetParentType()->GetLockUser());
    case COLUMN_LOCKED:
        if(LOWORD(dwSort >> 16))
            return B.m_pView->GetParentType()->IsLocked()-A.m_pView->GetParentType()->IsLocked();
        return A.m_pView->GetParentType()->IsLocked()-B.m_pView->GetParentType()->IsLocked();
    case COLUMN_INHERITED:
        if(LOWORD(dwSort >> 16))
            return B.m_pView->GetParentType()->IsInherited()-A.m_pView->m_pParentType->IsInherited();
        return A.m_pView->GetParentType()->IsInherited()-B.m_pView->m_pParentType->IsInherited();
    case COLUMN_OVERRIDE:
        if(LOWORD(dwSort >> 16))
            return B.m_pView->GetParentType()->IsOverride()-A.m_pView->m_pParentType->IsOverride();
        return A.m_pView->GetParentType()->IsOverride()-B.m_pView->GetParentType()->IsOverride();
    case COLUMN_TODO:
        if(LOWORD(dwSort >> 16))
            return B.m_pView->GetParentType()->IsTodo()-A.m_pView->GetParentType()->IsTodo();
        return A.m_pView->GetParentType()->IsTodo()-B.m_pView->GetParentType()->IsTodo();
    case COLUMN_PLACEHOLDER:
        if(LOWORD(dwSort >> 16))
            return B.m_pView->GetParentType()->IsPlaceHolder()-A.m_pView->GetParentType()->IsPlaceHolder();
        return A.m_pView->GetParentType()->IsPlaceHolder()-B.m_pView->GetParentType()->IsPlaceHolder();
    }
    return 0;
}

LRESULT CGDBEditListView::OnColumnClick(WPARAM wParam,LPARAM lParam)
{
    WORD nOrder=0;
    if(LOWORD(m_dwSort)==wParam)
    {
        nOrder=HIWORD(m_dwSort)+1;
        if(nOrder>2)
            nOrder=0;
    }
    m_dwSort=MAKELONG(wParam,nOrder);
    m_List.Sort(CompareAttributes,(uint32)this,m_dwSort);
    if(nOrder==2)
        m_List.m_nSelectedColumn=-1;
    else
        m_List.m_nSelectedColumn=wParam;
    return 0;
}

// The commands of the menus (all names are ours)
void CGDBEditListView::OnNcCalcSize(BOOL bCalcValidRects,NCCALCSIZE_PARAMS* pParams)
{
    CView::OnNcCalcSize(bCalcValidRects,pParams);
}
void CGDBEditListView::OnDestroy()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(pDoc && pDoc->GetRecord())
        pDoc->GetRecord()->DeleteViews(this);
    CView::OnDestroy();
}
void CGDBEditListView::OnUpdateProperties(CCmdUI* pCmdUI)
{
    if(m_List.m_nSelectedItem==-1)
        pCmdUI->Enable(FALSE);
    else
        pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnUpdateDeleteValue(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->GetAttribData()->GetNumValues()!=-1)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pView->GetSelected()<0)
        return;
    pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnUpdateLock(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    pCmdUI->SetCheck(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    pCmdUI->Enable(TRUE);
    if(pAttrib->IsLocked())
        pCmdUI->SetCheck(TRUE);
}
void CGDBEditListView::OnUpdateDefer(CCmdUI* pCmdUI)
{
    if(!(theApp.m_dwFlags & OPTION_ALL_BUILDS))
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!pDoc->GetRecord())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(m_List.m_nSelectedItem==-1)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!pView->GetSelectedAttribute())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
}
void CGDBEditListView::OnUpdateInherit(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    pCmdUI->SetCheck(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(!pDoc->GetRecord()->GetParentRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsInherited())
        pCmdUI->SetCheck(TRUE);
    if(!pAttrib->IsLocked())
        pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnUpdateTodo(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    pCmdUI->SetCheck(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pAttrib->IsInherited())
        return;
    pCmdUI->Enable(TRUE);
    if(pAttrib->IsTodo())
        pCmdUI->SetCheck(TRUE);
}
void CGDBEditListView::OnUpdateOverride(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    pCmdUI->SetCheck(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pAttrib->IsInherited())
        return;
    pCmdUI->Enable(TRUE);
    if(pAttrib->IsOverride())
        pCmdUI->SetCheck(TRUE);
}
void CGDBEditListView::OnUpdatePlaceHolder(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    pCmdUI->SetCheck(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pAttrib->IsInherited())
        return;
    pCmdUI->Enable(TRUE);
    if(pAttrib->IsPlaceHolder())
        pCmdUI->SetCheck(TRUE);
}
void CGDBEditListView::OnUpdateMoveValueUp(CCmdUI* pCmdUI)
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!pDoc->GetRecord())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(m_List.m_nSelectedItem==-1)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pAttrib->GetAttribData()->GetNumValues()!=-1)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pAttrib->IsLocked())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(pAttribView->GetSelected()>=1);
}
void CGDBEditListView::OnUpdateMoveValueDown(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!pDoc->GetRecord())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(m_List.m_nSelectedItem==-1)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pAttrib->GetAttribData()->GetNumValues()!=-1)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pAttrib->IsLocked())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(pAttribView->GetSelected()<0)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    int nLast=pAttrib->GetNumValues()-1;
    if(pAttribView->GetSelected()==nLast)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnEdit()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    if(!pView->GetSelectedAttribute())
        return;
    m_List.BeginEdit(1);
}
void CGDBEditListView::OnUpdateEdit(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pView->GetSelected()==-1)
        return;
    pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnCollapse()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    if(pView->GetSelected()!=-1)
        return;
    pView->SetExpanded(false);
    m_List.OnViewResult(1,pView);
}
void CGDBEditListView::OnExpand()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    if(!pView->GetParentType())
        return;
    if(pView->GetSelected()!=-1)
        return;
    pView->SetExpanded(true);
    m_List.OnViewResult(1,pView);
}
void CGDBEditListView::OnUpdateExpand(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(FALSE);
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    if(!pView->GetParentType())
        return;
    if(pView->GetSelected()!=-1)
        return;
    pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnProperties()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    CString sTitle;
    sTitle.Format(L"Properties for %s",pAttrib->GetName());
    CPropertiesBaseDlg Sheet(sTitle,this,0);
    CPropertiesRecordDlg* pRecord=NULL;
    CPropertiesCategoryDlg* pCategory=NULL;
    CPropertiesCompareDlg* pCompare=NULL;
    CPropertiesSchemaDlg* pSchema=NULL;
    CPropertiesSourceControlDlg* pSourceControl=NULL;
    CPropertiesAttributeDlg* pAttribute=new CPropertiesAttributeDlg(pAttrib);
    Sheet.AddPage(pAttribute);
    if(pAttrib->GetParentRecord())
    {
        if(pAttrib->GetParentRecord()->m_dwFlags & CGDBEditRecord::FLAG_COMPARE)
        {
            pCompare=new CPropertiesCompareDlg(static_cast<CGDBEditRecordCompare*>(pAttrib->GetParentRecord()));
            Sheet.AddPage(pCompare);
        }
        else
        {
            pRecord=new CPropertiesRecordDlg(pAttrib->GetParentRecord());
            Sheet.AddPage(pRecord);
        }
        if(pAttrib->GetParentRecord()->GetParent())
        {
            pCategory=new CPropertiesCategoryDlg(pAttrib->GetParentRecord()->GetParent());
            Sheet.AddPage(pCategory);
            if(pAttrib->GetParentRecord()->GetParent()->GetSchema())
            {
                pSchema=new CPropertiesSchemaDlg(pAttrib->GetParentRecord()->GetParent()->GetSchema());
                Sheet.AddPage(pSchema);
            }
        }
        if(!(pAttrib->GetParentRecord()->m_dwFlags & CGDBEditRecord::FLAG_COMPARE) && (theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
        {
            pSourceControl=new CPropertiesSourceControlDlg(pAttrib->GetParentRecord());
            Sheet.AddPage(pSourceControl);
        }
    }
    Sheet.DoModal();
    delete pAttribute;
    delete pRecord;
    delete pCategory;
    delete pSchema;
    delete pCompare;
    delete pSourceControl;
    m_List.UpdateHelp();
}
void CGDBEditListView::OnDeleteValue()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->GetAttribData()->GetNumValues()!=-1)
        return;
    if(pAttrib->IsLocked())
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    int nItem=pAttribView->GetSelected();
    if(nItem<0)
        return;
    pAttrib->DeleteValue(nItem);
    nItem=max(0,min((int)pAttrib->GetValueArray().GetValueList().size()-1,nItem));
    pAttribView->SetSelected(nItem);
    m_List.OnViewResult(1,pAttribView);
}
void CGDBEditListView::OnLock()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttribView->SetLocked(!pAttrib->IsLocked(),true);
    pRecord->SetModified(true);
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnDeferDelete()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    CDeferDeleteAttribDlg Dlg;
    switch(Dlg.DoModal())
    {
    case IDOK:
        theApp.m_GDBEditMgr.DeferDeleteAttribute(pAttrib,Dlg.m_nBuild);
        break;
    }
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnDeferDeprecate()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    CDeferDeprecatedAttribDlg Dlg;
    switch(Dlg.DoModal())
    {
    case IDOK:
        theApp.m_GDBEditMgr.DeferDeprecateAttribute(pAttrib,Dlg.m_nBuild);
        break;
    }
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnInherit()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    if(!pRecord->GetParentRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttribView->SetInherited(!pAttrib->IsInherited());
    pRecord->SetModified(true);
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnTodo()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pAttrib->IsInherited())
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttribView->SetTodo(!pAttrib->IsTodo());
    pRecord->SetModified(true);
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnOverride()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pAttrib->IsInherited())
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttribView->SetOverride(!pAttrib->IsOverride());
    pRecord->SetModified(true);
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnPlaceHolder()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    if(pAttrib->IsLocked())
        return;
    if(pAttrib->IsInherited())
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttribView->SetPlaceHolder(!pAttrib->IsPlaceHolder());
    pRecord->SetModified(true);
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnMoveValueUp()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttrib->MoveValueUp(pAttribView->GetSelected());
    pAttribView->SelectPrev();
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnMoveValueDown()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    IGDBEditTypeView* pAttribView=pAttrib->FindView(&m_List);
    if(!pAttribView)
        return;
    pAttrib->MoveValueDown(pAttribView->GetSelected());
    pAttribView->SelectNext();
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnUpdateExpandAll(CCmdUI* pCmdUI)
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    if(!pRecord->GetAttributeList().size())
    {
        pCmdUI->Enable(FALSE);
        return;
    }
    pCmdUI->Enable(TRUE);
}
void CGDBEditListView::OnDeleteImmediately()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    if(!pDoc->GetRecord())
        return;
    if(m_List.m_nSelectedItem==-1)
        return;
    IGDBEditTypeView* pView=m_List.GetAttribute(m_List.m_nSelectedItem);
    if(!pView)
        return;
    CGDBEditType* pAttrib=pView->GetSelectedAttribute();
    if(!pAttrib)
        return;
    CGDBEditSchemaAttribData* pAttribData=pAttrib->GetAttribData();
    if(!pAttribData)
        return;
    if(!pAttribData->m_pSchema)
        return;
    CGDBEditRecord* pTemplate=pAttribData->m_pSchema->m_pTemplateRecord;
    if(!pTemplate)
        return;
    uint32 i;
    for(i=0;i<pTemplate->GetAttributeList().size();++i)
    {
        if(pTemplate->GetAttributeList()[i]->IsSame(pAttrib))
            break;
    }
    if(i==pTemplate->GetAttributeList().size())
        return;
    if(!theApp.m_bSilent)
    {
        CString sText;
        sText.Format(L"This operation will remove the selected attribute from the schema file and all records created from the schema.  This operation cannot be undone.\n\nAre you sure you want to permanently remove this attribute?");
        if(GetParentFrame()->MessageBox(sText,L"Immediate Delete Attribute",MB_YESNO|MB_ICONWARNING)==IDYES)
            theApp.m_GDBEditMgr.DeleteDeferredAttribute(pAttribData->m_pSchema,i);
    }
    m_List.InvalidateRect(NULL);
}
void CGDBEditListView::OnCollapseAll()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    for(uint32 i=0;i<pRecord->GetAttributeList().size();++i)
    {
        if(!pRecord->GetAttributeList()[i])
            continue;
        IGDBEditTypeView* pView=pRecord->GetAttributeList()[i]->FindView(&m_List);
        if(!pView)
            continue;
        pView->SetExpanded(false);
        m_List.OnViewResult(1,pView);
    }
}
void CGDBEditListView::OnExpandAll()
{
    CGDBEditDoc* pDoc=GetDocument();
    if(!pDoc)
        return;
    CGDBEditRecord* pRecord=pDoc->GetRecord();
    if(!pRecord)
        return;
    for(uint32 i=0;i<pRecord->GetAttributeList().size();++i)
    {
        if(!pRecord->GetAttributeList()[i])
            continue;
        IGDBEditTypeView* pView=pRecord->GetAttributeList()[i]->FindView(&m_List);
        if(!pView)
            continue;
        pView->SetExpanded(true);
        m_List.OnViewResult(1,pView);
    }
}
