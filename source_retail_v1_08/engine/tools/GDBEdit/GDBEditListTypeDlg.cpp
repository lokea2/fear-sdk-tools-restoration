// The base of the small dialogs that edit one value inside the list. See GDBEditListTypeDlg.h about the names.
#include "stdafx.h"
#include "GDBEditListTypeDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditGDIMgr.h"

IMPLEMENT_DYNAMIC(CGDBEditListTypeDlg, CDialog)

CGDBEditListTypeDlg::CGDBEditListTypeDlg(UINT nIDTemplate, CWnd* pParent)
	: CDialog(nIDTemplate, pParent)
{
	m_pView = NULL;
}

CGDBEditListTypeDlg::~CGDBEditListTypeDlg()
{
}

BEGIN_MESSAGE_MAP(CGDBEditListTypeDlg, CDialog)
	ON_WM_ERASEBKGND()
	ON_WM_DESTROY()
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

void CGDBEditListTypeDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BOOL CGDBEditListTypeDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_bCancelled = false;
	return TRUE;
}

BOOL CGDBEditListTypeDlg::PreCreateWindow(CREATESTRUCT& cs)
{
	cs.lpszClass = AfxRegisterWndClass(0, NULL, (HBRUSH)(COLOR_WINDOW + 1), NULL);
	return CDialog::PreCreateWindow(cs);
}

void CGDBEditListTypeDlg::OnDestroy()
{
	if (!m_bCancelled)
		UpdateValue();
	CDialog::OnDestroy();
}

HBRUSH CGDBEditListTypeDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	pDC->SetBkMode(TRANSPARENT);
	switch (nCtlColor)
	{
	case CTLCOLOR_DLG:
	case CTLCOLOR_STATIC:
		return g_GDIMgr.GetBrush(4);
	}
	return hBrush;
}

BOOL CGDBEditListTypeDlg::CreateValueDlg(IGDBEditTypeView* pView, UINT nIDTemplate, CWnd* pParent)
{
	m_pView = pView;
	return CDialog::Create(nIDTemplate, pParent);
}

BOOL CGDBEditListTypeDlg::OnEraseBkgnd(CDC* pDC)
{
	return CDialog::OnEraseBkgnd(pDC);
}

void CGDBEditListTypeDlg::OnOK()
{
	m_bCancelled = false;
	CDialog::OnOK();
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	pList->EndEdit(false, true);
}

void CGDBEditListTypeDlg::OnCancel()
{
	m_bCancelled = true;
	CDialog::OnCancel();
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	pList->EndEdit(false, true);
}
