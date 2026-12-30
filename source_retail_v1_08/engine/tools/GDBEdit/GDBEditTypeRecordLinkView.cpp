#include "stdafx.h"
#include "GDBEditTypeRecordLinkView.h"
#include "GDBEditTypeRecordLink.h"
#include "GDBEdit.h"
#include "MainFrm.h"
#include "GDBEditListView.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"

CGDBEditTypeRecordLinkView::CGDBEditTypeRecordLinkView(CGDBEditTypeRecordLink* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType), m_SelectDlg(NULL)
{
	m_pList = pList;
	m_pValueDlg = NULL;
	m_SelectDlg.Create(this, pList);
}

CGDBEditTypeRecordLinkView::~CGDBEditTypeRecordLinkView()
{
	m_SelectDlg.DestroyWindow();
	if (m_pValueDlg)
	{
		m_pValueDlg->DestroyWindow();
		delete m_pValueDlg;
		m_pValueDlg = NULL;
	}
}

const wchar_t* CGDBEditTypeRecordLinkView::GetTypeText() const
{
	return m_pParentType->GetDisplayTypeName();
}

CWnd* CGDBEditTypeRecordLinkView::GetValueDlg() const
{
	return m_pValueDlg;
}

int CGDBEditTypeRecordLinkView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeRecordLinkView::GetExpandedHeight()
{
	int nHeight = GetCollapsedHeight();
#line 73
	LTASSERT(m_pParentType, "CGDBEditTypeRecordLinkView::GetExpandedHeight");
	nHeight += m_pParentType->GetValueArray().GetValueList().size() * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

int CGDBEditTypeRecordLinkView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeRecordLinkView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
#line 110
	LTASSERT(m_pParentType, "CGDBEditTypeRecordLinkView::DrawItem_Expanded");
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

int CGDBEditTypeRecordLinkView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	CRect rcText(rc);
	rcText.InflateRect(-4, -2);
	CGDBEditListView* pListView = (CGDBEditListView*)pList->GetParent();
	if ((pDraw->itemState & ODS_FOCUS) || pListView->IsEditing(this))
	{
		if (m_nSelected == ITEM_NONE || ((CGDBEditListView*)pList->GetParent())->IsEditing())
		{
			if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
				m_SelectDlg.ShowWindow(SW_HIDE);
		}
		else if (m_nSelected == nItem)
		{
			if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
			{
				m_SelectDlg.SetWindowPos(NULL, rc.right - 43, rc.top + 1, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
				m_SelectDlg.ShowWindow(SW_SHOW);
				m_SelectDlg.EnableOpen();
				CRect rcDialog;
				m_SelectDlg.GetWindowRect(&rcDialog);
				rcText.right -= rcDialog.Width();
			}
		}
		// the result is not used
		if (m_nSelected == nItem)
			pListView->GetParentFrame()->GetActiveView();
	}
	else
	{
		if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
			m_SelectDlg.ShowWindow(SW_HIDE);
	}
	if (m_pParentType->IsValueSet(nItem))
	{
		std::wstring sPath;
		GetLink()->GetRecordPath(nItem, sPath);
		int nSaved = BeginDrawValue(pDraw->hDC, nItem);
		const wchar_t* szPath = sPath.c_str();
		CRect rcDraw(rcText);
		::DrawText(pDraw->hDC, szPath, -1, &rcDraw, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
		EndDrawValue(pDraw->hDC, nSaved);
	}
	return 0;
}

int CGDBEditTypeRecordLinkView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	if (::IsWindow(m_SelectDlg.GetSafeHwnd()))
		m_SelectDlg.ShowWindow(SW_HIDE);
	return 0;
}

int CGDBEditTypeRecordLinkView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	m_SelectDlg.OnBrowse();
	return RESULT_DIALOG;
}

int CGDBEditTypeRecordLinkView::EndEdit(CGDBEditListViewList* pList)
{
	return RESULT_NONE;
}

void CGDBEditTypeRecordLinkView::SetSelectedRecord(CGDBEditRecord* pRecord)
{
#line 247
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	std::wstring sPath;
	if (!pRecord)
		sPath = L"<none>";
	else
		theApp.m_GDBEditMgr.GetVirtualRecordPath(pRecord, sPath);
	CGDBEditType* pType = m_pParentType;
	if (m_nSelected == ITEM_ADD)
	{
		pType->AddValue(sPath.c_str());
		m_nSelected = m_pParentType->GetValueArray().GetValueList().size() - 1;
		std::wstring sUndo;
		GetUndoText(sUndo, m_nSelected, ACTION_ADD);
		g_UndoMgr.AcceptGroup(sUndo.c_str());
	}
	else
	{
		pType->SetValue(m_nSelected, sPath.c_str());
		std::wstring sUndo;
		GetUndoText(sUndo, m_nSelected, ACTION_MODIFY);
		g_UndoMgr.AcceptGroup(sUndo.c_str());
	}
	int nItem = m_pList->m_nSelectedItem;
	m_pList->MeasureAttribute(nItem);
	m_pList->Invalidate(FALSE);
}

void CGDBEditTypeRecordLinkView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
