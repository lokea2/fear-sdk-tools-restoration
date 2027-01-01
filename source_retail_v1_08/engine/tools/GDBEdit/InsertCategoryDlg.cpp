#include "stdafx.h"
#include "InsertCategoryDlg.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEdit.h"
#include "SimpleSplitter.h"
#include "resource.h"

IMPLEMENT_DYNAMIC(CInsertCategoryDlg,CDialog)
BEGIN_MESSAGE_MAP(CInsertCategoryDlg,CDialog)
    ON_LBN_SELCHANGE(1036,OnSchemaSelChange)
    ON_WM_SIZE()
    ON_WM_SIZING()
    ON_WM_DESTROY()
    ON_LBN_DBLCLK(1036,OnSchemaDoubleClick)
    ON_BN_CLICKED(1250,OnSystem)
    ON_BN_CLICKED(1249,OnVirtual)
END_MESSAGE_MAP()
CInsertCategoryDlg::CInsertCategoryDlg(CWnd* pParent) : CDialog(IDD_INSERT_CATEGORY,pParent)
{
    m_pSchema=NULL;
    m_pParent=NULL;
    m_pSplitter=NULL;
    m_bSystem=false;
}
CInsertCategoryDlg::~CInsertCategoryDlg()
{
    if(m_pSplitter)
    {
        delete m_pSplitter;
        m_pSplitter=NULL;
    }
}
int CInsertCategoryDlg::DoModal(CGDBEditCategory* pParent)
{
    m_pParent=pParent;
    return CDialog::DoModal();
}
void CInsertCategoryDlg::OnVirtual()
{
    m_Schemas.EnableWindow(FALSE);
    m_Help.EnableWindow(FALSE);
    m_Help.m_wndBrowser.EnableWindow(FALSE);
    m_Help.Navigate2(L"about:blank");
}
void CInsertCategoryDlg::OnSystem()
{
    m_Schemas.EnableWindow(TRUE);
    m_Help.EnableWindow(TRUE);
    m_Help.m_wndBrowser.EnableWindow(TRUE);
    OnSchemaSelected();
}
void CInsertCategoryDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX,1036,m_Schemas);
    DDX_Control(pDX,1164,m_Grip);
    DDX_Control(pDX,IDOK,m_OK);
    DDX_Control(pDX,IDCANCEL,m_Cancel);
}
void CInsertCategoryDlg::OnOK()
{
    int nIndex=m_Schemas.GetCurSel();
    if(nIndex!=LB_ERR)
        m_pSchema=(CGDBEditSchema*)m_Schemas.GetItemData(nIndex);
    m_bSystem=GetCheckedRadioButton(1249,1250)==1250;
    CDialog::OnOK();
}
void CInsertCategoryDlg::OnSchemaSelected()
{
    int nIndex=m_Schemas.GetCurSel();
    if(nIndex!=LB_ERR)
    {
        CGDBEditSchema* pSchema=(CGDBEditSchema*)m_Schemas.GetItemData(nIndex);
        CString sHTML;
        theApp.LoadHtmlResource(181,sHTML);
        sHTML.Replace(L"<%HELPSTRING%>",pSchema->GetHelpText());
        m_Help.NavigateHTML(sHTML);
    }
}
void CInsertCategoryDlg::RepositionControls(int cx,int cy)
{
    CRect rc;
    if(::IsWindow(m_Grip.GetSafeHwnd()))
    {
        m_Grip.GetWindowRect(&rc);
        m_Grip.SetWindowPos(NULL,cx-rc.Width(),cy-rc.Height(),0,0,SWP_NOSIZE|SWP_NOZORDER);
        m_Grip.ShowWindow(IsZoomed()?SW_HIDE:SW_SHOW);
    }
    if(m_pSplitter)
    {
        rc.left=30;
        rc.right=cx-15;
        rc.top=120;
        rc.bottom=cy-50;
        m_pSplitter->RecalcLayout(&rc,NULL);
    }
    if(::IsWindow(m_OK.GetSafeHwnd()))
    {
        m_OK.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_OK.SetWindowPos(NULL,cx-96-rc.Width(),cy-12-rc.Height(),0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
    if(::IsWindow(m_Cancel.GetSafeHwnd()))
    {
        m_Cancel.GetWindowRect(&rc);
        ScreenToClient(&rc);
        m_Cancel.SetWindowPos(NULL,cx-14-rc.Width(),cy-12-rc.Height(),0,0,SWP_NOSIZE|SWP_NOZORDER);
    }
}
void CInsertCategoryDlg::RestoreWindowPosition()
{
    CRect rc;
    GetWindowRect(&rc);
    rc.left=theApp.GetProfileInt(L"Dialogs\\Insert Category",L"Window.Left",rc.left);
    rc.right=theApp.GetProfileInt(L"Dialogs\\Insert Category",L"Window.Right",rc.right);
    rc.top=theApp.GetProfileInt(L"Dialogs\\Insert Category",L"Window.Top",rc.top);
    rc.bottom=theApp.GetProfileInt(L"Dialogs\\Insert Category",L"Window.Bottom",rc.bottom);
    SetWindowPos(NULL,rc.left,rc.top,rc.Width(),rc.Height(),SWP_NOZORDER);
    if(m_pSplitter)
    {
        float fRatio=theApp.GetProfileFloat(L"Dialogs\\Insert Category",L"Splitter",m_pSplitter->GetRatio());
        m_pSplitter->SetRatio(fRatio);
    }
    if(theApp.GetProfileInt(L"Dialogs\\Insert Category",L"Zoomed",0))
        ShowWindow(SW_SHOWMAXIMIZED);
}
void CInsertCategoryDlg::SaveWindowPosition()
{
    CRect rc;
    GetWindowRect(&rc);
    if(!IsZoomed() && !IsIconic())
    {
        theApp.WriteProfileInt(L"Dialogs\\Insert Category",L"Window.Left",rc.left);
        theApp.WriteProfileInt(L"Dialogs\\Insert Category",L"Window.Right",rc.right);
        theApp.WriteProfileInt(L"Dialogs\\Insert Category",L"Window.Top",rc.top);
        theApp.WriteProfileInt(L"Dialogs\\Insert Category",L"Window.Bottom",rc.bottom);
    }
    if(!IsIconic())
        theApp.WriteProfileInt(L"Dialogs\\Insert Category",L"Zoomed",IsZoomed()==TRUE);
    if(m_pSplitter)
        theApp.WriteProfileFloat(L"Dialogs\\Insert Category",L"Splitter",m_pSplitter->GetRatio());
}
void CInsertCategoryDlg::OnDestroy()
{
    CDialog::OnDestroy();
    SaveWindowPosition();
    if(m_pSplitter)
    {
        delete m_pSplitter;
        m_pSplitter=NULL;
    }
}
void CInsertCategoryDlg::OnSchemaSelChange()
{
    OnSchemaSelected();
}
void CInsertCategoryDlg::OnSchemaDoubleClick()
{
    CPoint pt;
    GetCursorPos(&pt);
    m_Schemas.ScreenToClient(&pt);
    BOOL bOutside;
    m_Schemas.ItemFromPoint(pt,bOutside);
    if(bOutside!=TRUE)
        OnOK();
}
void CInsertCategoryDlg::OnSize(UINT nType,int cx,int cy)
{
    CDialog::OnSize(nType,cx,cy);
    RepositionControls(cx,cy);
}
void CInsertCategoryDlg::OnSizing(UINT nSide,LPRECT pRect)
{
    CDialog::OnSizing(nSide,pRect);
    pRect->right=max(pRect->left+300,pRect->right);
    pRect->bottom=max(pRect->top+200,pRect->bottom);
}
bool CInsertCategoryDlg::PopulateSchemas()
{
    for(uint32 i=0;i<theApp.m_GDBEditMgr.m_aSchemas.size();++i)
    {
        int nIndex=m_Schemas.AddString(theApp.m_GDBEditMgr.m_aSchemas[i]->GetName());
        m_Schemas.SetItemData(nIndex,(DWORD)theApp.m_GDBEditMgr.m_aSchemas[i]);
    }
    return true;
}
BOOL CInsertCategoryDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_Help.CreateFromStatic(1037,this);
    m_pSplitter=CreateSimpleSplitter(&m_Schemas,&m_Help,37);
    m_pSplitter->SetSize(4);
    m_pSplitter->SetRatio(0.8f);
    m_Schemas.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Help.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Grip.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_OK.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    m_Cancel.ModifyStyle(0,WS_CLIPSIBLINGS,SWP_FRAMECHANGED);
    PopulateSchemas();
    if(m_Schemas.GetCount())
    {
        m_Schemas.SetCurSel(0);
        OnSchemaSelected();
    }
    else
        GetDlgItem(IDOK)->EnableWindow(FALSE);
    CRect rc;
    GetClientRect(&rc);
    RepositionControls(rc.Width(),rc.Height());
    if(!m_pParent)
    {
        GetDlgItem(1249)->EnableWindow(FALSE);
        CheckRadioButton(1249,1250,1250);
        OnSystem();
    }
    else if(m_pParent->m_dwFlags & CATEGORY_FLAG_SYSTEM)
    {
        CheckRadioButton(1249,1250,1249);
        OnVirtual();
    }
    else
    {
        GetDlgItem(1250)->EnableWindow(FALSE);
        CheckRadioButton(1249,1250,1249);
        OnVirtual();
    }
    RestoreWindowPosition();
    return TRUE;
}
