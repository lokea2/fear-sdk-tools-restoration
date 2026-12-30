// The value type Struct in the list. See GDBEditTypeStructView.h about the names.
#include "stdafx.h"
#include "GDBEditTypeStruct.h"
#include "GDBEditTypeStructView.h"
#include "GDBEditListView.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "GDBEdit.h"
#include "ltstrutils.h"
#include <algorithm>

CGDBEditTypeStructView::CGDBEditTypeStructView(CGDBEditTypeStruct* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
	m_nSelectedChild = -1;
	CreateViews();
}

CGDBEditTypeStructView::~CGDBEditTypeStructView()
{
	DeleteViews();
}

void CGDBEditTypeStructView::CreateViews()
{
#line 54
	LTASSERT(m_pParentType, "CGDBEditTypeStructView::CreateViews");
	CGDBEditTypeStruct* pStruct = (CGDBEditTypeStruct*)m_pParentType;
	if (!pStruct)
		return;
	uint32 nBuild = theApp.m_GDBEditMgr.m_nBuild;
	for (uint32 i = 0; i < pStruct->GetAttributePointerList().size(); ++i)
	{
		TViewList* pViews = new TViewList;
		for (uint32 j = 0; j < pStruct->GetAttributePointerList()[i]->size(); ++j)
		{
			if ((theApp.m_dwFlags & OPTION_ALL_BUILDS) || theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pStruct->GetAttributePointerList()[i]->at(j), nBuild))
			{
				IGDBEditTypeView* pView = pStruct->GetAttributePointerList()[i]->at(j)->CreateView(m_pList);
				pViews->push_back(SStructChildView(pView, pViews->size()));
			}
		}
		m_aValues.push_back(pViews);
	}
}

void CGDBEditTypeStructView::DeleteViews()
{
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			m_aValues[i]->at(j).GetView()->GetParentType()->DeleteView(m_aValues[i]->at(j).GetView()->GetList());
		delete m_aValues[i];
	}
	m_aValues.resize(0);
}

bool CGDBEditTypeStructView::CheckViews()
{
	CGDBEditTypeStruct* pStruct = (CGDBEditTypeStruct*)m_pParentType;
	if (!pStruct)
		return false;
	if (pStruct->GetAttributePointerList().size() != m_aValues.size())
	{
		DeleteViews();
		CreateViews();
	}
	return true;
}

// Shows the attributes that were added and forgets the ones that were deleted or belong to other builds
bool CGDBEditTypeStructView::UpdateView(CGDBEditListView* pListView)
{
	uint32 nBuild = theApp.m_GDBEditMgr.m_nBuild;
	CGDBEditTypeStruct* pStruct = (CGDBEditTypeStruct*)m_pParentType;
	if (!pStruct)
		return false;
	for (int i = m_aValues.size() - 1; i >= 0; --i)
	{
		for (int j = m_aValues[i]->size() - 1; j >= 0; --j)
		{
			IGDBEditTypeView* pTypeView = m_aValues[i]->at(j).GetView();
			if (!pTypeView)
			{
#line 116
				LTASSERT(pTypeView, "CGDBEditTypeStructView::UpdateView");
				m_aValues[i]->erase(m_aValues[i]->begin() + j);
				continue;
			}
			uint32 k;
			for (k = 0; k < pStruct->GetAttributePointerList()[i]->size(); ++k)
			{
				if (pStruct->GetAttributePointerList()[i]->at(k)->FindView(&pListView->m_List) == pTypeView)
					break;
			}
			if (k == pStruct->GetAttributePointerList()[i]->size())
			{
				m_aValues[i]->erase(m_aValues[i]->begin() + j);
				pTypeView->Release();
			}
			else if (!(theApp.m_dwFlags & OPTION_ALL_BUILDS))
			{
				if (!theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pStruct->GetAttributePointerList()[i]->at(k), nBuild))
				{
					m_aValues[i]->erase(m_aValues[i]->begin() + j);
					pStruct->GetAttributePointerList()[i]->at(k)->DeleteView(&pListView->m_List);
				}
			}
		}
	}
	if (theApp.m_dwFlags & OPTION_ALL_BUILDS)
	{
		for (uint32 i = 0; i < m_aValues.size(); ++i)
		{
			for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			{
				IGDBEditTypeView* pExisting = pStruct->GetAttributePointerList()[i]->at(j)->FindView(&pListView->m_List);
				if (pExisting)
					continue;
				IGDBEditTypeView* pView = pStruct->GetAttributePointerList()[i]->at(j)->CreateView(&pListView->m_List);
				if (!pView)
					continue;
				m_aValues[i]->insert(m_aValues[i]->begin() + j, 1, SStructChildView(pView, j));
				for (uint32 k = j + 1; k < m_aValues[i]->size(); ++k)
				{
					SStructChildView& Child = m_aValues[i]->at(k);
					++Child.m_View.m_nIndex;
				}
			}
		}
	}
	else
	{
		for (uint32 i = 0; i < m_aValues.size(); ++i)
		{
			uint32 nView = 0;
			for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			{
				if (!theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pStruct->GetAttributePointerList()[i]->at(j), nBuild))
					continue;
				if (!pStruct->GetAttributePointerList()[i]->at(j)->FindView(&pListView->m_List))
				{
					IGDBEditTypeView* pView = pStruct->GetAttributePointerList()[i]->at(j)->CreateView(&pListView->m_List);
					if (pView)
					{
						m_aValues[i]->insert(m_aValues[i]->begin() + nView, SStructChildView(pView, nView));
						for (uint32 k = nView + 1; k < m_aValues[i]->size(); ++k)
						{
							SStructChildView& Child = m_aValues[i]->at(k);
							++Child.m_View.m_nIndex;
						}
					}
				}
				++nView;
			}
		}
	}
	for (uint32 i = 0; i < pStruct->GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < pStruct->GetAttributePointerList()[i]->size(); ++j)
		{
			IGDBEditTypeView* pView = pStruct->GetAttributePointerList()[i]->at(j)->FindView(&pListView->m_List);
			if (pView)
				pView->OnNotify(pView, 5, pListView);
		}
	}
	return true;
}

void CGDBEditTypeStructView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	if (nMsg == 5)
		UpdateView((CGDBEditListView*)pData);
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}

int CGDBEditTypeStructView::GetExpandedHeight()
{
	CheckViews();
	int nHeight = GetCollapsedHeight();
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			nHeight += m_aValues[i]->at(j).GetView()->GetExpandedHeight();
	}
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
		nHeight += 20;
	return nHeight;
}

// The height of one value with its number; nChild only has to exist
int CGDBEditTypeStructView::GetValueHeight(uint32 nValue, uint32 nChild)
{
	CheckViews();
	if (nValue >= m_aValues.size())
		return 0;
	if (nChild >= m_aValues[nValue]->size())
		return 0;
	int nHeight = GetCollapsedHeight();
	for (uint32 i = 0; i < m_aValues[nValue]->size(); ++i)
		nHeight += m_aValues[nValue]->at(i).GetView()->GetExpandedHeight();
	return nHeight;
}

int CGDBEditTypeStructView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	CheckViews();
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeStructView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	CGDBEditListViewHeader* pHeader = pList->m_pHeader;
	HGDIOBJ hOldFont = ::SelectObject(pDraw->hDC, g_GDIMgr.GetNormalFont());
	CRect rcTitle(pDraw->rcItem);
	rcTitle.bottom = rcTitle.top + GetCollapsedHeight();
	CRect rcHeader;
	pHeader->GetColumnRect(0, rcHeader);
	CRect rcValue(rcTitle);
	rcValue.OffsetRect(0, GetCollapsedHeight());
	rcValue.left = max(rcValue.left, rcHeader.right);
#line 307
	LTASSERT(m_pParentType, "CGDBEditTypeStructView::DrawItem_Expanded");
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		int nHeight = GetValueHeight(i, 0) - GetCollapsedHeight();
		rcValue.bottom = rcValue.top + nHeight;
		DrawValue(pDraw, pList, i, rcValue);
		rcValue.OffsetRect(0, nHeight);
	}
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
	{
		rcValue.bottom = rcValue.top + 20;
		DrawAddLine(pDraw, rcValue, pList);
	}
	::SelectObject(pDraw->hDC, hOldFont);
	return 0;
}

int CGDBEditTypeStructView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nValue, CRect rc)
{
	DrawItemNumber(pDraw, pList, nValue, rc);
	SDrawItem Draw = *pDraw;
	Draw.m_dwFlags |= SDrawItem::FLAG_NO_ICON;
	Draw.itemState &= ~ODS_FOCUS;
	CRect rcChild(rc);
	for (uint32 i = 0; i < m_aValues[nValue]->size(); ++i)
	{
		if (m_nSelected == nValue && m_nSelectedChild == i)
			Draw.itemState |= ODS_FOCUS;
		else
			Draw.itemState &= ~ODS_FOCUS;
		int nHeight = m_aValues[nValue]->at(i).GetView()->GetExpandedHeight();
		rcChild.bottom = rcChild.top + nHeight;
		Draw.rcItem = rcChild;
		if (m_dwFlags & FLAG_EXPANDED)
			m_aValues[nValue]->at(i).GetView()->m_dwFlags |= FLAG_EXPANDED;
		else
			m_aValues[nValue]->at(i).GetView()->m_dwFlags &= ~FLAG_EXPANDED;
		m_aValues[nValue]->at(i).GetView()->DrawItem(&Draw, pList);
		rcChild.OffsetRect(0, nHeight);
	}
	return 0;
}

void CGDBEditTypeStructView::DrawAddLine(SDrawItem* pDraw, CRect rc, CGDBEditListViewList* pList)
{
	DrawItemNumber(pDraw, pList, ITEM_NONE, rc);
	CGDBEditListView* pListView = (CGDBEditListView*)pList->GetParent();
	if ((pDraw->itemState & ODS_FOCUS) || pListView->IsEditing(this))
	{
		rc.InflateRect(-1, 0);
		++rc.top;
		if (m_nSelected == ITEM_ADD)
			::FillRect(pDraw->hDC, &rc, g_GDIMgr.GetBrush(4));
		else
			::FillRect(pDraw->hDC, &rc, g_GDIMgr.GetBrush(3));
		::InflateRect(&rc, -2, -2);
	}
	else
		::FillRect(pDraw->hDC, &rc, g_GDIMgr.GetBrush(0));
}

bool CGDBEditTypeStructView::DrawItemNumber(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect& rc)
{
	int nBrush;
	if (nItem == m_nSelected && m_nSelected >= 0 && m_nSelectedChild < 0)
		nBrush = 1;
	else
		nBrush = 5;
	CRect rcNumber(rc);
	rcNumber.right = rcNumber.left + 22;
	++rcNumber.left;
	++rcNumber.top;
	::FillRect(pDraw->hDC, &rcNumber, g_GDIMgr.GetBrush(nBrush));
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

CRect CGDBEditTypeStructView::GetSubItemRect(CRect rc, int nItem)
{
	if (nItem < 0 && nItem != ITEM_ADD)
		return CRect(0, 0, 0, 0);
	CRect rcItem(rc);
	rcItem.top += GetCollapsedHeight();
	rcItem.left += 18;
	if (nItem == ITEM_ADD)
	{
		for (uint32 i = 0; i < m_aValues.size(); ++i)
			rcItem.top += GetValueHeight(i, 0) - GetCollapsedHeight();
		rcItem.bottom = rcItem.top + GetCollapsedHeight();
	}
	else
	{
		for (int i = 0; i < nItem; ++i)
			rcItem.top += GetValueHeight(i, 0) - GetCollapsedHeight();
		rcItem.bottom = rcItem.top + GetValueHeight(nItem, 0);
	}
	return rcItem;
}

// Which value is at a point
uint32 CGDBEditTypeStructView::HitTestValue(CPoint pt, CRect rc)
{
	CRect rcTitle(rc);
	rcTitle.bottom = rcTitle.top + GetCollapsedHeight();
	if (rcTitle.PtInRect(pt))
		return ITEM_NONE;
	int nTitle = GetCollapsedHeight();
	rc.top += nTitle;
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		int nHeight = GetValueHeight(i, 0);
		rc.bottom = rc.top + nHeight - nTitle;
		if (rc.PtInRect(pt))
			return i;
		rc.OffsetRect(0, nHeight - nTitle);
	}
	return ITEM_ADD;
}

// Which attribute of the selected value is at a point
int CGDBEditTypeStructView::HitTest(CPoint pt, CRect rc)
{
	CRect rcTitle(rc);
	rcTitle.bottom = rcTitle.top + GetCollapsedHeight();
	if (rcTitle.PtInRect(pt))
		return ITEM_NONE;
	SkipItemNumber(rc);
	SkipItemNumber(rc);
	if ((uint32)m_nSelected >= m_aValues.size())
		return ITEM_ADD;
	int nTitle = GetCollapsedHeight();
	rc.top += nTitle;
	for (int i = 0; i < m_nSelected; ++i)
		rc.OffsetRect(0, GetValueHeight(i, 0) - nTitle);
	for (uint32 i = 0; i < m_aValues[m_nSelected]->size(); ++i)
	{
		int nHeight = m_aValues[m_nSelected]->at(i).GetView()->GetExpandedHeight();
		rc.bottom = rc.top + nHeight;
		if (rc.PtInRect(pt))
			return i;
		rc.OffsetRect(0, nHeight);
	}
	return ITEM_ADD;
}

bool CGDBEditTypeStructView::GetChildRect(int nChild, CRect& rc, bool bSkipNumber)
{
	if (nChild < 0)
		return false;
	if (m_nSelected < 0 || m_nSelected >= (int)m_aValues.size())
		return false;
	if (nChild >= (int)m_aValues[m_nSelected]->size())
		return false;
	if (bSkipNumber)
		SkipItemNumber(rc);
	int nTitle = GetCollapsedHeight();
	for (int i = 0; i < m_nSelected; ++i)
		rc.top += GetValueHeight(i, 0) - nTitle;
	int nHeight = 0;
	for (int i = 0; i <= nChild; ++i)
	{
		rc.OffsetRect(0, nHeight);
		nHeight = m_aValues[m_nSelected]->at(i).GetView()->GetExpandedHeight() - nTitle;
		rc.OffsetRect(0, nTitle);
		rc.bottom = rc.top + nHeight;
	}
	return true;
}

// Selects what is at a point. Returns whether the attribute there has to get the click.
bool CGDBEditTypeStructView::SelectAt(CPoint pt, const CRect& rc, CGDBEditListViewList* pList, int& nResult)
{
	if (m_dwFlags & FLAG_EXPANDED)
	{
		int nValue = HitTestValue(pt, rc);
		if (m_nSelected == nValue && nValue == ITEM_ADD)
		{
			pList->BeginEdit(0);
			nResult = RESULT_EDITING;
			return false;
		}
		m_nSelected = nValue;
		if (nValue == ITEM_NONE)
		{
			nResult = RESULT_NONE;
			return false;
		}
		int nChild = HitTest(pt, rc);
		if (nChild == ITEM_NONE)
		{
			nResult = RESULT_NONE;
			return false;
		}
		if (m_nSelected == ITEM_ADD)
		{
			nResult = RESULT_NONE;
			return false;
		}
		if (m_nSelectedChild != nChild && m_nSelectedChild >= 0)
			m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->ClearSelected();
		if (m_nSelectedChild != nChild)
		{
			m_nSelectedChild = nChild;
			m_pList->UpdateHelp();
		}
		if ((uint32)nChild >= m_aValues[m_nSelected]->size())
		{
			nResult = RESULT_NONE;
			return false;
		}
	}
	return true;
}

int CGDBEditTypeStructView::OnLButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	int nResult = OnClick(pt, rc, pList);
	if (nResult != RESULT_NONE)
		return nResult;
	if (m_dwFlags & FLAG_EXPANDED)
	{
		if (!SelectAt(pt, rc, pList, nResult))
			return nResult;
		CRect rcChild(rc);
		GetChildRect(m_nSelectedChild, rcChild, true);
		return m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->OnLButtonDown(pt, rcChild, pList);
	}
	return RESULT_NONE;
}

int CGDBEditTypeStructView::OnLButtonDblClk(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	int nResult = OnClick(pt, rc, pList);
	if (nResult != RESULT_NONE)
		return nResult;
	if (m_dwFlags & FLAG_EXPANDED)
	{
		if (!SelectAt(pt, rc, pList, nResult))
			return nResult;
		CRect rcChild(rc);
		GetChildRect(m_nSelectedChild, rcChild, true);
		return m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->OnLButtonDblClk(pt, rcChild, pList);
	}
	return RESULT_NONE;
}

int CGDBEditTypeStructView::OnRButtonDown(CPoint pt, CRect rc, CGDBEditListViewList* pList)
{
	if (m_dwFlags & FLAG_EXPANDED)
	{
		int nResult;
		if (!SelectAt(pt, rc, pList, nResult))
			return nResult;
		CRect rcChild(rc);
		GetChildRect(m_nSelectedChild, rcChild, true);
		return m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->OnRButtonDown(pt, rcChild, pList);
	}
	return RESULT_NONE;
}

bool CGDBEditTypeStructView::CanEdit()
{
	if (m_nSelected == ITEM_ADD)
		return true;
	if (m_nSelected < 0)
		return false;
	if (m_nSelectedChild >= 0 && m_nSelectedChild < (int)m_aValues[m_nSelected]->size())
	{
		if (m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->GetSelected() != ITEM_NONE)
		{
			IGDBEditTypeView* pView = m_aValues[m_nSelected]->at(m_nSelectedChild).GetView();
			if (pView)
				return pView->CanEdit();
		}
	}
	return false;
}

int CGDBEditTypeStructView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	if (m_nSelected == ITEM_ADD)
	{
		if (m_pParentType && m_pParentType->IsInherited())
			return RESULT_NONE;
		m_pParentType->AddValue(NULL);
		m_nSelected = ITEM_NONE;
		theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_RECORD_CHANGED, m_pParentType->m_pParentRecord);
		return RESULT_RESIZED;
	}
	if (m_nSelectedChild < 0 || m_nSelectedChild >= (int)m_aValues[m_nSelected]->size())
		return RESULT_CHANGED;
	int nChildItem = m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->GetSelected();
	if (nChildItem == ITEM_NONE)
		return RESULT_CHANGED;
	int nTitle = GetCollapsedHeight();
	int nHeight = 0;
	for (int i = 0; i <= m_nSelectedChild; ++i)
	{
		rc.OffsetRect(0, nHeight);
		nHeight = m_aValues[m_nSelected]->at(i).GetView()->GetExpandedHeight() - nTitle;
		rc.OffsetRect(0, nTitle);
		rc.bottom = rc.top + nHeight;
	}
	rc.OffsetRect(0, -nTitle);
	rc.left += 4;
	rc = m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->GetSubItemRect(rc, nChildItem);
	--rc.bottom;
	return m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->BeginEdit(pList, rc, nChar, nChildItem);
}

int CGDBEditTypeStructView::EndEdit(CGDBEditListViewList* pList)
{
	if (m_nSelected < 0)
		return RESULT_NONE;
	if (m_nSelectedChild < 0 || m_nSelectedChild >= (int)m_aValues[m_nSelected]->size())
		return RESULT_NONE;
	return m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->EndEdit(pList);
}

void CGDBEditTypeStructView::ClearSelected()
{
	m_nSelected = ITEM_NONE;
	m_nSelectedChild = -1;
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			m_aValues[i]->at(j).GetView()->ClearSelected();
	}
}

CGDBEditType* CGDBEditTypeStructView::GetSelectedAttribute() const
{
#line 843
	LTASSERT(m_pParentType, "CGDBEditTypeStructView::CGDBEditTypeStructView");
	if (!m_pParentType)
		return NULL;
	if ((uint32)m_nSelected >= m_aValues.size())
		return m_pParentType;
	if ((uint32)m_nSelectedChild >= m_aValues[m_nSelected]->size())
		return m_pParentType;
	return m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->GetSelectedAttribute();
}

bool CGDBEditTypeStructView::SelectNext()
{
	if (m_nSelected == ITEM_ADD)
		return false;
	if (m_nSelected >= 0)
	{
		if (m_nSelectedChild >= 0)
		{
			if (m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectNext())
				return true;
			if (m_nSelectedChild + 1 >= m_aValues[m_nSelected]->size())
			{
				if (m_nSelected + 1 < m_aValues.size())
				{
					m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->ClearSelected();
					++m_nSelected;
					if (m_aValues[m_nSelected]->empty())
						m_nSelectedChild = -1;
					else
					{
						m_nSelectedChild = 0;
						m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectNext();
					}
					return true;
				}
				if (m_pParentType->m_pAttribData->m_nNumValues == -1)
				{
					m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->ClearSelected();
					m_nSelectedChild = -1;
					m_nSelected = ITEM_ADD;
					return true;
				}
			}
			else
			{
				m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->ClearSelected();
				++m_nSelectedChild;
				m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectNext();
				return true;
			}
		}
		else if (!m_aValues[m_nSelected]->empty())
		{
			m_nSelectedChild = 0;
			m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectNext();
			return true;
		}
	}
	else if (!m_aValues.empty())
	{
		m_nSelected = 0;
		if (m_aValues[m_nSelected]->empty())
			m_nSelectedChild = -1;
		else
		{
			m_nSelectedChild = 0;
			m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectNext();
		}
		return true;
	}
	return false;
}

bool CGDBEditTypeStructView::SelectPrev()
{
	if (m_nSelected >= 0)
	{
		if (m_nSelectedChild >= 0)
		{
			if (m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectPrev())
				return true;
			if (m_nSelectedChild == 0)
			{
				if (m_nSelected > 0)
				{
					m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->ClearSelected();
					--m_nSelected;
					if (m_aValues[m_nSelected]->empty())
						m_nSelectedChild = -1;
					else
					{
						m_nSelectedChild = m_aValues[m_nSelected]->size() - 1;
						m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectPrev();
					}
					return true;
				}
			}
			else
			{
				m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->ClearSelected();
				--m_nSelectedChild;
				m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectPrev();
				return true;
			}
		}
		else if (m_aValues[m_nSelected]->size() != 0)
		{
			m_nSelectedChild = m_aValues[m_nSelected]->size() - 1;
			m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectPrev();
			return true;
		}
	}
	else if (m_nSelected == ITEM_ADD)
	{
		if (m_aValues.size() != 0)
		{
			m_nSelected = m_aValues.size() - 1;
			if (m_aValues[m_nSelected]->empty())
				m_nSelectedChild = -1;
			else
			{
				m_nSelectedChild = m_aValues[m_nSelected]->size() - 1;
				m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectPrev();
			}
			return true;
		}
	}
	else if (m_pParentType->m_pAttribData->m_nNumValues == -1)
	{
		m_nSelectedChild = -1;
		m_nSelected = ITEM_ADD;
		return true;
	}
	else if (m_aValues.size() != 0)
	{
		m_nSelected = m_aValues.size() - 1;
		if (m_aValues[m_nSelected]->empty())
			m_nSelectedChild = -1;
		else
		{
			m_nSelectedChild = m_aValues[m_nSelected]->size() - 1;
			m_aValues[m_nSelected]->at(m_nSelectedChild).GetView()->SelectPrev();
		}
		return true;
	}
	return false;
}

void CGDBEditTypeStructView::AdjustEditRect(CRect& rc)
{
	rc = GetSubItemRect(rc, GetSelected());
	GetChildRect(m_nSelectedChild, rc, true);
	if (GetSelected() >= 0 && m_nSelectedChild >= 0)
		m_aValues[GetSelected()]->at(m_nSelectedChild).GetView()->AdjustEditRect(rc);
	if (GetSelected() == 0)
		rc.top -= GetCollapsedHeight();
	if (m_nSelectedChild == 0)
		rc.top -= GetCollapsedHeight();
}

// The order of the list, for the attributes of each value
struct SCompareListViews
{
	SCompareListViews(GDBEditCompareViewsFn pFn, uint32 n1, uint32 n2) : m_pFn(pFn), m_n1(n1), m_n2(n2) {}
	bool operator()(const SStructChildView& A, const SStructChildView& B) const { return m_pFn(A.m_View, B.m_View, m_n1, m_n2) < 0; }

	GDBEditCompareViewsFn	m_pFn;
	uint32					m_n1;
	uint32					m_n2;
};

bool CGDBEditTypeStructView::SortChildren(GDBEditCompareViewsFn pFn, uint32 n1, uint32 n2)
{
	if (!pFn)
		return false;
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		std::sort(m_aValues[i]->begin(), m_aValues[i]->end(), SCompareListViews(pFn, n1, n2));
		for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			m_aValues[i]->at(j).GetView()->SortChildren(pFn, n1, n2);
	}
	return true;
}

int CGDBEditTypeStructView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeStructView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeStructView::OnKeyDown(uint32 nChar, uint32 nRepCnt, uint32 nFlags, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::OnKeyDown(nChar, nRepCnt, nFlags, pList);
}
