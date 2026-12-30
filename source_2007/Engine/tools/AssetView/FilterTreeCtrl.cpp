// FilterTreeCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "FilterTreeCtrl.h"
#include "GDISurface.h"
#include "ThemeMgr.h"
#include <tmschema.h>

IMPLEMENT_DYNAMIC(CFilterTreeCtrl, CTreeCtrl)

BEGIN_MESSAGE_MAP(CFilterTreeCtrl, CTreeCtrl)
	ON_NOTIFY_REFLECT(TVN_KEYDOWN, OnKeyDown)
	ON_NOTIFY_REFLECT(NM_CLICK, OnClick)
	ON_NOTIFY_REFLECT(NM_DBLCLK, OnDblclk)
END_MESSAGE_MAP()

CFilterTreeCtrl::CFilterTreeCtrl()
{
}

CFilterTreeCtrl::~CFilterTreeCtrl()
{
}

void CFilterTreeCtrl::OnKeyDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTVKEYDOWN pTVKeyDown = reinterpret_cast<LPNMTVKEYDOWN>(pNMHDR);
	*pResult = 0;

	if(pTVKeyDown->wVKey == VK_SPACE)
	{
		HTREEITEM hItem = GetSelectedItem();
		if(!hItem)
			return;

		//1 is an empty box, 2 a box with a mark
		switch(GetItemState(hItem, TVIS_STATEIMAGEMASK) >> 12 & 0xF)
		{
			case 1 :
				SetItemState(hItem, INDEXTOSTATEIMAGEMASK(2), TVIS_STATEIMAGEMASK);
				*pResult = 1;
				break;
			case 2 :
				SetItemState(hItem, INDEXTOSTATEIMAGEMASK(1), TVIS_STATEIMAGEMASK);
				*pResult = 1;
				break;
		}
	}
}

void CFilterTreeCtrl::OnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint ptCursor;
	GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);

	UINT nFlags = 0;
	HTREEITEM hItem = HitTest(ptCursor, &nFlags);
	if(nFlags & TVHT_ONITEMSTATEICON)
	{
		switch(GetItemState(hItem, TVIS_STATEIMAGEMASK) >> 12 & 0xF)
		{
			case 1 :
				SetItemState(hItem, INDEXTOSTATEIMAGEMASK(2), TVIS_STATEIMAGEMASK);
				*pResult = 0;
				break;
			case 2 :
				SetItemState(hItem, INDEXTOSTATEIMAGEMASK(1), TVIS_STATEIMAGEMASK);
				*pResult = 0;
				break;
		}
	}
}

void CFilterTreeCtrl::OnDblclk(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint ptCursor;
	GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);

	UINT nFlags = 0;
	HTREEITEM hItem = HitTest(ptCursor, &nFlags);
	if(nFlags & TVHT_ONITEMSTATEICON)
	{
		switch(GetItemState(hItem, TVIS_STATEIMAGEMASK) >> 12 & 0xF)
		{
			case 1 :
				SetItemState(hItem, INDEXTOSTATEIMAGEMASK(2), TVIS_STATEIMAGEMASK);
				*pResult = 1;
				break;
			case 2 :
				SetItemState(hItem, INDEXTOSTATEIMAGEMASK(1), TVIS_STATEIMAGEMASK);
				*pResult = 1;
				break;
		}
	}
}

bool CFilterTreeCtrl::CreateStateImages()
{
	if(CThemeMgr::IsAppThemed())
		return CreateThemedStateImages();
	else
		return CreateClassicStateImages();
}

bool CFilterTreeCtrl::CreateThemedStateImages()
{
	CRect rcImage(0, 0, 16, 16);
	CRect rcBox(1, 2, 14, 15);

	m_StateImageList.Create(16, 16, ILC_COLOR32 | ILC_MASK, 2, 0);
	m_StateImageList.SetBkColor(GetSysColor(COLOR_WINDOW));

	CGDISurface Surface;
	Surface.Create(rcImage.Width(), rcImage.Height(), 24);

	//the state 0 is not used
	Surface.GetCDC()->FillSolidRect(rcImage, GetSysColor(COLOR_WINDOW));
	Surface.DetachBitmap();
	ImageList_Add(m_StateImageList.GetSafeHandle(), Surface.GetHandle(), NULL);
	Surface.AttachBitmap();

	Surface.GetCDC()->FillSolidRect(rcImage, GetSysColor(COLOR_WINDOW));
	CDC* pDC = Surface.GetCDC();
	CThemeMgr::DrawThemeBackground(pDC, L"BUTTON", BP_CHECKBOX, CBS_UNCHECKEDNORMAL, rcBox, rcBox);
	Surface.DetachBitmap();
	ImageList_Add(m_StateImageList.GetSafeHandle(), Surface.GetHandle(), NULL);
	Surface.AttachBitmap();

	Surface.GetCDC()->FillSolidRect(rcImage, GetSysColor(COLOR_WINDOW));
	pDC = Surface.GetCDC();
	CThemeMgr::DrawThemeBackground(pDC, L"BUTTON", BP_CHECKBOX, CBS_CHECKEDNORMAL, rcBox, rcBox);
	Surface.DetachBitmap();
	ImageList_Add(m_StateImageList.GetSafeHandle(), Surface.GetHandle(), NULL);
	Surface.AttachBitmap();

	SetImageList(&m_StateImageList, TVSIL_STATE);
	return true;
}

bool CFilterTreeCtrl::CreateClassicStateImages()
{
	CRect rcImage(0, 0, 16, 16);
	CRect rcBox(1, 2, 14, 15);

	m_StateImageList.Create(16, 16, ILC_COLOR24, 2, 0);
	m_StateImageList.SetBkColor(GetSysColor(COLOR_WINDOW));

	CGDISurface Surface;
	Surface.Create(rcImage.Width(), rcImage.Height(), 24);

	//the state 0 is not used
	Surface.GetCDC()->FillSolidRect(rcImage, GetSysColor(COLOR_WINDOW));
	Surface.DetachBitmap();
	ImageList_Add(m_StateImageList.GetSafeHandle(), Surface.GetHandle(), NULL);
	Surface.AttachBitmap();

	Surface.GetCDC()->FillSolidRect(rcImage, GetSysColor(COLOR_WINDOW));
	DrawFrameControl(Surface.GetDC(), rcBox, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_FLAT);
	Surface.DetachBitmap();
	ImageList_Add(m_StateImageList.GetSafeHandle(), Surface.GetHandle(), NULL);
	Surface.AttachBitmap();

	Surface.GetCDC()->FillSolidRect(rcImage, GetSysColor(COLOR_WINDOW));
	DrawFrameControl(Surface.GetDC(), rcBox, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_FLAT | DFCS_CHECKED);
	Surface.DetachBitmap();
	ImageList_Add(m_StateImageList.GetSafeHandle(), Surface.GetHandle(), NULL);
	Surface.AttachBitmap();

	SetImageList(&m_StateImageList, TVSIL_STATE);
	return true;
}
