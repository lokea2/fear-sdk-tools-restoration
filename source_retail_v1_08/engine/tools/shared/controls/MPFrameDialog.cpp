//------------------------------------------------------------------
// MPFrameDialog.cpp
//
// A dialog whose controls are arranged in frames
//------------------------------------------------------------------
#include "bdefs.h"
#include "mpframedialog.h"

IMPLEMENT_DYNAMIC(CMPFrameDialog, CDialog)

BEGIN_MESSAGE_MAP(CMPFrameDialog, CDialog)
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_WM_SIZING()
END_MESSAGE_MAP()

CMPFrameDialog::CMPFrameDialog(LPCTSTR pszTemplate, CWnd* pParent) :
	CDialog(pszTemplate, pParent)
{
}

CMPFrameDialog::CMPFrameDialog(UINT nTemplateID, CWnd* pParent) :
	CDialog(nTemplateID, pParent)
{
}

CMPFrameDialog::~CMPFrameDialog()
{
}

void CMPFrameDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BOOL CMPFrameDialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	CreateLayout();
	return TRUE;
}

void CMPFrameDialog::OnDestroy()
{
	SaveLayout();
	CDialog::OnDestroy();
}

void CMPFrameDialog::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);

	//the grip is in the lower right corner
	if(::IsWindow(m_SizeGrip.GetSafeHwnd()))
	{
		RECT rcGrip;
		m_SizeGrip.GetWindowRect(&rcGrip);
		m_SizeGrip.SetWindowPos(NULL, cx - (rcGrip.right - rcGrip.left), cy - (rcGrip.bottom - rcGrip.top), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	if(m_pContainer)
		m_pContainer->SetRect(CRect(0, 0, cx, cy));
}

void CMPFrameDialog::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);

	//do not let the window get too small
	switch(nSide)
	{
	case WMSZ_LEFT:
		pRect->left = LTMIN(pRect->right - m_MinSize.cx, pRect->left);
		break;

	case WMSZ_RIGHT:
		pRect->right = LTMAX(pRect->left + m_MinSize.cx, pRect->right);
		break;

	case WMSZ_TOP:
		pRect->top = LTMIN(pRect->bottom - m_MinSize.cy, pRect->top);
		break;

	case WMSZ_TOPLEFT:
		pRect->top = LTMIN(pRect->bottom - m_MinSize.cy, pRect->top);
		pRect->left = LTMIN(pRect->right - m_MinSize.cx, pRect->left);
		break;

	case WMSZ_TOPRIGHT:
		pRect->top = LTMIN(pRect->bottom - m_MinSize.cy, pRect->top);
		pRect->right = LTMAX(pRect->left + m_MinSize.cx, pRect->right);
		break;

	case WMSZ_BOTTOM:
		pRect->bottom = LTMAX(pRect->top + m_MinSize.cy, pRect->bottom);
		break;

	case WMSZ_BOTTOMLEFT:
		pRect->left = LTMIN(pRect->right - m_MinSize.cx, pRect->left);
		pRect->bottom = LTMAX(pRect->top + m_MinSize.cy, pRect->bottom);
		break;

	case WMSZ_BOTTOMRIGHT:
		pRect->right = LTMAX(pRect->left + m_MinSize.cx, pRect->right);
		pRect->bottom = LTMAX(pRect->top + m_MinSize.cy, pRect->bottom);
		break;
	}
}
