// The value type Vector in the list. See GDBEditTypeVectorView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeVectorView.h"
#include "GDBEditTypeVector.h"
#include "GDBEditTypeVectorValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"
#include "ltstrutils.h"

CGDBEditTypeVectorView::CGDBEditTypeVectorView(CGDBEditTypeVector* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
	m_pValueDlg = NULL;
}

CGDBEditTypeVectorView::~CGDBEditTypeVectorView()
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

CWnd* CGDBEditTypeVectorView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeVectorView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeVectorView::GetExpandedHeight()
{
	int nHeight = GetCollapsedHeight();
#line 68
	LTASSERT(m_pParentType, "CGDBEditTypeVectorView::GetExpandedHeight");
	nHeight += m_pParentType->GetValueArray().GetValueList().size() * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

int CGDBEditTypeVectorView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeVectorView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
	LTASSERT(m_pParentType, "CGDBEditTypeVectorView::DrawItem_Expanded");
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

int CGDBEditTypeVectorView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	if (m_pParentType->IsValueSet(nItem))
	{
		CRect rcText(rc);
		rcText.DeflateRect(4, 2);
		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		LTVector4 vValue = GetVectorType()->GetVector(nItem);
		CGDBEditTypeVector::EVectorKind eKind = GetVectorType()->m_eVectorKind;
		CRect rcPart(rcText);
		rcPart.left -= 5;
		rcPart.right = rcPart.left + 98;
		rcPart.OffsetRect(0, 1);
		wchar_t szText[50];
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", vValue.x);
		::DrawText(pDraw->hDC, szText, -1, &rcPart, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(103, 0);
		::DrawText(pDraw->hDC, L"x", -1, &rcPart, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(9, 0);
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", vValue.y);
		::DrawText(pDraw->hDC, szText, -1, &rcPart, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(103, 0);
		::DrawText(pDraw->hDC, L"y", -1, &rcPart, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		rcPart.OffsetRect(9, 0);
		if (eKind == CGDBEditTypeVector::VECTOR_3 || eKind == CGDBEditTypeVector::VECTOR_4)
		{
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", vValue.z);
			::DrawText(pDraw->hDC, szText, -1, &rcPart, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
			rcPart.OffsetRect(103, 0);
			::DrawText(pDraw->hDC, L"z", -1, &rcPart, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
			rcPart.OffsetRect(9, 0);
			if (eKind == CGDBEditTypeVector::VECTOR_4)
			{
				LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", vValue.w);
				::DrawText(pDraw->hDC, szText, -1, &rcPart, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				rcPart.OffsetRect(103, 0);
				::DrawText(pDraw->hDC, L"w", -1, &rcPart, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				rcPart.OffsetRect(9, 0);
			}
		}
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeVectorView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeVectorView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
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
	LTVector4 vValue;
	if (!m_pParentType->IsValueSet(m_nEditing))
	{
		CGDBEditTypeVector* pDefault = static_cast<CGDBEditTypeVector*>(m_pParentType->m_pDefault);
		vValue = pDefault->GetVector(0);
	}
	else
		vValue = GetVectorType()->GetVector(nItem);
#line 236
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	m_pValueDlg = new CGDBEditTypeVectorValueDlg(pList);
	m_pValueDlg->CreateValueDlg(this, vValue, pList);
	m_pValueDlg->SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	m_pValueDlg->UpdateWindow();
	m_pValueDlg->ShowWindow(SW_SHOW);
	return 0;
}

int CGDBEditTypeVectorView::EndEdit(CGDBEditListViewList* pList)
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

void CGDBEditTypeVectorView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
