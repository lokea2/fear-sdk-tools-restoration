#include "stdafx.h"
#include "GDBEditTypeIntegerValueDlg.h"
#include "GDBEditTypeIntegerView.h"
#include "GDBEditTypeInteger.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeIntegerValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeIntegerValueDlg::CGDBEditTypeIntegerValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeIntegerValueDlg::~CGDBEditTypeIntegerValueDlg()
{
}

void CGDBEditTypeIntegerValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1011, m_Edit);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeIntegerValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
END_MESSAGE_MAP()

BOOL CGDBEditTypeIntegerValueDlg::CreateValueDlg(IGDBEditTypeView* pView, int32 nValue, CWnd* pParent)
{
	m_nValue = nValue;
	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", nValue);
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeIntegerValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Edit.SetWindowText(m_sText.c_str());
	return TRUE;
}

void CGDBEditTypeIntegerValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Edit.GetSafeHwnd()))
	{
		CRect rc(0, 0, cx, cy);
		rc.DeflateRect(2, 2);
		m_Edit.SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	}
}

void CGDBEditTypeIntegerValueDlg::UpdateValue()
{
	CString sText;
	m_Edit.GetWindowText(sText);
	m_nValue = min(static_cast<CGDBEditTypeInteger*>(m_pView->m_pParentType)->GetIntegerAttribData()->GetMax(),
		max(static_cast<CGDBEditTypeInteger*>(m_pView->m_pParentType)->GetIntegerAttribData()->GetMin(), _wtoi(sText)));

	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", m_nValue);
	m_sText = szValue;
}
