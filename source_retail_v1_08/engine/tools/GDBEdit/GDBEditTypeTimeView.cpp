// The value type Integer in the list. See GDBEditTypeTimeView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeTimeView.h"
#include "GDBEditTypeTime.h"
#include "GDBEditTypeTimeValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"
#include "ltstrutils.h"

CGDBEditTypeTimeView::CGDBEditTypeTimeView(CGDBEditTypeTime* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
	m_pValueDlg = NULL;
}

CGDBEditTypeTimeView::~CGDBEditTypeTimeView()
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

CWnd* CGDBEditTypeTimeView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeTimeView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeTimeView::GetExpandedHeight()
{
	int nHeight = GetCollapsedHeight();
#line 68
	LTASSERT(m_pParentType, "CGDBEditTypeTimeView::GetExpandedHeight");
	nHeight += m_pParentType->GetValueArray().GetValueList().size() * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

int CGDBEditTypeTimeView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeTimeView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
	LTASSERT(m_pParentType, "CGDBEditTypeTimeView::DrawItem_Expanded");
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

int CGDBEditTypeTimeView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	if (m_pParentType->IsValueSet(nItem))
	{
		CRect rcText(rc);
		rcText.DeflateRect(4, 2);
		int32 nTime = GetTimeType()->GetTime(nItem);
		int nHours = 0, nMinutes = 0, nSeconds = 0, nMillis = 0;
		GetTimeType()->SplitTime(nTime, nHours, nMinutes, nSeconds, nMillis);

		wchar_t szLong[200];
		LTSNPrintF(szLong, LTARRAYSIZE(szLong), L"%s %dh : %.2dm : %.2ds : %.3dms",
			nTime < 0 ? L"-" : L"", nHours, nMinutes, nSeconds, nMillis);
		wchar_t szMillis[50];
		LTSNPrintF(szMillis, LTARRAYSIZE(szMillis), L"%d ms", nTime);

		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		rcText.OffsetRect(0, 1);
		rcText.right = rcText.left + 108;
		::DrawText(pDraw->hDC, szMillis, -1, &rcText, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcText.OffsetRect(121, 0);
		rcText.right = rcText.left + 150;
		::DrawText(pDraw->hDC, szLong, -1, &rcText, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeTimeView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeTimeView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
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
	int32 nValue = GetTimeType()->GetTime(nItem);
	if (!m_pParentType->IsValueSet(m_nEditing))
		nValue = ((CGDBEditTypeTime*)m_pParentType->m_pDefault)->GetTime(0);
	else
		nValue = GetTimeType()->GetTime(nItem);
#line 209
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	m_pValueDlg = new CGDBEditTypeTimeValueDlg(pList);
	m_pValueDlg->CreateValueDlg(this, nValue, pList);
	m_pValueDlg->SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	m_pValueDlg->UpdateWindow();
	m_pValueDlg->ShowWindow(SW_SHOW);
	return 0;
}

int CGDBEditTypeTimeView::EndEdit(CGDBEditListViewList* pList)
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

void CGDBEditTypeTimeView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
