// The value type File in the list. See GDBEditTypeFileView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFileView.h"
#include "GDBEditTypeFile.h"
#include "GDBEditTypeFileValueDlg.h"
#include "GDBEditListViewList.h"
#include "GDBEditListView.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"

CGDBEditTypeFileView::CGDBEditTypeFileView(CGDBEditTypeFile* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType), m_SelectDlg(NULL)
{
	m_pList = pList;
	m_pValueDlg = NULL;
	m_SelectDlg.Create(this, pList);
}

CGDBEditTypeFileView::~CGDBEditTypeFileView()
{
	m_SelectDlg.DestroyWindow();
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

CWnd* CGDBEditTypeFileView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeFileView::GetExpandedHeight()
{
	int nHeight = GetCollapsedHeight();
#line 72
	LTASSERT(m_pParentType, "CGDBEditTypeFileView::GetExpandedHeight");
	nHeight += m_pParentType->GetValueArray().GetValueList().size() * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

int CGDBEditTypeFileView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
#line 109
	LTASSERT(m_pParentType, "CGDBEditTypeFileView::DrawItem_Expanded");
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size(); ++i)
	{
		DrawValue(pDraw, pList, i, rcValue);
		rcValue.OffsetRect(0, 20);
	}
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
	{
		DrawAddLine(pDraw, rcValue, pList);
		if (m_nSelected == ITEM_ADD)
		{
			if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
				m_SelectDlg.ShowWindow(SW_HIDE);
		}
	}
	::SelectObject(pDraw->hDC, hOldFont);
	return 0;
}

int CGDBEditTypeFileView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	CRect rcText(rc);
	rcText.InflateRect(-4, -2);
	CGDBEditListView* pView = static_cast<CGDBEditListView*>(pList->GetParent());
	if ((pDraw->itemState & ODS_FOCUS) || pView->IsEditing(this))
	{
		if (m_nSelected == ITEM_NONE || static_cast<CGDBEditListView*>(pList->GetParent())->IsEditing())
		{
			if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
				m_SelectDlg.ShowWindow(SW_HIDE);
		}
		else if (m_nSelected == nItem)
		{
			if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
			{
				m_SelectDlg.SetWindowPos(NULL, rc.right - 23, rc.top + 1, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
				m_SelectDlg.ShowWindow(SW_SHOW);
				CRect rcDlg;
				m_SelectDlg.GetWindowRect(rcDlg);
				rcText.right -= rcDlg.Width();
			}
		}
		if (m_nSelected == nItem)
			pView->GetParentFrame()->GetActiveView();	// the result is not used
	}
	else
	{
		if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
			m_SelectDlg.ShowWindow(SW_HIDE);
	}
	if (m_pParentType->IsValueSet(nItem))
	{
		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		::DrawText(pDraw->hDC, m_pParentType->GetValue(nItem), -1, rcText, DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeFileView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
		m_SelectDlg.ShowWindow(SW_HIDE);
	return 0;
}

// Ctrl+Enter opens the file
int CGDBEditTypeFileView::OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList)
{
	if (nChar == VK_RETURN && ::IsWindow(m_SelectDlg.GetSafeHwnd()) && ::IsWindowVisible(m_SelectDlg.GetSafeHwnd()))
	{
		if (::GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			GetFileType()->ExecuteValue(m_nSelected);
			return RESULT_EDITING;
		}
	}
	return RESULT_NONE;
}

int CGDBEditTypeFileView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
	}
	if (nItem == -1)
		nItem = m_nSelected;
	m_nEditing = nItem;
	std::wstring sValue(GetFileType()->GetFile(nItem));
	if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
		m_SelectDlg.ShowWindow(SW_HIDE);
#line 237
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	m_pValueDlg = new CGDBEditTypeFileValueDlg(pList);
	m_pValueDlg->CreateValueDlg(this, sValue.c_str(), pList);
	m_pValueDlg->SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	m_pValueDlg->UpdateWindow();
	m_pValueDlg->ShowWindow(SW_SHOW);
	return 0;
}

int CGDBEditTypeFileView::EndEdit(CGDBEditListViewList* pList)
{
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
			m_SelectDlg.ShowWindow(SW_SHOW);
		if (m_nEditing == ITEM_ADD)
		{
			if (!m_pValueDlg->m_sText.empty())
			{
				CGDBEditType* pType = m_pParentType;
				pType->AddValue(m_pValueDlg->m_sText.c_str());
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
		else
		{
			CGDBEditType* pType = m_pParentType;
			pType->SetValue(m_nEditing, m_pValueDlg->m_sText.c_str());
			std::wstring sUndo;
			GetUndoText(sUndo, m_nEditing, ACTION_MODIFY);
			g_UndoMgr.AcceptGroup(sUndo.c_str());
		}
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
	else
		g_UndoMgr.CancelGroup();
	return RESULT_NONE;
}

int CGDBEditTypeFileView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

void CGDBEditTypeFileView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}

int CGDBEditTypeFileView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}
