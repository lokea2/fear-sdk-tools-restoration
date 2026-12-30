#include "stdafx.h"
#include "MainFrm.h"
#include <afxpriv.h>

void CMainFrame::RepositionBars(UINT nIDFirst, UINT nIDLast, UINT nIDLeftOver, UINT nFlags, LPRECT lpRectParam, LPCRECT lpRectClient, BOOL bStretch)
{
	#line 75
    ASSERT(nFlags == 0 || (nFlags & ~reposNoPosLeftOver) == reposQuery || (nFlags & ~reposNoPosLeftOver) == reposExtra);
    AFX_SIZEPARENTPARAMS layout;
	HWND hWndLeftOver = NULL;

	layout.bStretch = bStretch;
	layout.sizeTotal.cx = layout.sizeTotal.cy = 0;
	if(lpRectClient != NULL)
		layout.rect = *lpRectClient;
	else
		GetClientRect(&layout.rect);

	if((nFlags & ~reposNoPosLeftOver) != reposQuery)
		layout.hDWP = ::BeginDeferWindowPos(8);
	else
		layout.hDWP = NULL;

	for(HWND hWndChild = ::GetTopWindow(m_hWnd); hWndChild != NULL; hWndChild = ::GetNextWindow(hWndChild, GW_HWNDNEXT))
	{
		UINT nIDC = (UINT)(WORD)::GetDlgCtrlID(hWndChild);
		CWnd* pWnd = CWnd::FromHandlePermanent(hWndChild);
		if(nIDC == nIDLeftOver)
			hWndLeftOver = hWndChild;
		else if(nIDC >= nIDFirst && nIDC <= nIDLast && pWnd != NULL)
			::SendMessage(hWndChild, WM_SIZEPARENT, 0, (LPARAM)&layout);
	}

	if((nFlags & ~reposNoPosLeftOver) == reposQuery)
	{
		#line 111
        ASSERT(lpRectParam != NULL);
        if(bStretch)
			::CopyRect(lpRectParam, &layout.rect);
		else
		{
			lpRectParam->left = lpRectParam->top = 0;
			lpRectParam->right = layout.sizeTotal.cx;
			lpRectParam->bottom = layout.sizeTotal.cy;
		}
		return;
	}

	if(nIDLeftOver != 0 && hWndLeftOver != NULL)
	{
		CWnd* pLeftOver = CWnd::FromHandle(hWndLeftOver);
		if((nFlags & ~reposNoPosLeftOver) == reposExtra)
		{
			#line 130
            ASSERT(lpRectParam != NULL);
            layout.rect.left += lpRectParam->left;
			layout.rect.top += lpRectParam->top;
			layout.rect.right -= lpRectParam->right;
			layout.rect.bottom -= lpRectParam->bottom;
		}

		if(m_pTreeSplitter)
		{
			CRect rcViews;
			CopyRect(&rcViews, &layout.rect);
			m_pTreeSplitter->RecalcLayout(&rcViews, NULL);

			CRect rcTree;
			m_pTreeView->GetWindowRect(&rcTree);
			ScreenToClient(&rcTree);
			layout.rect.left = rcTree.right + m_pTreeSplitter->GetSize();
		}

		if((nFlags & reposNoPosLeftOver) != reposNoPosLeftOver)
			{
            pLeftOver->CalcWindowRect(&layout.rect);
            CRect rcViews = layout.rect;
            if(m_pListSplitter)
            {
                rcViews.InflateRect(-1,-1);
                m_pListSplitter->RecalcLayout(&rcViews,NULL);
            }
        }
	}

	if(layout.hDWP)
		::EndDeferWindowPos(layout.hDWP);
}

// CFrameWnd::RecalcLayout with RepositionBars
void CMainFrame::RecalcLayout(BOOL bNotify)
{
	if(m_bInRecalcLayout)
		return;

	m_bInRecalcLayout = TRUE;
	m_nIdleFlags &= ~(idleLayout | idleNotify);

	if(GetStyle() & FWS_SNAPTOBARS)
	{
		CRect rect(0, 0, 32767, 32767);
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposQuery, &rect, &rect, FALSE);
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, &rect, TRUE);
		CalcWindowRect(&rect);
		SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
	}
	else
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, NULL, TRUE);

	m_bInRecalcLayout = FALSE;
}
