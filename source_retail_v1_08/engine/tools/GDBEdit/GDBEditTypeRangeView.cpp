// The value type Vector in the list. See GDBEditTypeRangeView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeRangeView.h"
#include "GDBEditTypeRange.h"
#include "GDBEditTypeRangeValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"
#include "ltstrutils.h"

CGDBEditTypeRangeView::CGDBEditTypeRangeView(CGDBEditTypeRange* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
	m_pValueDlg = NULL;
}

CGDBEditTypeRangeView::~CGDBEditTypeRangeView()
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

CWnd* CGDBEditTypeRangeView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeRangeView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeRangeView::GetExpandedHeight()
{
	int nHeight = GetCollapsedHeight();
#line 68
	LTASSERT(m_pParentType, "CGDBEditTypeRangeView::GetExpandedHeight");
	nHeight += m_pParentType->GetValueArray().GetValueList().size() * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

int CGDBEditTypeRangeView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeRangeView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
#line 102
	LTASSERT(m_pParentType, "CGDBEditTypeRangeView::DrawItem_Expanded");
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size(); ++i)
	{
		DrawValue(pDraw, pList, i, rcValue);
		rcValue.OffsetRect(0, 20);
	}
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		DrawAddLine(pDraw, rcValue, pList);
	::SelectObject(pDraw->hDC, hOldFont);
	return 0;
}

int CGDBEditTypeRangeView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	if (m_pParentType->IsValueSet(nItem))
	{
		CRect rcText(rc);
		rcText.DeflateRect(4, 2);
		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		LTVector2 vRange = GetRangeType()->GetRange(nItem);
		CRect rcPart(rcText);
		rcPart.left -= 5;
		rcPart.right = rcPart.left + 98;
		rcPart.OffsetRect(0, 1);
		bool bInteger = false;
		if (m_pParentType && GetRangeType()->GetRangeAttribData())
			bInteger = GetRangeType()->GetRangeAttribData()->m_bInteger;
		wchar_t szText[50];
		if (bInteger)
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"%d", (uint32)(uint64)vRange.x);
		else
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", vRange.x);
		::DrawText(pDraw->hDC, szText, -1, &rcPart, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(103, 0);
		::DrawText(pDraw->hDC, L"Lo", -1, &rcPart, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(9, 0);
		if (bInteger)
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"%d", (uint32)(uint64)vRange.y);
		else
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", vRange.y);
		::DrawText(pDraw->hDC, szText, -1, &rcPart, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(103, 0);
		::DrawText(pDraw->hDC, L"Hi", -1, &rcPart, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(9, 0);
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeRangeView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeRangeView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
	}
	if (nItem == -1)
		nItem = m_nSelected;
	m_nEditing = nItem;
	m_nEditChar = nChar;
	LTVector2 vRange;
	if (!m_pParentType->IsValueSet(m_nEditing))
	{
		CGDBEditTypeRange* pDefault = static_cast<CGDBEditTypeRange*>(m_pParentType->m_pDefault);
		vRange = pDefault->GetRange(0);
	}
	else
		vRange = GetRangeType()->GetRange(nItem);
#line 224
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	m_pValueDlg = new CGDBEditTypeRangeValueDlg(pList);
	m_pValueDlg->CreateValueDlg(this, vRange, pList);
	m_pValueDlg->SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	m_pValueDlg->UpdateWindow();
	m_pValueDlg->ShowWindow(SW_SHOW);
	return 0;
}

int CGDBEditTypeRangeView::EndEdit(CGDBEditListViewList* pList)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		if (m_nEditing == ITEM_ADD)
		{
			if (!m_pValueDlg->IsCancelled())
			{
				CGDBEditType* pType = m_pParentType;
				pType->AddValue(m_pValueDlg->GetText());
				m_nSelected = m_pParentType->GetValueArray().GetValueList().size() - 1;
				delete m_pValueDlg;
				m_pValueDlg = NULL;
				std::wstring sUndo;
				GetUndoText(sUndo, m_nSelected, ACTION_ADD);
				g_UndoMgr.AcceptGroup(sUndo.c_str());
				return RESULT_RESIZED;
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
	return RESULT_NONE;
}

void CGDBEditTypeRangeView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
