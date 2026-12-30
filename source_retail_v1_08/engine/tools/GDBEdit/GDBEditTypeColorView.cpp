#include "stdafx.h"
#include "GDBEditTypeColorView.h"
#include "GDBEditTypeColor.h"
#include "GDBEditTypeColorDialog.h"
#include "GDBEditListViewList.h"
#include "GDBEditListViewHeader.h"
#include "GDBEditGDIMgr.h"
#include "UndoMgr.h"
#include "ltstrutils.h"

CGDBEditTypeColorView::CGDBEditTypeColorView(CGDBEditTypeColor* pParentType, CGDBEditListViewList* pList)
	: IGDBEditTypeView(pParentType)
{
	m_pList = pList;
}

CGDBEditTypeColorView::~CGDBEditTypeColorView()
{
}

const wchar_t* CGDBEditTypeColorView::GetTypeText() const
{
	return m_pParentType->GetDisplayTypeName();
}
int CGDBEditTypeColorView::GetCollapsedHeight()
{
	return IGDBEditTypeView::GetCollapsedHeight();
}

int CGDBEditTypeColorView::GetExpandedHeight()
{
	return IGDBEditTypeView::GetExpandedHeight();
}

int CGDBEditTypeColorView::MeasureItem(LPMEASUREITEMSTRUCT pMeasure, CGDBEditListViewList* pList)
{
	return IGDBEditTypeView::MeasureItem(pMeasure, pList);
}

int CGDBEditTypeColorView::DrawItem_Expanded(SDrawItem* pDraw, CGDBEditListViewList* pList)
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
#line 92
	LTASSERT(m_pParentType, "CGDBEditTypeColorView::DrawItem_Expanded");
	for (uint32 i = 0; i < m_pParentType->GetValueArray().GetValueList().size(); ++i)
	{
		rcValue.bottom = rcValue.top + 20;
		DrawValue(pDraw, pList, i, rcValue);
		rcValue.top = rcValue.bottom;
	}
	if (m_pParentType->m_pAttribData->m_nNumValues == -1)
	{
		rcValue.bottom = rcValue.top + 20;
		DrawAddLine(pDraw, rcValue, pList);
	}
	::SelectObject(pDraw->hDC, hOldFont);
	return 0;
}


// (The pen is never created in the original: SelectObject fails and the pen of the device context is used. The name is ours.)
static HPEN s_hBorderPen = NULL;

int CGDBEditTypeColorView::DrawValue(SDrawItem* pDraw, CGDBEditListViewList* pList, int nItem, CRect rc)
{
	DrawItemNumber(pDraw, pList, nItem, rc);
	DrawItemBackground(pDraw, pList, nItem, rc);
	if (!m_pParentType->IsValueSet(nItem))
		return 0;
	CRect rcColor(rc);
	rcColor.DeflateRect(2, 3);
	rcColor.left += 4;
	int nHeight = rcColor.Height();
	rcColor.right = rcColor.left + nHeight * 3 - 7;
	CMPColor Color = static_cast<CGDBEditTypeColor*>(m_pParentType)->GetColor(nItem);
	if (Color.GetA() != 255)
	{
		CBitmap Bitmap;
		Bitmap.LoadBitmap(153);
		CBrush Brush(&Bitmap);
		HGDIOBJ hBrush = ::SelectObject(pDraw->hDC, Brush.GetSafeHandle());
		HGDIOBJ hPen = ::SelectObject(pDraw->hDC, s_hBorderPen);
		::SetBrushOrgEx(pDraw->hDC, rcColor.left + 1, rcColor.top + 1, NULL);
		::Rectangle(pDraw->hDC, rcColor.left, rcColor.top, rcColor.right, rcColor.bottom);
		::SelectObject(pDraw->hDC, hPen);
		::SelectObject(pDraw->hDC, hBrush);
		for (int y = 1; y < rcColor.Height() - 1; ++y)
		{
			for (int x = 1; x < rcColor.Width() - 1; ++x)
			{
				int nX = rcColor.left + x;
				int nY = rcColor.top + y;
				CMPColor Pixel(::GetPixel(pDraw->hDC, nX, nY));
				Pixel.Blend(Color);
				::SetPixelV(pDraw->hDC, nX, nY, Pixel.GetColorRef());
			}
		}
	}
	else
	{
		CBrush Brush(Color.GetColorRef());
		HGDIOBJ hBrush = ::SelectObject(pDraw->hDC, Brush.GetSafeHandle());
		HGDIOBJ hPen = ::SelectObject(pDraw->hDC, s_hBorderPen);
		::Rectangle(pDraw->hDC, rcColor.left, rcColor.top, rcColor.right, rcColor.bottom);
		::SelectObject(pDraw->hDC, hPen);
		::SelectObject(pDraw->hDC, hBrush);
	}
	CRect rcText(rc);
	rcText.DeflateRect(4, 3);
	rcText.left += rcColor.Width() + 10;
	CRect rcPart(rcText);
	rcPart.right = rcPart.left + 25;
	int nSaved = BeginDrawValue(pDraw->hDC, nItem);
	wchar_t szText[400];
	const UINT dwFlags = DT_RIGHT | DT_WORDBREAK | DT_EDITCONTROL | DT_NOFULLWIDTHCHARBREAK;
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"%3d,", Color.GetR());
	::DrawText(pDraw->hDC, szText, -1, &rcPart, dwFlags);
	rcPart.OffsetRect(30, 0);
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"%3d,", Color.GetG());
	::DrawText(pDraw->hDC, szText, -1, &rcPart, dwFlags);
	rcPart.OffsetRect(30, 0);
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"%3d,", Color.GetB());
	::DrawText(pDraw->hDC, szText, -1, &rcPart, dwFlags);
	rcPart.OffsetRect(30, 0);
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"%3d ", Color.GetA());
	::DrawText(pDraw->hDC, szText, -1, &rcPart, dwFlags);
	EndDrawValue(pDraw->hDC, nSaved);
	return 0;
}

int CGDBEditTypeColorView::DrawItem(SDrawItem* pDraw, CGDBEditListViewList* pList)
{
	IGDBEditTypeView::DrawItem(pDraw, pList);
	if (m_dwFlags & FLAG_EXPANDED)
		return DrawItem_Expanded(pDraw, pList);
	return 0;
}

int CGDBEditTypeColorView::BeginEdit(CGDBEditListViewList* pList, CRect rc, int nChar, int nItem)
{
	if (nItem == ITEM_NONE)
		m_nColorEditing = m_nSelected;
	else
		m_nColorEditing = nItem;
	if (!m_pParentType->IsValueSet(m_nColorEditing))
		m_Color = static_cast<CGDBEditTypeColor*>(m_pParentType->GetDefault())->GetColor(0);
	else
		m_Color = static_cast<CGDBEditTypeColor*>(m_pParentType)->GetColor(m_nColorEditing);
	CGDBEditTypeColorDialog dlg(m_Color, CC_FULLOPEN | CC_RGBINIT | CC_ENABLEHOOK | CC_ENABLETEMPLATE | MPCC_USEALPHA, pList);
#line 365
	g_UndoMgr.BeginGroup(__FILE__, __LINE__);
	if (dlg.DoModal() == IDOK)
	{
		if (m_nColorEditing == ITEM_ADD)
		{
			static_cast<CGDBEditTypeColor*>(m_pParentType)->AddColor(dlg.GetMPColor());
			std::wstring sUndo;
			GetUndoText(sUndo, m_pParentType->GetValueArray().GetValueList().size() - 1, ACTION_ADD);
			g_UndoMgr.AcceptGroup(sUndo.c_str());
		}
		else
		{
			static_cast<CGDBEditTypeColor*>(m_pParentType)->SetColor(m_nColorEditing, dlg.GetMPColor());
			std::wstring sUndo;
			GetUndoText(sUndo, m_nColorEditing, ACTION_MODIFY);
			g_UndoMgr.AcceptGroup(sUndo.c_str());
		}
	}
	else
		g_UndoMgr.CancelGroup();
	m_nSelected = m_nColorEditing;
	pList->SetFocus();
	return RESULT_DIALOG;
}

int CGDBEditTypeColorView::EndEdit(CGDBEditListViewList* pList)
{
	return RESULT_NONE;
}

void CGDBEditTypeColorView::OnNotify(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	IGDBEditTypeView::OnNotify(pFrom, nMsg, pData);
}
