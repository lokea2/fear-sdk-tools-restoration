//------------------------------------------------------------------
//
//   MODULE  : SPELLDLGBAR.CPP
//
//   PURPOSE : Implements class CSpellDlgBar
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "SpellDlgBar.h"

static const char *s_pszPages[] =
{
	"   Effects   ",
	"   Prefabs   "
};

BEGIN_MESSAGE_MAP(CSpellDlgBar, CDialogBar)
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_NOTIFY(TCN_SELCHANGE, IDC_EFFECTTAB, OnSelchangeTab)
END_MESSAGE_MAP()

CSpellDlgBar::CSpellDlgBar()
{
	m_bInitialized = false;
	m_nSplitterWidth = 0;
	m_nPage = 0;
	memset(m_pPages, 0, sizeof(m_pPages));
}

CSize CSpellDlgBar::CalcDynamicLayout(int nLength, DWORD nMode)
{
	CSize szBar = CDialogBar::CalcDynamicLayout(nLength, nMode);
	if (!m_bInitialized)
		return szBar;

	m_szBar.cy = szBar.cy;
	return m_szBar;
}

CSize CSpellDlgBar::CalcFixedLayout(BOOL bStretch, BOOL bHorz)
{
	CSize szBar = CDialogBar::CalcFixedLayout(bStretch, bHorz);
	if (!m_bInitialized)
		return szBar;

	m_szBar.cy = szBar.cy;
	return m_szBar;
}

void CSpellDlgBar::ResizeBar(int nOffset)
{
	CWnd *pParent = GetParent();

	CRect rcParent;
	pParent->GetClientRect(&rcParent);
	pParent->ClientToScreen(&rcParent);

	CRect rcBar;
	GetWindowRect(&rcBar);

	if (nOffset < m_nSplitterWidth - rcBar.Width())
		nOffset = m_nSplitterWidth - rcBar.Width();
	else if (nOffset > rcParent.Width() - rcBar.Width())
		nOffset = rcParent.Width() - rcBar.Width();

	CRect rcNew;
	rcNew.top = rcBar.top - rcParent.top;
	rcNew.bottom = rcBar.bottom - rcParent.top;
	rcNew.left = rcBar.left - rcParent.left;
	rcNew.right = rcBar.right - rcParent.left + nOffset;

	m_szBar.cx = rcNew.Width();
	m_szBar.cy = rcNew.Height();
	MoveWindow(&rcNew);
}

void CSpellDlgBar::Collapse()
{
	m_szRestore = m_szBar;
	m_szBar.cx = m_nSplitterWidth;
	((CFrameWnd *)GetParent())->RecalcLayout();
}

void CSpellDlgBar::Restore()
{
	m_szBar = m_szRestore;
	((CFrameWnd *)GetParent())->RecalcLayout();
}

void CSpellDlgBar::OnSize(UINT nType, int cx, int cy)
{
	CDialogBar::OnSize(nType, cx, cy);

	if (!m_SizeCtrl.IsInitialized())
		m_SizeCtrl.Initialize(this);
	m_SizeCtrl.Resize();

	CRect rcSplitter;
	CWnd *pSplitter = GetDlgItem(IDC_EFFECTSPLITTER);
	if (pSplitter && pSplitter->m_hWnd && m_wndSplitter.m_hWnd)
	{
		pSplitter->GetWindowRect(&rcSplitter);
		ScreenToClient(&rcSplitter);
		m_wndSplitter.MoveWindow(&rcSplitter);
	}

	CTabCtrl *pTab = (CTabCtrl *)GetDlgItem(IDC_EFFECTTAB);
	if (pTab && pTab->m_hWnd)
	{
		CRect rcTab;
		pTab->GetWindowRect(&rcTab);
		ScreenToClient(&rcTab);
		pTab->AdjustRect(FALSE, &rcTab);

		for (int i = 0; i < NUM_PAGES; i++)
		{
			if (m_pPages[i] && m_pPages[i]->m_hWnd)
				m_pPages[i]->MoveWindow(&rcTab);
		}
	}

	((CFrameWnd *)GetParent())->RecalcLayout();
}

void CSpellDlgBar::OnDestroy()
{
	if (m_wndSplitter.m_hWnd)
		m_wndSplitter.DestroyWindow();

	for (int i = 0; i < NUM_PAGES; i++)
	{
		if (m_pPages[i] && m_pPages[i]->m_hWnd)
			m_pPages[i]->DestroyWindow();
	}

	CDialogBar::OnDestroy();
}

void CSpellDlgBar::OnSelchangeTab(NMHDR* pNMHDR, LRESULT* pResult)
{
	CTabCtrl *pTab = (CTabCtrl *)GetDlgItem(IDC_EFFECTTAB);
	if (pTab && pTab->m_hWnd)
	{
		int nPage = pTab->GetCurSel();
		if (nPage != m_nPage)
		{
			if (m_pPages[m_nPage])
			{
				m_pPages[m_nPage]->ShowWindow(SW_HIDE);
				m_pPages[m_nPage]->SendMessage(WM_USER_SHOWPAGE, FALSE, 0);
			}

			if (m_pPages[nPage])
			{
				m_pPages[nPage]->ShowWindow(SW_SHOW);
				m_pPages[nPage]->SendMessage(WM_USER_SHOWPAGE, TRUE, 0);
			}
			m_nPage = nPage;
		}
	}
	*pResult = 0;
}

void CSpellDlgBar::CreateSplitter()
{
	CWnd *pSplitter = GetDlgItem(IDC_EFFECTSPLITTER);
	if (pSplitter && pSplitter->m_hWnd)
	{
		CRect rcSplitter;
		pSplitter->GetWindowRect(&rcSplitter);
		ScreenToClient(&rcSplitter);
		m_nSplitterWidth = rcSplitter.Width();

		pSplitter->ShowWindow(SW_HIDE);
		m_wndSplitter.Create(NULL, NULL, WS_CHILD | WS_VISIBLE, rcSplitter, this, 0);
		m_wndSplitter.ShowWindow(SW_SHOW);
	}
}

void CSpellDlgBar::CreatePages()
{
	CTabCtrl *pTab = (CTabCtrl *)GetDlgItem(IDC_EFFECTTAB);
	for (int i = 0; i < NUM_PAGES; i++)
		pTab->InsertItem(i, s_pszPages[i]);

	m_dlgEffects.Create(IDD_EFFECTLIST, this);
	m_dlgEffects.ShowWindow(SW_HIDE);
	m_dlgPrefabs.Create(IDD_PREFABLIST, this);
	m_dlgPrefabs.ShowWindow(SW_HIDE);

	m_pPages[ePage_Effects] = &m_dlgEffects;
	m_pPages[ePage_Prefabs] = &m_dlgPrefabs;

	if (m_pPages[m_nPage] && m_pPages[m_nPage]->m_hWnd)
		m_pPages[m_nPage]->ShowWindow(SW_SHOW);
}

bool CSpellDlgBar::Init()
{
	CRect rcBar;
	GetWindowRect(&rcBar);
	m_szBar.cx = rcBar.Width();
	m_szBar.cy = rcBar.Height();

	m_SizeCtrl.AddControl(IDC_EFFECTTAB, 0, 0, 0, 0);
	m_SizeCtrl.AddControl(IDC_EFFECTSPLITTER, 1, 0, 0, 0);

	CreateSplitter();
	CreatePages();

	m_bInitialized = true;
	return true;
}
