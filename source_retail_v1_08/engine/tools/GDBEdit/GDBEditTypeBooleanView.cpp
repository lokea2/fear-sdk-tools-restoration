// The value type Boolean in the list. See GDBEditTypeBooleanView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeBooleanView.h"
#include "GDBEditTypeBoolean.h"
#include "GDBEditTypeBooleanValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"

CGDBEditTypeBooleanView::CGDBEditTypeBooleanView(CGDBEditTypeBoolean* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
	m_pValueDlg = NULL;
}

CGDBEditTypeBooleanView::~CGDBEditTypeBooleanView()
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

CWnd* CGDBEditTypeBooleanView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeBooleanView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeBooleanView::GetExpandedHeight()
{
	int nHeight = GetCollapsedHeight();
#line 68
	LTASSERT(m_pParentType, "CGDBEditTypeBooleanView::GetExpandedHeight");
	nHeight += m_pParentType->GetValueArray().GetValueList().size() * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

int CGDBEditTypeBooleanView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeBooleanView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
	LTASSERT(m_pParentType, "CGDBEditTypeBooleanView::DrawItem_Expanded");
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

int CGDBEditTypeBooleanView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	if (m_pParentType->IsValueSet(nItem))
	{
		CRect rcText(rc);
		rcText.DeflateRect(4, 2);
		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		::DrawText(pDraw->hDC, m_pParentType->GetValue(nItem), -1, &rcText, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeBooleanView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeBooleanView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
	}
	if (nItem == -1)
		nItem = m_nSelected;
	m_nEditing = nItem;
	std::wstring sUnused;
	bool bValue;
	if (!m_pParentType->IsValueSet(m_nEditing))
		bValue = ((CGDBEditTypeBoolean*)m_pParentType->m_pDefault)->GetBool(0);
	else
		bValue = GetBooleanType()->GetBool(nItem);
#line 187
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	m_pValueDlg = new CGDBEditTypeBooleanValueDlg(pList);
	m_pValueDlg->CreateValueDlg(this, bValue, pList);
	m_pValueDlg->SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	m_pValueDlg->UpdateWindow();
	m_pValueDlg->ShowWindow(SW_SHOW);
	m_pValueDlg->m_Combo.ShowDropDown();
	return 0;
}

int CGDBEditTypeBooleanView::EndEdit(CGDBEditListViewList* pList)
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

void CGDBEditTypeBooleanView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
