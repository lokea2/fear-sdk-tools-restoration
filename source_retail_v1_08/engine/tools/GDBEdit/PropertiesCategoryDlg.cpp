#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"
#include "ThemeMgr.h"
#include "PropertiesCategoryDlg.h"

IMPLEMENT_DYNAMIC(CPropertiesCategoryDlg, CPropertyPage)
BEGIN_MESSAGE_MAP(CPropertiesCategoryDlg, CPropertyPage)
    ON_EN_CHANGE(1041, OnChanged)
    ON_EN_CHANGE(1040, OnChanged)
END_MESSAGE_MAP()
CPropertiesCategoryDlg::CPropertiesCategoryDlg(CGDBEditCategory* pObject) : CPropertyPage(176,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
    m_pObject = pObject;
}
CPropertiesCategoryDlg::~CPropertiesCategoryDlg()
{
}
void CPropertiesCategoryDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 1038, m_Name);
    DDX_Control(pDX, 1041, m_Help);
    DDX_Control(pDX, 1040, m_Comment);
}
BOOL CPropertiesCategoryDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    m_Name.Init();
    m_Comment.Init();
    m_Help.Init();
    m_Name.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Help.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Comment.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Help.SetEventMask(ENM_CHANGE);
    m_Comment.SetEventMask(ENM_CHANGE);
    LoadProperties();
    return FALSE;
}
bool CPropertiesCategoryDlg::LoadProperties()
{
    if (!m_pObject) return false;
    SETTEXTEX Text;
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Name.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetName()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Help.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetHelpText()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Comment.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetComment()));
    if (m_pObject->TestFlag(CATEGORY_FLAG_SYSTEM)) CheckDlgButton(1044, BST_CHECKED);
    return true;
}
BOOL CPropertiesCategoryDlg::OnApply()
{
    std::wstring sText;
    GetText(m_Help, sText);
    m_pObject->SetHelpText(sText.c_str());
    GetText(m_Comment, sText);
    m_pObject->SetComment(sText.c_str());
    return CPropertyPage::OnApply();
}
void CPropertiesCategoryDlg::OnChanged()
{
    SetModified(TRUE);
}
void CPropertiesCategoryDlg::GetText(CRichEditCtrl& Ctrl,std::wstring& sText)
{
    GETTEXTLENGTHEX Length;
    Length.codepage=1200;
    Length.flags=GTL_DEFAULT;
    DWORD nBytes=2*Ctrl.SendMessage(EM_GETTEXTLENGTHEX,(WPARAM)&Length)+2;
    char* szText=new char[nBytes];
    GETTEXTEX Text = { 0 };
    Text.cb = nBytes;
    Text.codepage = 1200;
    Text.flags = GT_DEFAULT;
    Ctrl.SendMessage(EM_GETTEXTEX,(WPARAM)&Text,(LPARAM)szText);
    sText=(const wchar_t*)szText;
    delete [] szText;
}
