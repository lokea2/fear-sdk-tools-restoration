//------------------------------------------------------------------
// MPFrameControl.cpp
//
// A window in a frame
//------------------------------------------------------------------
#include "bdefs.h"
#include "mpframecontrol.h"
#include "mpframecontainer.h"

CMPFrameControl::CMPFrameControl() :
	m_pContainer(NULL),
	m_eType(eControl_None)
{
}

CMPFrameControl::~CMPFrameControl()
{
}

void CMPFrameControl::SetContainer(CMPFrameContainer* pContainer)
{
	m_pContainer = pContainer;
}

CMPFrameControlWnd::CMPFrameControlWnd(HWND hWnd) :
	m_hWnd(hWnd),
	m_hParent(NULL)
{
	m_eType = eControl_Window;





















	LTASSERT(m_hWnd, "Invalid window pointer!");

	if(m_hWnd)
	{
		m_hParent = ::GetParent(m_hWnd);
		::GetWindowRect(m_hWnd, &m_rcOriginal);
	}
}

void CMPFrameControlWnd::SetContainer(CMPFrameContainer* pContainer)
{
	m_pContainer = pContainer;

	if(m_hWnd)
	{
		::SetParent(m_hWnd, pContainer ? pContainer->m_hWnd : m_hParent);

		//the messages still go to the dialog
		CWnd* pParent = CWnd::FromHandle(m_hParent);
		CWnd* pWnd = CWnd::FromHandle(m_hWnd);
		pWnd->SetOwner(pParent);
	}
}

void CMPFrameControlWnd::SetSize(int nWidth, int nHeight)
{
	if(m_hWnd)
		::SetWindowPos(m_hWnd, NULL, 0, 0, nWidth, nHeight, SWP_NOMOVE | SWP_NOZORDER);
}

void CMPFrameControlWnd::SetPos(int nX, int nY)
{
	if(m_hWnd)
		::SetWindowPos(m_hWnd, NULL, nX, nY, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void CMPFrameControlWnd::SetRect(CRect rcControl)
{
	if(m_hWnd)
		::SetWindowPos(m_hWnd, NULL, rcControl.left, rcControl.top, rcControl.Width(), rcControl.Height(), SWP_NOZORDER);
}

void CMPFrameControlWnd::GetRect(RECT* pRect)
{
	if(m_hWnd)
	{
		::GetWindowRect(m_hWnd, pRect);

		if(::GetParent(m_hWnd))
		{
			::ScreenToClient(::GetParent(m_hWnd), (POINT*)&pRect->left);
			::ScreenToClient(::GetParent(m_hWnd), (POINT*)&pRect->right);
		}
	}
}

void CMPFrameControlWnd::GetMinSize(SIZE* pSize, bool bLayout)
{
	pSize->cx = m_rcOriginal.right - m_rcOriginal.left;
	pSize->cy = m_rcOriginal.bottom - m_rcOriginal.top;
}
