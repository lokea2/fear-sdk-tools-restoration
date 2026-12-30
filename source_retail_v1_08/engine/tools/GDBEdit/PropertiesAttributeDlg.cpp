#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"
#include "ThemeMgr.h"
#include "PropertiesAttributeDlg.h"

IMPLEMENT_DYNAMIC(CPropertiesAttributeDlg, CPropertyPage)
BEGIN_MESSAGE_MAP(CPropertiesAttributeDlg, CPropertyPage)
    ON_EN_CHANGE(1050, OnChanged)
    ON_EN_CHANGE(1040, OnChanged)
    ON_EN_KILLFOCUS(1040, OnBuildKillFocus)
END_MESSAGE_MAP()
CPropertiesAttributeDlg::CPropertiesAttributeDlg(CGDBEditAttrib* pObject) : CPropertyPage(179,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
    m_pObject = pObject;
}
CPropertiesAttributeDlg::~CPropertiesAttributeDlg()
{
}
void CPropertiesAttributeDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 1050, m_Comment);
    DDX_Control(pDX, 1049, m_Name);
    DDX_Control(pDX, 1039, m_Lock);
    DDX_Control(pDX, 1046, m_Values);
    DDX_Control(pDX, 1040, m_Build);
}
BOOL CPropertiesAttributeDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    m_Name.Init();
    m_Lock.Init();
    m_Comment.Init();
    m_Build.Init();
    m_Name.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Lock.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Comment.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Build.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    if (theApp.m_dwFlags & OPTION_ALL_BUILDS)
    {
        m_Build.SetReadOnly(FALSE);
        GetDlgItem(1052)->ModifyStyle(0, BS_AUTOCHECKBOX, SWP_FRAMECHANGED);
    }
    m_Build.SetEventMask(ENM_CHANGE);
    m_Comment.SetEventMask(ENM_CHANGE);
    LoadProperties();
    return FALSE;
}
bool CPropertiesAttributeDlg::LoadProperties()
{
    if (!m_pObject) return false;
    SETTEXTEX Text;
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Name.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetName()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Lock.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetLockUser()));
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Comment.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetComment()));
    CString sBuild;
    sBuild.Format(L"%d", m_pObject->m_nBuild);
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Build.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(sBuild));
    for (uint32 i = 0; i < m_pObject->GetValueArray().GetValueList().size(); ++i) m_Values.AddString(m_pObject->GetValue(i));
    if (m_pObject->IsInherited()) CheckDlgButton(1051, BST_CHECKED);
    if (m_pObject->IsPlaceHolder()) CheckDlgButton(1045, BST_CHECKED);
    if (m_pObject->IsTodo()) CheckDlgButton(1047, BST_CHECKED);
    if (m_pObject->IsLocked()) CheckDlgButton(1048, BST_CHECKED);
    if (m_pObject->m_pAttribData->IsDeferred()) CheckDlgButton(1052, BST_CHECKED);
    if (!m_pObject->m_pParentRecord->GetParentRecord()) ::EnableWindow(GetDlgItem(1051)->GetSafeHwnd(),FALSE);
    return true;
}
BOOL CPropertiesAttributeDlg::OnApply()
{
    std::wstring sText;
    GetText(m_Comment, sText);
    m_pObject->SetComment(sText.c_str());
    if (theApp.m_dwFlags & OPTION_ALL_BUILDS)
    {
        std::wstring sBuild;
        GetText(m_Build, sBuild);
        int nBuild = _wtoi(sBuild.c_str()) < 0 ? 0 : _wtoi(sBuild.c_str());
        BOOL bDeleted = IsDlgButtonChecked(1052) == BST_CHECKED;
        CGDBEditAttrib* pAttrib = m_pObject;
        CGDBEditSchemaAttribData* pData = pAttrib->m_pAttribData;
        if (pData->IsDeferred() != (bDeleted == TRUE) || pAttrib->m_nBuild != nBuild)
            theApp.m_GDBEditMgr.UpdateAttributeBuild(pAttrib, nBuild, bDeleted);
    }
    return CPropertyPage::OnApply();
}
void CPropertiesAttributeDlg::OnChanged()
{
    SetModified(TRUE);
}
void CPropertiesAttributeDlg::OnBuildKillFocus()
{
    std::wstring sText;
    GetText(m_Build, sText);
    int nBuild = _wtoi(sText.c_str()) < 0 ? 0 : _wtoi(sText.c_str());
    CString sBuild;
    sBuild.Format(L"%d", nBuild);
    SETTEXTEX Text;
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Build.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(LPCTSTR)sBuild);
}
void CPropertiesAttributeDlg::GetText(CRichEditCtrl& Ctrl,std::wstring& sText)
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
