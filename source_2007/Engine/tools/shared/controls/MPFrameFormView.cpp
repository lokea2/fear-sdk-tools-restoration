//------------------------------------------------------------------
// MPFrameFormView.cpp
//
// A form view whose controls are arranged in frames
//------------------------------------------------------------------
#include "bdefs.h"
#include "mpframeformview.h"

IMPLEMENT_DYNAMIC(CMPFrameFormView, CFormView)

BOOL CMPFrameFormView::Create(DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext)
{
	return CFormView::Create(NULL, NULL, dwStyle, rect, pParentWnd, nID, pContext);
}

void CMPFrameFormView::DoDataExchange(CDataExchange* pDX)
{
	CFormView::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CMPFrameFormView, CFormView)
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_CREATE()
	ON_MESSAGE(WM_INITDIALOG, OnHandleInitDialog)
	ON_WM_NCPAINT()
	ON_WM_NCCALCSIZE()
END_MESSAGE_MAP()

CMPFrameFormView::CMPFrameFormView(UINT nTemplateID) :
	CFormView(nTemplateID)
{
}

CMPFrameFormView::~CMPFrameFormView()
{
}

LRESULT CMPFrameFormView::OnHandleInitDialog(WPARAM wParam, LPARAM lParam)
{
	CFormView::HandleInitDialog(wParam, lParam);
	UpdateData(FALSE);

	//a flat border instead of the sunken one
	if(GetExStyle() & (WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE))
		ModifyStyle(GetSafeHwnd(), 0, WS_BORDER, SWP_FRAMECHANGED);
	ModifyStyleEx(GetSafeHwnd(), WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE, 0, SWP_FRAMECHANGED);

	BOOL bResult = OnInitDialog();
	CreateLayout();
	return bResult;
}

int CMPFrameFormView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CFormView::OnCreate(lpCreateStruct) == -1)
		return -1;

	if(GetExStyle() & (WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE))
		ModifyStyle(GetSafeHwnd(), 0, WS_BORDER, SWP_FRAMECHANGED);
	ModifyStyleEx(GetSafeHwnd(), WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE, 0, SWP_FRAMECHANGED);

	return 0;
}

void CMPFrameFormView::OnDestroy()
{
	SaveLayout();
	CFormView::OnDestroy();
}

void CMPFrameFormView::OnSize(UINT nType, int cx, int cy)
{
	CFormView::OnSize(nType, cx, cy);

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

void CMPFrameFormView::OnSizing(UINT nSide, LPRECT pRect)
{
	CFormView::OnSizing(nSide, pRect);
}

void CMPFrameFormView::OnNcPaint()
{
	Default();

	if(GetStyle() & WS_BORDER)
	{
		CPen Pen(PS_SOLID, 1, GetSysColor(COLOR_GRAYTEXT));

		HDC hDC = ::GetWindowDC(GetSafeHwnd());
		HGDIOBJ hOldBrush = ::SelectObject(hDC, ::GetStockObject(NULL_BRUSH));
		HGDIOBJ hOldPen = ::SelectObject(hDC, (HPEN)Pen);

		::Rectangle(hDC, m_rcWindow.left, m_rcWindow.top, m_rcWindow.right, m_rcWindow.bottom);

		::SelectObject(hDC, hOldPen);
		::SelectObject(hDC, hOldBrush);
		::ReleaseDC(GetSafeHwnd(), hDC);
	}
}

void CMPFrameFormView::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* pParams)
{
	m_rcWindow = pParams->rgrc[0];
	m_rcWindow.OffsetRect(-m_rcWindow.left, -m_rcWindow.top);

	//room for a border of one pixel
	if(GetStyle() & WS_BORDER)
	{
		pParams->rgrc[0].left -= GetSystemMetrics(SM_CXBORDER);
		pParams->rgrc[0].right += GetSystemMetrics(SM_CXBORDER);
		pParams->rgrc[0].top -= GetSystemMetrics(SM_CYBORDER);
		pParams->rgrc[0].bottom += GetSystemMetrics(SM_CYBORDER);
		pParams->rgrc[0].left++;
		pParams->rgrc[0].right--;
		pParams->rgrc[0].top++;
		pParams->rgrc[0].bottom--;
	}

	Default();
}

void CMPFrameFormView::OnInitialUpdate()
{
	CFormView::OnInitialUpdate();

	if(GetExStyle() & (WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE))
		ModifyStyle(GetSafeHwnd(), 0, WS_BORDER, SWP_FRAMECHANGED);
	ModifyStyleEx(GetSafeHwnd(), WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE, 0, SWP_FRAMECHANGED);

	//no scroll bars. The size must not be empty.
	CRect rcClient;
	GetClientRect(&rcClient);
	if(rcClient.right == rcClient.left)
		rcClient.right++;
	if(rcClient.bottom == rcClient.top)
		rcClient.bottom++;
	SetScaleToFitSize(rcClient.Size());
}
