#include "stdafx.h"
#include "GDBEditTypeFloatValueDlg.h"
#include "GDBEditTypeFloatView.h"
#include "GDBEditTypeFloat.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFloatValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeFloatValueDlg::CGDBEditTypeFloatValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeFloatValueDlg::~CGDBEditTypeFloatValueDlg()
{
}

void CGDBEditTypeFloatValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1013, m_Edit);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeFloatValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
END_MESSAGE_MAP()

BOOL CGDBEditTypeFloatValueDlg::CreateValueDlg(IGDBEditTypeView* pView, float fValue, CWnd* pParent)
{
	m_fValue = fValue;
	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f", fValue);
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeFloatValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Edit.SetWindowText(m_sText.c_str());
	return TRUE;
}

void CGDBEditTypeFloatValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Edit.GetSafeHwnd()))
	{
		CRect rc(0, 0, cx, cy);
		rc.DeflateRect(2, 2);
		m_Edit.SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	}
}

void CGDBEditTypeFloatValueDlg::UpdateValue()
{
	CString sText;
	m_Edit.GetWindowText(sText);
	swscanf(sText, L"%f", &m_fValue);
	CGDBEditSchemaAttribDataFloat* pData = static_cast<CGDBEditTypeFloat*>(m_pView->m_pParentType)->GetFloatAttribData();
	m_fValue = min(pData->m_fMax, max(pData->m_fMin, m_fValue));

	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f", m_fValue);
	m_sText = szValue;
}
