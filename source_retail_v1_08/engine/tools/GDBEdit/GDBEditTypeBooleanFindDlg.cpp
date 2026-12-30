#include "stdafx.h"
#include "GDBEditTypeBooleanFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeBooleanFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeBooleanFindDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CGDBEditTypeBooleanFindDlg::CGDBEditTypeBooleanFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
}

CGDBEditTypeBooleanFindDlg::~CGDBEditTypeBooleanFindDlg()
{
}

void CGDBEditTypeBooleanFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}

void CGDBEditTypeBooleanFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1117, m_Find);
	DDX_Control(pDX, 1118, m_Replace);
}

BOOL CGDBEditTypeBooleanFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Find.SetCurSel(0);
	m_Replace.SetCurSel(0);

	CRect Rect;
	GetClientRect(&Rect);
	int nHeight = Rect.Height();
	int nWidth = Rect.Width();
	ResizeControl(&m_Find, nWidth, nHeight);
	ResizeControl(&m_Replace, nWidth, nHeight);
	return TRUE;
}

void CGDBEditTypeBooleanFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}

void CGDBEditFindControlDlg::ResizeControl(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect Rect;
		pControl->GetWindowRect(&Rect);
		ScreenToClient(&Rect);
		pControl->SetWindowPos(NULL, 0, 0, nWidth - Rect.left, Rect.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}
