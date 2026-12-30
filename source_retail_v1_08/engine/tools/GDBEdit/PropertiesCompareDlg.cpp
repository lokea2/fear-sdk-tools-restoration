#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"
#include "ThemeMgr.h"
#include "PropertiesCompareDlg.h"

IMPLEMENT_DYNAMIC(CPropertiesCompareDlg, CPropertyPage)
BEGIN_MESSAGE_MAP(CPropertiesCompareDlg, CPropertyPage)
    ON_LBN_DBLCLK(1166, OnRecord)
END_MESSAGE_MAP()
CPropertiesCompareDlg::CPropertiesCompareDlg(CGDBEditRecordCompare* pObject) : CPropertyPage(215,0,(DWORD)0x34)
{
    AfxInitRichEdit2();
    m_pPSP->dwFlags &= ~PSP_HASHELP;
    m_pObject = pObject;
}
CPropertiesCompareDlg::~CPropertiesCompareDlg()
{
}
void CPropertiesCompareDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 1166, m_Records);
    DDX_Control(pDX, 1167, m_Name);
    DDX_Control(pDX, 1046, m_Schema);
}
BOOL CPropertiesCompareDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    CThemeMgr::DisableTheme(this);
    m_Name.Init();
    m_Schema.Init();
    m_Name.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    m_Schema.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
    LoadProperties();
    return TRUE;
}
bool CPropertiesCompareDlg::LoadProperties()
{
    if (!m_pObject) return false;
    SETTEXTEX Text;
    Text.codepage=1200;
    Text.flags=ST_DEFAULT;
    m_Name.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->GetName()));
    if (m_pObject->m_pSchema)
    {
        Text.codepage=1200;
        Text.flags=ST_DEFAULT;
        m_Schema.SendMessage(EM_SETTEXTEX,(WPARAM)&Text,(LPARAM)(const wchar_t*)(m_pObject->m_pSchema->GetName()));
    }
    std::wstring sPath;
    for (uint32 i = 0; i < m_pObject->m_RecordList.size(); ++i)
    {
        theApp.m_GDBEditMgr.GetRecordPath(m_pObject->m_RecordList[i], sPath);
        int nItem = m_Records.AddString(sPath.c_str());
        m_Records.SetItemDataPtr(nItem, m_pObject->m_RecordList[i]);
    }
    return true;
}
void CPropertiesCompareDlg::OnRecord()
{
    CPoint Point;
    GetCursorPos(&Point);
    m_Records.ScreenToClient(&Point);
    BOOL bOutside;
    UINT nItem = m_Records.ItemFromPoint(Point, bOutside);
    if (bOutside != TRUE)
    {
        CGDBEditRecord* pRecord = (CGDBEditRecord*)m_Records.GetItemDataPtr(nItem);
        if (pRecord) ((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
    }
}
