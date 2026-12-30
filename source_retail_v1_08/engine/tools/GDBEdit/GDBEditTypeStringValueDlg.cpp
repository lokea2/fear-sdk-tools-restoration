#include "stdafx.h"
#include "GDBEditTypeStringValueDlg.h"
#include "GDBEditTypeStringView.h"
#include "GDBEditTypeString.h"
#include "GDBEditFind.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeStringValueDlg, CGDBEditListTypeDlg)

CGDBEditTypeStringValueDlg::CGDBEditTypeStringValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeStringValueDlg::~CGDBEditTypeStringValueDlg()
{
}

void CGDBEditTypeStringValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1002, m_Edit);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeStringValueDlg, CGDBEditListTypeDlg)
	ON_EN_KILLFOCUS(1002, OnKillFocus)
	ON_WM_SIZE()
END_MESSAGE_MAP()

BOOL CGDBEditTypeStringValueDlg::CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent)
{
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeStringValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_bCancelled = false;
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	SETTEXTEX Text;
	Text.codepage = 1200;
	Text.flags = ST_DEFAULT;
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)m_sText.c_str());

	int nMax = static_cast<CGDBEditTypeString*>(m_pView->m_pParentType)->GetStringAttribData()->m_nMaxLength;
	if (nMax != -1)
		m_Edit.SendMessage(EM_LIMITTEXT, nMax);
	return TRUE;
}

void CGDBEditTypeStringValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Edit.GetSafeHwnd()))
	{
		CRect rc(0, 0, cx, cy);
		rc.DeflateRect(2, 2);
		m_Edit.SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	}
}

void CGDBEditTypeStringValueDlg::UpdateValue()
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = 2 * m_Edit.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) + 2;
	char* szBuffer = new char[nBytes];

	GETTEXTEX Text = { 0 };
	Text.cb = nBytes;
	Text.codepage = 1200;
	Text.flags = GT_DEFAULT;
	m_Edit.SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)szBuffer);
	m_sText = (const wchar_t*)szBuffer;
	delete[] szBuffer;
}

void CGDBEditTypeStringValueDlg::OnKillFocus()
{
}
