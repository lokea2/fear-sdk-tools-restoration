// The value type Memo in the list. See GDBEditTypeMemoView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeMemoView.h"
#include "GDBEditTypeMemo.h"
#include "GDBEditTypeMemoValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"

CGDBEditTypeMemoView::CGDBEditTypeMemoView(CGDBEditTypeMemo* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
	m_pValueDlg = NULL;
}

CGDBEditTypeMemoView::~CGDBEditTypeMemoView()
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

CWnd* CGDBEditTypeMemoView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeMemoView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeMemoView::GetItemHeight(int iItem)
{
	if (iItem == ITEM_ADD)
		return 40;

	CRect rc;
	m_pList->GetClientRect(&rc);
	rc.DeflateRect(4, 2);
	rc.bottom = rc.top + 20;
	rc.left += 18;
	SkipItemNumber(rc);

	CDC* pDC = m_pList->GetDC();
	CFont* pOldFont = pDC->SelectObject(&g_GDIMgr.m_NormalFont);
	std::wstring sValue;
	GetMemoType()->GetValue(iItem, sValue);
	int nSaved = BeginDrawValue(pDC->GetSafeHdc(), iItem);
	::DrawText(pDC->GetSafeHdc(), sValue.c_str(), -1, &rc,
		DT_CALCRECT | DT_WORDBREAK | DT_EDITCONTROL | DT_NOFULLWIDTHCHARBREAK);
	EndDrawValue(pDC->GetSafeHdc(), nSaved);
	pDC->SelectObject(pOldFont);
	m_pList->ReleaseDC(pDC);

	int nHeight = rc.Height() + 2;
	int nRounded = (nHeight / 20) * 20;
	if (nRounded != nHeight)
		nRounded += 20;
	nRounded = max(nRounded, 40);
	return nRounded;
}

int CGDBEditTypeMemoView::GetExpandedHeight()
{
	uint32 nHeight = GetCollapsedHeight();
#line 68
	LTASSERT(m_pParentType, "CGDBEditTypeMemoView::GetExpandedHeight");
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size(); ++i)
		nHeight += GetItemHeight(i);
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 40;
	if (nHeight <= 40)
		nHeight = 40;
	return nHeight;
}

CRect CGDBEditTypeMemoView::GetSubItemRect(CRect rc, int iItem)
{
#line 86
	LTASSERT(iItem < (int32)m_pParentType->GetValueArray().GetValueList().size(), "CGDBEditTypeMemoView::GetSubItemRect");
	int nTop = GetCollapsedHeight();
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size() && i != (uint32)iItem; ++i)
		nTop += GetItemHeight(i);
	int nHeight = GetItemHeight(iItem);
	CRect rcItem(rc);
	rcItem.left += 18;
	rcItem.top += nTop;
	rcItem.bottom = rcItem.top + nHeight;
	return rcItem;
}

int CGDBEditTypeMemoView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeMemoView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	CGDBEditListViewHeader* pHeader = pList->m_pHeader;
	HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
	CRect rcTitle(pDraw->rcItem);
	rcTitle.bottom = rcTitle.top + GetCollapsedHeight();
	CRect rcHeader;
	pHeader->GetColumnRect(COLUMN_VALUE, rcHeader);
	CRect rcValue(rcTitle);
	rcValue.OffsetRect(0, GetCollapsedHeight());
	if (rcValue.left <= rcHeader.right)
		rcValue.left = rcHeader.right;
#line 177
	LTASSERT(m_pParentType, "CGDBEditTypeMemoView::DrawItem_Expanded");
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size(); ++i)
	{
		rcValue.bottom = rcValue.top + GetItemHeight(i);
		DrawValue(pDraw, pList, i, rcValue);
		rcValue.top = rcValue.bottom;
	}
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
	{
		rcValue.bottom = rcValue.top + GetItemHeight(ITEM_ADD);
		DrawAddLine(pDraw, rcValue, pList);
	}
	::SelectObject(pDraw->hDC, hOldFont);
	return 0;
}

int CGDBEditTypeMemoView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	if (m_pParentType->IsValueSet(nItem))
	{
		CRect rcText(rc);
		rcText.DeflateRect(4, 2);
		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		std::wstring sValue;
		GetMemoType()->GetValue(nItem, sValue);
		::DrawText(pDraw->hDC, sValue.c_str(), -1, &rcText, DT_WORDBREAK | DT_EDITCONTROL | DT_NOFULLWIDTHCHARBREAK);
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeMemoView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeMemoView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
	}
	if (nItem == -1)
		nItem = m_nSelected;
	m_nEditing = nItem;
	std::wstring sValue;
	if (!m_pParentType->IsValueSet(m_nEditing))
	{
		CGDBEditTypeMemo* pDefault = static_cast<CGDBEditTypeMemo*>(m_pParentType->m_pDefault);
		pDefault->GetValue(0, sValue);
	}
	else
		GetMemoType()->GetValue(nItem, sValue);
	CRect rcClient;
	pList->GetClientRect(&rcClient);
	LONG nTop = rc.top;
	if (nTop < 0)
		nTop = 0;
	LONG nBottom = rc.bottom;
	if (nBottom > rcClient.bottom)
		nBottom = rcClient.bottom;
#line 281
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	m_pValueDlg = new CGDBEditTypeMemoValueDlg(pList);
	m_pValueDlg->CreateValueDlg(this, sValue.c_str(), pList);
	m_pValueDlg->SetWindowPos(NULL, rc.left, nTop, rc.Width(), nBottom - nTop, SWP_NOZORDER);
	m_pValueDlg->UpdateWindow();
	m_pValueDlg->ShowWindow(SW_SHOW);
	return 0;
}

int CGDBEditTypeMemoView::EndEdit(CGDBEditListViewList* pList)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		if (m_nEditing == ITEM_ADD)
		{
			if (m_pValueDlg->HasText())
			{
				CGDBEditType* pType = m_pParentType;
				pType->AddValue(m_pValueDlg->GetText());
				m_nSelected = m_pParentType->GetValueArray().GetValueList().size() - 1;
				std::wstring sUndo;
				GetUndoText(sUndo, m_nSelected, ACTION_ADD);
				g_UndoMgr.AcceptGroup(sUndo.c_str());
			}
			else
				g_UndoMgr.CancelGroup();
		}
		else if (!m_pValueDlg->IsCancelled())
		{
			CGDBEditType* pType = m_pParentType;
			pType->SetValue(m_nEditing, m_pValueDlg->GetText());
			std::wstring sUndo;
			GetUndoText(sUndo, m_nEditing, ACTION_MODIFY);
			g_UndoMgr.AcceptGroup(sUndo.c_str());
		}
		else
			g_UndoMgr.CancelGroup();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
	else
		g_UndoMgr.CancelGroup();
	return RESULT_RESIZED;
}

void CGDBEditTypeMemoView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
