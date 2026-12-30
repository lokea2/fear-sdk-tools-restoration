// How an attribute is shown and edited in the list. See GDBEditTypeView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeView.h"
#include "GDBEditType.h"
#include "GDBEditRecord.h"
#include "GDBEditMgr.h"
#include "GDBEditGDIMgr.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditListView.h"
#include "GDBEditSourceControl.h"
#include "GDBEdit.h"
#include "ltstrutils.h"

IGDBEditTypeView::IGDBEditTypeView(CGDBEditType* pParentType)
	: m_pParentType(pParentType)
{
	m_dwFlags = 0;
	m_nSelected = ITEM_NONE;
	if (m_pParentType)
		m_pParentType->AddRef();
	if (theApp.m_dwFlags & OPTION_EXPAND_VIEWS)
		m_dwFlags |= FLAG_EXPANDED;
}

IGDBEditTypeView::~IGDBEditTypeView()
{
	if (m_pParentType)
	{
		m_pParentType->Release();
		m_pParentType = NULL;
	}
}

int IGDBEditTypeView::GetCollapsedHeight()
{
	return 20;
}

int IGDBEditTypeView::OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList)
{
	return 0;
}

int IGDBEditTypeView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	if (m_dwFlags & FLAG_EXPANDED)
		pMeasure->itemHeight = GetExpandedHeight();
	else
		pMeasure->itemHeight = GetCollapsedHeight();
	return 0;
}

bool IGDBEditTypeView::SetPlaceHolder(bool bSet)
{
	bool bOK = true;
	if ((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && bSet != m_pParentType->IsPlaceHolder() && m_pParentType->m_pParentRecord->IsUnderSourceControl())
		bOK = m_pParentType->m_pParentRecord->CheckOut();
	if (bOK)
		bOK = m_pParentType->SetPlaceHolder(bSet);
	return bOK;
}

bool IGDBEditTypeView::SetTodo(bool bSet)
{
	bool bOK = true;
	if ((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && bSet != m_pParentType->IsTodo() && m_pParentType->m_pParentRecord->IsUnderSourceControl())
		bOK = m_pParentType->m_pParentRecord->CheckOut();
	if (bOK)
		bOK = m_pParentType->SetTodo(bSet);
	return bOK;
}

bool IGDBEditTypeView::SetOverride(bool bSet)
{
	bool bOK = true;
	if ((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && bSet != m_pParentType->IsOverride() && m_pParentType->m_pParentRecord->IsUnderSourceControl())
		bOK = m_pParentType->m_pParentRecord->CheckOut();
	if (bOK)
		bOK = m_pParentType->SetOverride(bSet);
	return bOK;
}

bool IGDBEditTypeView::SetInherited(bool bSet)
{
	bool bOK = true;
	if ((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && bSet != m_pParentType->IsInherited() && m_pParentType->m_pParentRecord->IsUnderSourceControl())
		bOK = m_pParentType->m_pParentRecord->CheckOut();
	if (bOK)
	{
		theApp.m_GDBEditMgr.MarkAttributeAsModified(m_pParentType);
		m_pParentType->SetInherited(bSet, false);
		bOK = m_pList->OnViewResult(RESULT_RESIZED, this);
	}
	return bOK;
}

void IGDBEditTypeView::AdjustEditRect(CRect& rc)
{
	rc = GetSubItemRect(rc, GetSelected());
	if (GetSelected() == 0)
		rc.top -= GetCollapsedHeight();
}

int IGDBEditTypeView::BeginDrawValue(HDC hDC, uint32 nValue)
{
#line 1147
	LTASSERT(m_pParentType, "IGDBEditTypeView::BeginDrawValue");
	int nSaved = ::SaveDC(hDC);
	if (!m_pParentType->IsDefaultValue(nValue))
		::SelectObject(hDC, g_GDIMgr.GetBoldFont());
	if (m_pParentType->IsReadOnly())
		::SetTextColor(hDC, ::GetSysColor(COLOR_GRAYTEXT));
	return nSaved;
}

int IGDBEditTypeView::GetExpandedHeight()
{
	int nHeight = (m_pParentType->GetValueArray().GetValueList().size() + 1) * 20;
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

void IGDBEditTypeView::DrawAddLine(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList)
{
	DrawItemNumber(pDraw, pList, ITEM_NONE, rc);
	DrawItemBackground(pDraw, pList, ITEM_NONE, rc);
}

bool IGDBEditTypeView::DrawItemNumber(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect& rc)
{
	CGDBEditListView* pListView = (CGDBEditListView*)pList->GetParent();
	if ((pDraw->itemState & 0x10) || pListView->IsEditing(this))
	{
		if (m_nSelected == nItem)
			pListView->GetParentFrame()->GetActiveView();
	}
	CRect rcNumber(rc);
	rcNumber.right = rcNumber.left + 22;
	++rcNumber.left;
	++rcNumber.top;
	::FillRect(pDraw->hDC, &rcNumber, g_GDIMgr.GetBrush(5));
	wchar_t szNumber[30];
	if (nItem == ITEM_NONE)
		LTStrCpy(szNumber, L"+", LTARRAYSIZE(szNumber));
	else
		LTSNPrintF(szNumber, LTARRAYSIZE(szNumber), L"%d", nItem + 1);
	if (m_pParentType->IsReadOnly())
		::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_GRAYTEXT));
	::DrawText(pDraw->hDC, szNumber, -1, &rcNumber, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	if (m_pParentType->IsReadOnly())
		::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_BTNTEXT));
	SkipItemNumber(rc);
	return true;
}

void IGDBEditTypeView::SetLocked(bool bLock, bool bAsk)
{
	if ((theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && bLock != m_pParentType->m_bLocked && m_pParentType->m_pParentRecord->IsUnderSourceControl() && !m_pParentType->m_pParentRecord->CheckOut())
		return;
	if (!bLock)
	{
		if (!bAsk)
			m_pParentType->SetLockUser(NULL);
		else
		{
			std::wstring sText(L"This attribute has been locked by the following user.\n\nAttribute: \t");
			sText += m_pParentType->GetName();
			sText += L"\nLock User:\t";
			sText += m_pParentType->GetLockUser();
			sText += L"\n\nAre you sure you want to unlock this attribute?";
			if (theApp.m_bSilent || GetList()->MessageBox(sText.c_str(), L"Confirm Unlock", MB_YESNO | MB_ICONQUESTION) == IDYES)
				m_pParentType->SetLockUser(NULL);
		}
	}
	else if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
	{
		std::wstring sUser;
		theApp.m_GDBEditMgr.GetSourceControl().GetUserName(sUser);
		m_pParentType->SetLockUser(sUser.c_str());
	}
	else
	{
		wchar_t szUser[300];
		DWORD nSize = LTARRAYSIZE(szUser) - 1;
		::GetUserName(szUser, &nSize);
		m_pParentType->SetLockUser(szUser);
	}
}

bool IGDBEditTypeView::OnClickColumn(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	if (m_nSelected != ITEM_NONE)
		return false;
	CGDBEditListViewHeader* pHeader = pList->m_pHeader;
	CRect rcLocked;
	pHeader->GetColumnRect(COLUMN_LOCKED, rcLocked);
	rcLocked.top = rc.top;
	rcLocked.bottom = rc.top + GetCollapsedHeight();
	CRect rcUser;
	pHeader->GetColumnRect(COLUMN_LOCKUSER, rcUser);
	rcUser.top = rc.top;
	rcUser.bottom = rc.top + GetCollapsedHeight();
	if (rcLocked.PtInRect(pt))
	{
		bool bLocked = m_pParentType->IsLocked();
		SetLocked(!bLocked, (::GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0x8000);
		m_pParentType->m_pParentRecord->SetModified(true);
		return true;
	}
	if (m_pParentType->m_bLocked)
		return false;
	pHeader->GetColumnRect(COLUMN_INHERITED, rcLocked);
	rcLocked.top = rc.top;
	rcLocked.bottom = rc.top + GetCollapsedHeight();
	if (rcLocked.PtInRect(pt))
	{
		if (m_pParentType->m_pParentRecord->m_pParentRecord)
		{
			SetInherited(!m_pParentType->IsInherited());
			m_pParentType->m_pParentRecord->SetModified(true);
		}
		return true;
	}
	pHeader->GetColumnRect(COLUMN_OVERRIDE, rcLocked);
	rcLocked.top = rc.top;
	rcLocked.bottom = rc.top + GetCollapsedHeight();
	if (rcLocked.PtInRect(pt))
	{
		SetOverride(!m_pParentType->IsOverride());
		m_pParentType->m_pParentRecord->SetModified(true);
		return true;
	}
	if (m_pParentType->IsInherited())
		return false;
	pHeader->GetColumnRect(COLUMN_TODO, rcLocked);
	rcLocked.top = rc.top;
	rcLocked.bottom = rc.top + GetCollapsedHeight();
	if (rcLocked.PtInRect(pt))
	{
		SetTodo(!m_pParentType->IsTodo());
		m_pParentType->m_pParentRecord->SetModified(true);
		return true;
	}
	pHeader->GetColumnRect(COLUMN_PLACEHOLDER, rcLocked);
	rcLocked.top = rc.top;
	rcLocked.bottom = rc.top + GetCollapsedHeight();
	if (rcLocked.PtInRect(pt))
	{
		SetPlaceHolder(!m_pParentType->IsPlaceHolder());
		m_pParentType->m_pParentRecord->SetModified(true);
		return true;
	}
	return false;
}

int IGDBEditTypeView::OnClick(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	pList->EndEdit(false, true);
	CRect rcIcon(g_GDIMgr.m_IconRect);
	rcIcon.OffsetRect(rc.left, rc.top);
	if (rcIcon.PtInRect(pt))
	{
		if (m_dwFlags & FLAG_EXPANDED)
		{
			m_dwFlags &= ~FLAG_EXPANDED;
			SetSelected(ITEM_NONE);
		}
		else
			m_dwFlags |= FLAG_EXPANDED;
		return RESULT_RESIZED;
	}
	if (OnClickColumn(pt, rc, pList))
		return RESULT_REDRAW;
	return RESULT_NONE;
}

int IGDBEditTypeView::OnLButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	int nResult = OnClick(pt, rc, pList);
	if (nResult != RESULT_NONE)
		return nResult;
	if (m_dwFlags & FLAG_EXPANDED)
	{
		int nItem = HitTest(pt, rc);
		if (nItem == m_nSelected && (nItem >= 0 || nItem == ITEM_ADD))
		{
			m_ptClick = pt;
			pList->BeginEdit(0);
			return RESULT_EDITING;
		}
		m_nSelected = nItem;
		m_pList->Invalidate();
	}
	return RESULT_NONE;
}

int IGDBEditTypeView::OnRButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	pList->EndEdit(false, true);
	if (m_dwFlags & FLAG_EXPANDED)
	{
		m_nSelected = HitTest(pt, rc);
		m_pList->InvalidateRect(&rc);
	}
	return RESULT_NONE;
}

int IGDBEditTypeView::OnLButtonDblClk(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	pList->EndEdit(false, true);
	if (OnClickColumn(pt, rc, pList))
		return RESULT_REDRAW;
	CRect rcIcon(g_GDIMgr.m_IconRect);
	rcIcon.OffsetRect(rc.left, rc.top);
	CRect rcTitle(rc);
	rcTitle.bottom = rcTitle.top + GetCollapsedHeight();
	if (rcIcon.PtInRect(pt) || rcTitle.PtInRect(pt))
	{
		if (m_dwFlags & FLAG_EXPANDED)
		{
			m_dwFlags &= ~FLAG_EXPANDED;
			SetSelected(ITEM_NONE);
		}
		else
			m_dwFlags |= FLAG_EXPANDED;
		return RESULT_RESIZED;
	}
	if (m_dwFlags & FLAG_EXPANDED)
	{
		int nItem = HitTest(pt, rc);
		m_nSelected = nItem;
		if (nItem >= 0 || nItem == ITEM_ADD)
		{
			m_ptClick = pt;
			pList->BeginEdit(0);
			return RESULT_EDITING;
		}
		m_nSelected = nItem;	// stored twice in the original
	}
	return RESULT_NONE;
}

int IGDBEditTypeView::HitTest(CPoint pt, CRect rc)
{
	CRect rcItem(rc);
	rcItem.bottom = rcItem.top + GetCollapsedHeight();
	if (rcItem.PtInRect(pt))
		return ITEM_NONE;
	CRect rcNumber(rc);
	rcNumber.right = rcNumber.left + 18;
	if (rcNumber.PtInRect(pt))
		return ITEM_NONE;
	CRect rcValue(rc);
	rcValue.left += rcNumber.Width();
	CRect rcGap(rcValue);
	rcGap.right = rcGap.left;
	rcGap.left = rcValue.left;
	if (rcGap.PtInRect(pt))
		return ITEM_NONE;
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size(); ++i)
	{
		rcItem = GetSubItemRect(rc, i);
		if (rcItem.PtInRect(pt))
			return i;
	}
	return ITEM_ADD;
}

CRect IGDBEditTypeView::GetSubItemRect(CRect rc, int nItem)
{
	if (nItem < 0 && nItem != ITEM_ADD)
		return CRect(0, 0, 0, 0);
	CRect rcItem(rc);
	rcItem.top += GetCollapsedHeight();
	uint32 dwItems = m_pParentType->GetValueArray().GetValueList().size();
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		++dwItems;
#line 1020
	LTASSERT(dwItems, "IGDBEditTypeView::GetSubItemRect");
	uint32 nHeight = (GetExpandedHeight() - GetCollapsedHeight()) / dwItems;
	rcItem.bottom = rcItem.top + nHeight;
	rcItem.left += 18;
	if (nItem == ITEM_ADD)
		rcItem.OffsetRect(0, m_pParentType->GetValueArray().GetValueList().size() * nHeight);
	else
		rcItem.OffsetRect(0, nItem * nHeight);
	return rcItem;
}

bool IGDBEditTypeView::SelectNext()
{
	if (m_pParentType)
	{
		int nValues = m_pParentType->GetValueArray().GetValueList().size();
		if (m_nSelected != ITEM_ADD)
		{
			++m_nSelected;
			if (m_nSelected < nValues)
				return true;
			if (m_pParentType->m_pAttribData->m_nNumValues == -1)
			{
				m_nSelected = ITEM_ADD;
				return true;
			}
			m_nSelected = nValues - 1;
		}
	}
	return false;
}

bool IGDBEditTypeView::SelectPrev()
{
	if (m_pParentType)
	{
		int nValues = m_pParentType->GetValueArray().GetValueList().size();
		if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		{
			if (m_nSelected == ITEM_NONE || m_nSelected >= nValues)
			{
				m_nSelected = ITEM_ADD;
				return false;
			}
		}
		if (m_nSelected == ITEM_ADD)
		{
			m_nSelected = LTMAX(nValues - 1, 0);
			return true;
		}
		--m_nSelected;
		if (m_nSelected >= 0)
			return true;
		m_nSelected = 0;
	}
	return false;
}

void IGDBEditTypeView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	if (nMsg == 4)
	{
		m_pList->MeasureAttribute(this);
		m_pList->Invalidate();
	}
}

void IGDBEditTypeView::GetUndoText(std::wstring& sText, uint32 nValue, int nAction)
{
	const wchar_t* aActions[] = { L"Add", L"Modify", L"Delete" };
	wchar_t szText[40];
	wchar_t szMore[] = L"...\"";
	LTSNPrintF(szText, 35, L"[%s]\t%s \"%s\"", GetParentType()->GetName(), aActions[nAction], GetParentType()->GetValue(nValue));
	if (wcslen(szText) == 34)
		LTStrCat(szText, szMore, LTARRAYSIZE(szText));
	sText = szText;
}

void IGDBEditTypeView::DrawItemBackground(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	CRect rcFill(rc);
	rcFill.DeflateRect(1, 0);
	++rcFill.top;
	CGDBEditListView* pListView = (CGDBEditListView*)pList->GetParent();
	int nBrush = 0;
	if ((pDraw->itemState & 0x10) || pListView->IsEditing(this))
	{
		if (m_nSelected == nItem)
			nBrush = pListView->GetParentFrame()->GetActiveView() == pListView ? 4 : 7;
		else
			nBrush = 3;
	}
	::FillRect(pDraw->hDC, &rcFill, g_GDIMgr.GetBrush(nBrush));
	if (pList->m_pHeader && nBrush == 3)
	{
		int nColumn = pList->m_nSelectedColumn;
		if (pList->m_pHeader->GetColumnRect(nColumn, rc) != -1)
		{
			rc.top = rcFill.top;
			if (rc.left < rcFill.left)
				rc.left = rcFill.left;
			rc.bottom = rcFill.bottom;
			::FillRect(pDraw->hDC, &rc, g_GDIMgr.GetBrush(9));
		}
	}
}

bool IGDBEditTypeView::IsFirstBuild()
{
	if (!(theApp.m_dwFlags & OPTION_ALL_BUILDS))
		return true;
	int nAttrib = m_pParentType->m_pParentRecord->FindAttribute(m_pParentType);
	if (nAttrib == -1)
		return false;
	if (nAttrib == 0)
		return true;
	CGDBEditAttrib* pPrev = m_pParentType->m_pParentRecord->m_aAttributes[nAttrib - 1];
	if (!pPrev)
		return false;
	if (LTStrIEquals(pPrev->GetName(), m_pParentType->GetName()))
		return false;
	return true;
}

bool IGDBEditTypeView::IsLastBuild()
{
	if (!(theApp.m_dwFlags & OPTION_ALL_BUILDS))
		return true;
	int nAttrib = m_pParentType->m_pParentRecord->FindAttribute(m_pParentType);
	if (nAttrib == -1)
		return false;
	if (nAttrib >= (int)m_pParentType->m_pParentRecord->m_aAttributes.size() - 1)
		return true;
	CGDBEditAttrib* pNext = m_pParentType->m_pParentRecord->m_aAttributes[nAttrib + 1];
	if (!pNext)
		return false;
	if (LTStrIEquals(pNext->GetName(), m_pParentType->GetName()))
		return false;
	return true;
}

// 0: in use, 1: replaced by a newer build, 2: deleted in the newer build
int IGDBEditTypeView::GetDeleteState()
{
	CGDBEditType* pType = m_pParentType;
	CGDBEditAttrib* pParent = pType->m_pParentAttrib;
	if (pParent)
		return pParent->IsChildDeferred(pType);
	int nAttrib = m_pParentType->m_pParentRecord->FindAttribute(m_pParentType);
	if (nAttrib == -1 || nAttrib == 0)
		return 0;
	CGDBEditAttrib* pPrev = pType->m_pParentRecord->m_aAttributes[nAttrib - 1];
	if (!pPrev)
		return 0;
	if (LTStrIEquals(pPrev->GetName(), m_pParentType->GetName()))
	{
		if (pPrev->m_pAttribData->IsDeferred())
			return 2;
		return 1;
	}
	return 0;
}

void IGDBEditTypeView::DrawColumns(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList)
{
	CGDBEditListViewHeader* pHeader = pList->m_pHeader;
	::SetBkMode(pDraw->hDC, TRANSPARENT);
	HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, g_GDIMgr.GetWindowPen());
	CGDBEditListView* pListView = (CGDBEditListView*)pList->GetParent();
	int nBrush = 5;
	if ((pDraw->itemState & 0x10) || pListView->IsEditing(this))
		nBrush = 1;
	if (m_pParentType->m_bLocked || m_pParentType->IsInherited())
		::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_GRAYTEXT));
	if (!(pDraw->m_dwFlags & SDrawItem::FLAG_NO_ICON))
		rc.left += 18;
	else
		rc.left += 1;
	++rc.top;
	::FillRect(pDraw->hDC, &rc, g_GDIMgr.GetBrush(nBrush));
	for (uint32 i = 0; i < pHeader->GetNumColumns(); ++i)
	{
		CRect rcHeader;
		pHeader->GetColumnRect(i, rcHeader);
		CRect rcColumn(rc);
		if (rcHeader.left > rc.left)
			rcColumn.left = rcHeader.left;
		rcColumn.right = rcHeader.right;
		if (i)
		{
			::MoveToEx(pDraw->hDC, rcColumn.right, rcColumn.top, NULL);
			::LineTo(pDraw->hDC, rcColumn.right, rcColumn.bottom);
		}
		switch (i)
		{
		case COLUMN_NAME:
			{
				rcColumn.left += 4;
				HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetBoldFont());
				::DrawText(pDraw->hDC, m_pParentType->GetName(), -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				::SelectObject(pDraw->hDC, hOldFont);
			}
			break;
		case COLUMN_TYPE:
			{
				rcColumn.left += 4;
				HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
				::DrawText(pDraw->hDC, GetTypeText(), -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				::SelectObject(pDraw->hDC, hOldFont);
			}
			break;
		case COLUMN_BUILD:
			if (theApp.m_dwFlags & OPTION_ALL_BUILDS)
			{
				int nFirst = 0;
				int nLast = 0;
				wchar_t szBuilds[60];
				rcColumn.left += 4;
				rcColumn.right -= 4;
				m_pParentType->GetBuildRange(nFirst, nLast);
				HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
				COLORREF crOld = ::GetTextColor(pDraw->hDC);
				::SetTextColor(pDraw->hDC, RGB(128, 0, 0));
				if (nLast > 0)
				{
					if (m_pParentType->m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_DEFERRED)
					{
						::DrawText(pDraw->hDC, L"Delete", -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
						LTSNPrintF(szBuilds, LTARRAYSIZE(szBuilds), L"%3d - %3d", nFirst, nLast);
					}
					else
					{
						::DrawText(pDraw->hDC, L"Depre.", -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
						LTSNPrintF(szBuilds, LTARRAYSIZE(szBuilds), L"%3d - %3d", nFirst, nLast);
					}
				}
				else
				{
					if (m_pParentType->m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_DEFERRED)
					{
						::DrawText(pDraw->hDC, L"Delete", -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
						LTSNPrintF(szBuilds, LTARRAYSIZE(szBuilds), L"%3d +", nFirst);
					}
					else
					{
						::DrawText(pDraw->hDC, L"", -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
						LTSNPrintF(szBuilds, LTARRAYSIZE(szBuilds), L"%3d +", nFirst);
					}
				}
				::SetTextColor(pDraw->hDC, crOld);
				::DrawText(pDraw->hDC, szBuilds, -1, &rcColumn, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				::SelectObject(pDraw->hDC, hOldFont);
			}
			else
			{
				const wchar_t* aStates[] = { L"", L"Deprecated", L"To Be Deleted" };
				HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetBoldFont());
				COLORREF crOld = ::GetTextColor(pDraw->hDC);
				::SetTextColor(pDraw->hDC, RGB(128, 0, 0));
				::DrawText(pDraw->hDC, aStates[GetDeleteState()], -1, &rcColumn, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				::SetTextColor(pDraw->hDC, crOld);
				::SelectObject(pDraw->hDC, hOldFont);
			}
			break;
		case COLUMN_LOCKUSER:
			if (m_pParentType->m_bLocked)
			{
				rcColumn.left += 4;
				HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
				::DrawText(pDraw->hDC, m_pParentType->GetLockUser(), -1, &rcColumn, DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS);
				::SelectObject(pDraw->hDC, hOldFont);
			}
			break;
		case COLUMN_LOCKED:
			if (m_pParentType->m_bLocked)
				ImageList_Draw(g_GDIMgr.GetListImages().GetSafeHandle(), 3, pDraw->hDC, rcColumn.left + (rcColumn.Width() - 16) / 2, rcColumn.top + (rcColumn.Height() - 16) / 2, ILD_NORMAL);
			break;
		case COLUMN_TODO:
			if (m_pParentType->IsTodo())
				ImageList_Draw(g_GDIMgr.GetListImages().GetSafeHandle(), 4, pDraw->hDC, rcColumn.left + (rcColumn.Width() - 16) / 2, rcColumn.top + (rcColumn.Height() - 16) / 2, ILD_NORMAL);
			break;
		case COLUMN_OVERRIDE:
			if (m_pParentType->IsOverride())
				ImageList_Draw(g_GDIMgr.GetListImages().GetSafeHandle(), 4, pDraw->hDC, rcColumn.left + (rcColumn.Width() - 16) / 2, rcColumn.top + (rcColumn.Height() - 16) / 2, ILD_NORMAL);
			break;
		case COLUMN_INHERITED:
			if (m_pParentType->IsInherited())
				ImageList_Draw(g_GDIMgr.GetListImages().GetSafeHandle(), 6, pDraw->hDC, rcColumn.left + (rcColumn.Width() - 16) / 2, rcColumn.top + (rcColumn.Height() - 16) / 2, ILD_NORMAL);
			break;
		case COLUMN_PLACEHOLDER:
			if (m_pParentType->IsPlaceHolder())
				ImageList_Draw(g_GDIMgr.GetListImages().GetSafeHandle(), 5, pDraw->hDC, rcColumn.left + (rcColumn.Width() - 16) / 2, rcColumn.top + (rcColumn.Height() - 16) / 2, ILD_NORMAL);
			break;
		}
	}
	::SelectObject(pDraw->hDC, hOldPen);
	if (m_pParentType->m_bLocked || m_pParentType->IsInherited())
		::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_BTNTEXT));
}

void IGDBEditTypeView::DrawBuildLine(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList)
{
	if (IsLastBuild())
	{
		CPen Pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
		HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, (HPEN)Pen);
		::MoveToEx(pDraw->hDC, rc.left, rc.bottom - 1, NULL);
		::LineTo(pDraw->hDC, rc.right, rc.bottom - 1);
		::SelectObject(pDraw->hDC, hOldPen);
	}
}

int IGDBEditTypeView::DrawItemFrame(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	CRect rc(pDraw->rcItem);
	IsFirstBuild();
	DrawBuildLine(pDraw, pDraw->rcItem, pList);
	return 0;
}

int IGDBEditTypeView::DrawItem_Collapsed(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	CGDBEditListViewHeader* pHeader = pList->m_pHeader;
	DrawColumns(pDraw, pDraw->rcItem, pList);
	for (uint32 i = 0; i < pHeader->GetNumColumns(); ++i)
	{
		CRect rcHeader;
		pHeader->GetColumnRect(i, rcHeader);
		CRect rcColumn(pDraw->rcItem);
		if (rcColumn.left <= rcHeader.left)
			rcColumn.left = rcHeader.left;
		rcColumn.right = rcHeader.right;
		if (i == COLUMN_VALUE)
		{
			CRect rcIcon(g_GDIMgr.m_IconRect);
			rcIcon.OffsetRect(pDraw->rcItem.left, pDraw->rcItem.top);
			ImageList_DrawEx(g_GDIMgr.GetTreeImages().GetSafeHandle(), 0, pDraw->hDC, rcIcon.left, rcIcon.top, rcIcon.Width(), rcIcon.Height(), g_GDIMgr.GetColor(1), CLR_NONE, ILD_NORMAL);
		}
	}
	return IGDBEditTypeView::DrawItemFrame(pDraw, pList);
}

int IGDBEditTypeView::DrawItem_ExpandedHeader(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	CGDBEditListViewHeader* pHeader = pList->m_pHeader;
	CRect rc(pDraw->rcItem);
	rc.bottom = rc.top + GetCollapsedHeight();
	DrawColumns(pDraw, rc, pList);
	for (uint32 i = 0; i < pHeader->GetNumColumns(); ++i)
	{
		CRect rcHeader;
		pHeader->GetColumnRect(i, rcHeader);
		CRect rcColumn(pDraw->rcItem);
		rcColumn.left = rcHeader.left;
		rcColumn.right = rcHeader.right;
		if (i == COLUMN_VALUE && !(pDraw->m_dwFlags & SDrawItem::FLAG_NO_ICON))
		{
			CRect rcIcon(g_GDIMgr.m_IconRect);
			rcIcon.OffsetRect(pDraw->rcItem.left, pDraw->rcItem.top);
			ImageList_DrawEx(g_GDIMgr.GetTreeImages().GetSafeHandle(), 1, pDraw->hDC, rcIcon.left, rcIcon.top, rcIcon.Width(), rcIcon.Height(), g_GDIMgr.GetColor(1), CLR_NONE, ILD_NORMAL);
		}
	}
	return 0;
}

int IGDBEditTypeView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	::SetTextColor(pDraw->hDC, ::GetSysColor(COLOR_BTNTEXT));
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_ExpandedHeader(pDraw, pList);
	return DrawItem_Collapsed(pDraw, pList);
}
