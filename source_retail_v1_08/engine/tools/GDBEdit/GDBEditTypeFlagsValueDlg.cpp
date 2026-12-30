// The dialog that edits Flags inside the list. See GDBEditTypeFlagsValueDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFlagsValueDlg.h"
#include "GDBEditTypeFlagsValueActivateDlg.h"
#include "GDBEditTypeFlags.h"
#include "GDBEditTypeView.h"
#include "GDBEditListViewList.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFlagsValueDlg, CGDBEditListTypeDlg)
CGDBEditTypeFlagsValueDlg::CGDBEditTypeFlagsValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeFlagsValueDlg::~CGDBEditTypeFlagsValueDlg()
{
}

void CGDBEditTypeFlagsValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 219, m_Edit);
	DDX_Control(pDX, 1241, m_Activate);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeFlagsValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_BN_CLICKED(1241, OnBnClickedTypeFlagsActivate)
END_MESSAGE_MAP()

BOOL CGDBEditTypeFlagsValueDlg::CreateValueDlg(IGDBEditTypeView* pView, int32 nFlags, CWnd* pParent)
{
	m_nFlags = nFlags;
	wchar_t szText[30];
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", nFlags);
	m_sText = szText;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeFlagsValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Edit.SetWindowText(m_sText.c_str());
	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_Activate, L"More");
	m_Activate.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	return TRUE;
}

void CGDBEditTypeFlagsValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Edit.GetSafeHwnd()))
	{
		CRect rc(0, 0, cx, cy);
		rc.DeflateRect(2, 2);
		CRect rcButton;
		m_Activate.GetWindowRect(&rcButton);
		rc.right -= rcButton.Width();
		m_Edit.SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
		m_Activate.SetWindowPos(NULL, rc.right, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CGDBEditTypeFlagsValueDlg::UpdateValue()
{
	CString sText;
	m_Edit.GetWindowText(sText);
	uint32 nFlags = 0;
	swscanf(sText, L"0x%X", &nFlags);
	wchar_t szText[30];
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", nFlags);
	m_sText = szText;
}

BOOL CGDBEditTypeFlagsValueDlg::PreTranslateMessage(MSG* pMsg)
{
	if (::IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);
	return CGDBEditListTypeDlg::PreTranslateMessage(pMsg);
}

void CGDBEditTypeFlagsValueDlg::OnBnClickedTypeFlagsActivate()
{
	CString sText;
	m_Edit.GetWindowText(sText);
	uint32 nFlags = 0;
	swscanf(sText, L"0x%X", &nFlags);
	CGDBEditTypeFlagsValueActivateDlg Dialog(m_pView->GetList()->GetParentFrame());
#line 137
	LTASSERT(m_pView, "CGDBEditTypeFlagsValueDlg::OnBnClickedTypeFlagsActivate");
	LTASSERT(m_pView->GetParentType(), "CGDBEditTypeFlagsValueDlg::OnBnClickedTypeFlagsActivate");
	LTASSERT(m_pView->GetParentType()->GetAttribData(), "CGDBEditTypeFlagsValueDlg::OnBnClickedTypeFlagsActivate");
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	if (pList)
		pList->m_bDropDownOpen = true;
	if (Dialog.DoModal((CGDBEditSchemaAttribDataFlags*)m_pView->GetParentType()->GetAttribData(), nFlags) == IDOK)
	{
		wchar_t szText[30];
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", Dialog.GetFlags());
		m_sText = szText;
		m_Edit.SetWindowText(m_sText.c_str());
	}
	if (pList)
		pList->m_bDropDownOpen = false;
}
