#include "stdafx.h"
#include "StringEditView.h"
#include "sys/win/mpstrconv.h"
#include "StringEditDoc.h"
#include "MainFrm.h"
#include "MFCUtil.h"
#include "ClipboardUtils.h"
#include <afxpriv.h>
#include <mmsystem.h>
#include "resource.h"

// Header formats introduced after the compiler SDK.
static const int kHeaderSortUp = 0x0400;
static const int kHeaderSortDown = 0x0200;

static UINT s_nFindReplaceMessage = RegisterWindowMessage(FINDMSGSTRING);

IMPLEMENT_DYNCREATE(CStringEditView, CListView)

BEGIN_MESSAGE_MAP(CStringEditView, CListView)
	ON_WM_CREATE()
	ON_WM_PAINT()
	ON_WM_LBUTTONDOWN()
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
	ON_WM_VSCROLL()
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGED, OnItemChanged)
	ON_NOTIFY_REFLECT(LVN_KEYDOWN, OnKeyDownList)
	ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, OnCustomDraw)
	ON_NOTIFY(HDN_BEGINTRACKA, 0, OnHeaderChanged)
	ON_NOTIFY(HDN_BEGINTRACKW, 0, OnHeaderChanged)
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_SIZE()
	ON_WM_RBUTTONDOWN()
	ON_WM_RBUTTONDBLCLK()
	ON_REGISTERED_MESSAGE(s_nFindReplaceMessage, OnFindReplace)
	ON_COMMAND(ID_EDIT_CUT, OnEditCut)
	ON_UPDATE_COMMAND_UI(ID_EDIT_CUT, OnUpdateEditCut)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
	ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
	ON_COMMAND(ID_STRING_DELETE_CELL, OnDeleteCell)
	ON_UPDATE_COMMAND_UI(ID_STRING_DELETE_CELL, OnUpdateDeleteCell)
	ON_COMMAND(ID_STRING_DELETE_ROW, OnDeleteRow)
	ON_UPDATE_COMMAND_UI(ID_STRING_DELETE_ROW, OnUpdateRowCommand)
	ON_COMMAND(ID_STRING_INSERT_ROW, OnInsertRow)
	ON_UPDATE_COMMAND_UI(ID_STRING_INSERT_ROW, OnUpdateRowCommand)
	ON_COMMAND(ID_STRING_PREVIOUS_CHANGE, OnPreviousChange)
	ON_UPDATE_COMMAND_UI(ID_STRING_PREVIOUS_CHANGE, OnUpdateDifference)
	ON_COMMAND(ID_STRING_NEXT_CHANGE, OnNextChange)
	ON_UPDATE_COMMAND_UI(ID_STRING_NEXT_CHANGE, OnUpdateDifference)
	ON_COMMAND(ID_STRING_RESET_CHANGES, OnResetChanges)
	ON_UPDATE_COMMAND_UI(ID_STRING_RESET_CHANGES, OnUpdateDifference)
	ON_COMMAND(ID_EDIT_FIND, OnEditFind)
	ON_UPDATE_COMMAND_UI(ID_EDIT_FIND, OnUpdateFind)
	ON_COMMAND(ID_STRING_FIND_NEXT, OnEditFindNext)
	ON_UPDATE_COMMAND_UI(ID_STRING_FIND_NEXT, OnUpdateFind)
	ON_COMMAND(ID_EDIT_REPLACE, OnEditReplace)
	ON_UPDATE_COMMAND_UI(ID_EDIT_REPLACE, OnUpdateFind)
	ON_COMMAND(ID_STRING_MARK_ROW_ALL_NORMAL, OnMarkRowAllNormal)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_ROW_ALL_NORMAL, OnUpdateMarkRowAllNormal)
	ON_COMMAND(ID_STRING_MARK_ROW_NORMAL, OnMarkRowNormal)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_ROW_NORMAL, OnUpdateMarkRowNormal)
	ON_COMMAND(ID_STRING_MARK_ROW_NEW, OnMarkRowNew)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_ROW_NEW, OnUpdateMarkRowNew)
	ON_COMMAND(ID_STRING_MARK_ROW_DELETED, OnMarkRowDeleted)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_ROW_DELETED, OnUpdateMarkRowDeleted)
	ON_COMMAND(ID_STRING_MARK_CELL_NORMAL, OnMarkCellNormal)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_CELL_NORMAL, OnUpdateMarkCellNormal)
	ON_COMMAND(ID_STRING_MARK_CELL_DELETED, OnMarkCellDeleted)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_CELL_DELETED, OnUpdateMarkCellDeleted)
	ON_COMMAND(ID_STRING_MARK_CELL_CHANGED, OnMarkCellChanged)
	ON_UPDATE_COMMAND_UI(ID_STRING_MARK_CELL_CHANGED, OnUpdateMarkCellChanged)
	ON_COMMAND(ID_STRING_PLAY_VOICE, PlayVoice)
	ON_UPDATE_COMMAND_UI(ID_STRING_PLAY_VOICE, OnUpdatePlayVoice)
END_MESSAGE_MAP()

CStringEditView::CStringEditView() :
	m_MultiEditor(NULL),
	m_FileEditor(NULL),
	m_TextEditor(NULL),
	m_EnumEditor(NULL)
{
	m_nItem = -1;
	m_nSubItem = -1;
	m_nSortColumn = -1;
	m_pEditor = NULL;
	m_pNewItem = NULL;
	m_pFindDialog = NULL;
	m_bDifference = false;
	m_bDrawSelection = false;
	m_bContextMenu = false;
}

CStringEditView::~CStringEditView()
{
	if(m_pNewItem)
	{
		delete m_pNewItem;
		m_pNewItem = NULL;
	}
}

int CStringEditView::OnCreate(LPCREATESTRUCT pCreateStruct)
{
	if(CListView::OnCreate(pCreateStruct) == -1)
		return -1;

	ModifyStyle(LVS_TYPEMASK, LVS_REPORT | LVS_SINGLESEL |
		LVS_OWNERDRAWFIXED |
		WS_CLIPCHILDREN | WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	const DWORD dwDoubleBuffer = 0x00010000;
	GetListCtrl().SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | dwDoubleBuffer);

	m_MultiEditor.Create(this);
	m_FileEditor.Create(this);
	m_TextEditor.Create(this);
	m_EnumEditor.Create(this);
	EnableToolTips(TRUE);
	m_ContextMenu.LoadMenu(IDR_CONTEXT_MENU);
	GetListCtrl().InsertColumn(0, L"String ID", LVCFMT_LEFT, 150);
	return 0;
}

void CStringEditView::OnDraw(CDC*)
{
}

BOOL CStringEditView::OnEraseBkgnd(CDC*)
{
	return TRUE;
}

void CStringEditView::OnVScroll(UINT nCode, UINT nPos, CScrollBar* pScrollBar)
{
	CListView::OnVScroll(nCode, nPos, pScrollBar);
}

BOOL CStringEditView::OnScroll(UINT nScrollCode, UINT nPos, BOOL bDoScroll)
{
	if(m_pEditor)
		m_pEditor->Accept();
	return CListView::OnScroll(nScrollCode, nPos, bDoScroll);
}

BOOL CStringEditView::OnChildNotify(UINT nMessage, WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
	switch(nMessage)
	{
	case WM_DRAWITEM:
		DrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam));
		break;
	case WM_MEASUREITEM:
		MeasureItem(reinterpret_cast<LPMEASUREITEMSTRUCT>(lParam));
		break;
	}
	return CWnd::OnChildNotify(nMessage, wParam, lParam, pResult);
}

void CStringEditView::MeasureItem(LPMEASUREITEMSTRUCT pMeasureItem)
{
	pMeasureItem->itemHeight = 20;
}

void CStringEditView::OnSize(UINT, int, int)
{
	Default();
	if(m_pEditor)
		m_pEditor->Accept();
}

void CStringEditView::OnItemChanged(NMHDR* pHeader, LRESULT* pResult)
{
	*pResult = 0;
	NMLISTVIEW* pChange = reinterpret_cast<NMLISTVIEW*>(pHeader);
	if(!(pChange->uOldState & LVIS_SELECTED) && (pChange->uNewState & LVIS_SELECTED))
	{
		InvalidateCell();
		m_bDrawSelection = true;
		m_nItem = pChange->iItem;
	}
}

void CStringEditView::OnHeaderChanged(NMHDR*, LRESULT* pResult)
{
	*pResult = 0;
	if(m_pEditor)
		m_pEditor->Accept();
	GetSelectionRect(m_SelectionRect);
}

bool CStringEditView::ShowContextMenu()
{
	CPoint Point;
	::GetCursorPos(&Point);
	CMenu* pMenu = m_ContextMenu.GetSubMenu(0);
	m_bContextMenu = true;
	pMenu->TrackPopupMenu(TPM_RIGHTBUTTON, Point.x, Point.y, GetParentFrame());
	m_bContextMenu = false;
	return true;
}

void CStringEditView::OnRButtonDown(UINT, CPoint Point)
{
	if(m_bContextMenu)
	{
		Default();
		return;
	}
	if(!m_pEditor || m_pEditor->Accept())
	{
		HitTestCell(Point);
		Default();
		ShowContextMenu();
	}
}

void CStringEditView::OnRButtonDblClk(UINT, CPoint Point)
{
	if(!m_pEditor || m_pEditor->Accept())
		HitTestCell(Point);
}

void CStringEditView::OnLButtonDown(UINT, CPoint Point)
{
	if(m_bContextMenu)
	{
		Default();
		return;
	}
	if(!m_pEditor || m_pEditor->Accept())
	{
		int nItem = m_nItem;
		int nSubItem = m_nSubItem;
		HitTestCell(Point);
		if(m_nItem == nItem && m_nSubItem == nSubItem)
			BeginEdit();
		else
			Default();
	}
}

void CStringEditView::OnLButtonDblClk(UINT, CPoint Point)
{
	if(!m_pEditor || m_pEditor->Accept())
	{
		HitTestCell(Point);
		BeginEdit();
	}
}

void CStringEditView::OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactivateView)
{
	if(bActivate)
		UpdateToolbars();
	CListView::OnActivateView(bActivate, pActivateView, pDeactivateView);
}

void CStringEditView::UpdateToolbars()
{
	CWinThread* pThread = AfxGetThread();
	if(pThread)
	{
		CMainFrame* pFrame = static_cast<CMainFrame*>(pThread->GetMainWnd());
		if(pFrame)
		{
			CStringEditDoc* pDocument = GetDocument();
			if(pDocument)
			{
				pFrame->GetSoundToolbar().Update(pDocument);
				pFrame->GetFilterToolbar().Update(pDocument);
			}
		}
	}
}

BOOL CStringEditView::PreCreateWindow(CREATESTRUCT& cs)
{
	return CListView::PreCreateWindow(cs);
}

BOOL CStringEditView::PreTranslateMessage(MSG* pMsg)
{
	return CListView::PreTranslateMessage(pMsg);
}

void CStringEditView::OnInitialUpdate()
{
	CListView::OnInitialUpdate();
	RebuildList();
}

void CStringEditView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	switch(lHint)
	{
	case UPDATEHINT_CLOSE:
		SaveColumns();
		break;
	case UPDATEHINT_REFILL:
		RebuildList();
		break;
	case UPDATEHINT_DIFFERENCE:
		m_bDifference = pHint != NULL;
		break;
	default:
		CListView::OnUpdate(pSender, lHint, pHint);
		break;
	}
}

void CStringEditView::HitTestCell(CPoint Point)
{
	LVHITTESTINFO Hit;
	Hit.pt = Point;
	int nItem = GetListCtrl().SubItemHitTest(&Hit);
	if(nItem >= 0 && (Hit.flags & LVHT_ONITEM))
	{
		if(m_nItem != nItem)
		{
			InvalidateCell();
			m_bDrawSelection = true;
		}
		else if(m_nSubItem != Hit.iSubItem)
		{
			InvalidateCell();
			CRect Rect;
			GetListCtrl().GetItemRect(nItem, &Rect, LVIR_BOUNDS);
			InvalidateRect(&Rect, FALSE);
			m_bDrawSelection = true;
		}
		m_nItem = nItem;
		m_nSubItem = Hit.iSubItem;
		return;
	}

	InvalidateCell();
	Invalidate();
	m_nItem = -1;
	m_nSubItem = -1;
}

void CStringEditView::GetSelectionRect(CRect& Rect)
{
	GetListCtrl().GetSubItemRect(m_nItem, m_nSubItem, LVIR_LABEL, Rect);
	if(!m_nSubItem)
		Rect.left = Rect.right - GetListCtrl().GetColumnWidth(0);
	Rect.InflateRect(3, 3);

	if(GetListCtrl().GetHeaderCtrl())
	{
		CRect Header;
		GetListCtrl().GetHeaderCtrl()->GetWindowRect(&Header);
		Rect.top = max(Header.Height() + 1, Rect.top);
		Rect.bottom = max(Header.Height() + 1, Rect.bottom);
	}
}

void CStringEditView::InvalidateCell()
{
	CRect Cell;
	GetListCtrl().GetSubItemRect(m_nItem, m_nSubItem, LVIR_LABEL, Cell);
	if(!m_nSubItem)
		Cell.left = Cell.right - GetListCtrl().GetColumnWidth(0);

	CRect Rect = Cell;
	Rect.InflateRect(3, 3);
	if(GetListCtrl().GetHeaderCtrl())
	{
		CRect Header;
		GetListCtrl().GetHeaderCtrl()->GetWindowRect(&Header);
		Rect.top = max(Header.Height() + 1, Rect.top);
		Rect.bottom = max(Header.Height() + 1, Rect.bottom);
	}
	InvalidateRect(&Rect, FALSE);

	CRect Client;
	GetClientRect(&Client);
	Client.top = Cell.bottom;
	Client.bottom = Cell.bottom + 1;
	InvalidateRect(&Client, FALSE);
}

void CStringEditView::ClearSortIndicator()
{
	if(GetListCtrl().GetHeaderCtrl())
	{
		HDITEM Item = { 0 };
		Item.mask = HDI_FORMAT;
		Item.fmt = HDF_STRING;
		GetListCtrl().GetHeaderCtrl()->SetItem(m_nSortColumn, &Item);
	}
}

int CALLBACK CStringEditView::CompareFunc(LPARAM lLeft, LPARAM lRight, LPARAM lView)
{
	SStringItem* pLeft = reinterpret_cast<SStringItem*>(lLeft);
	SStringItem* pRight = reinterpret_cast<SStringItem*>(lRight);
	CStringEditView* pView = reinterpret_cast<CStringEditView*>(lView);
	if(pLeft->m_sStringID.empty())
		return 1;
	if(pRight->m_sStringID.empty())
		return -1;
	if(pView->m_nSortColumn < 0)
		return 0;
	if(pView->m_nSortColumn == 0)
	{
		if(pView->m_bSortAscending)
			return LTStrICmp(pLeft->m_sStringID.c_str(), pRight->m_sStringID.c_str());
		else
			return LTStrICmp(pRight->m_sStringID.c_str(), pLeft->m_sStringID.c_str());
	}
	if(pView->m_nSortColumn > (int)pLeft->m_Values.size())
	{
#line 1292
		LTERROR("Sort column index too large");
		return 0;
	}
	int nColumn = pView->GetColumnIndex(pView->m_nSortColumn);
	if(nColumn < 0)
		return 0;
	return pView->m_bSortAscending ? LTStrICmp(pLeft->m_Values[nColumn].m_sValue.c_str(), pRight->m_Values[nColumn].m_sValue.c_str()) : LTStrICmp(pRight->m_Values[nColumn].m_sValue.c_str(), pLeft->m_Values[nColumn].m_sValue.c_str());
}

void CStringEditView::OnColumnClick(NMHDR* pHeader, LRESULT* pResult)
{
	*pResult = 0;
	if(m_pEditor)
		m_pEditor->Accept();
	ClearSortIndicator();
	NMLISTVIEW* pList = reinterpret_cast<NMLISTVIEW*>(pHeader);
	if(m_nSortColumn == pList->iSubItem)
		m_bSortAscending = !m_bSortAscending;
	else
		m_bSortAscending = true;
	m_nSortColumn = pList->iSubItem;
	GetListCtrl().SortItems(CompareFunc, reinterpret_cast<DWORD>(this));

	CHeaderCtrl* pHeaderCtrl = GetListCtrl().GetHeaderCtrl();
	if(!pHeaderCtrl)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = m_bSortAscending ? HDF_STRING | kHeaderSortUp : HDF_STRING | kHeaderSortDown;
	pHeaderCtrl->SetItem(m_nSortColumn, &Item);

	POSITION Position = GetListCtrl().GetFirstSelectedItemPosition();
	if(!Position)
	{
		m_nItem = -1;
		return;
	}
	m_nItem = GetListCtrl().GetNextSelectedItem(Position);
	GetListCtrl().EnsureVisible(m_nItem, FALSE);
}

void CStringEditView::ClearList()
{
	GetListCtrl().DeleteAllItems();
	while(GetListCtrl().DeleteColumn(1))
	{
	}

	if(m_pNewItem)
	{
		delete m_pNewItem;
		m_pNewItem = NULL;
	}

	m_nItem = -1;
	m_nSubItem = -1;
	m_FileEditor.Cancel();
	m_MultiEditor.Cancel();
	m_TextEditor.Cancel();
	m_EnumEditor.Cancel();
	m_pEditor = NULL;
}

void CStringEditView::SaveColumns()
{
	if(GetDocument() && !GetDocument()->m_StringItems.empty())
	{
		CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
		if(!pHeader)
			return;

		HDITEM Item;
		wchar_t wszName[256];
		Item.mask = HDI_WIDTH | HDI_TEXT | HDI_ORDER;
		Item.pszText = wszName;
		Item.cchTextMax = LTARRAYSIZE(wszName);
		for(int nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
		{
			pHeader->GetItem(nColumn, &Item);
			GetDocument()->m_Settings.WriteInteger(L"Header Width", Item.pszText, Item.cxy);
			GetDocument()->m_Settings.WriteInteger(L"Header Order", Item.pszText, Item.iOrder);
		}
	}
	ClearList();
}

namespace
{
	struct SHeaderOrder
	{
		SHeaderOrder(int nColumn, int nOrder) : m_nColumn(nColumn), m_nOrder(nOrder) {}
		bool operator<(const SHeaderOrder& Other) const { return m_nOrder < Other.m_nOrder; }

		int m_nColumn;
		int m_nOrder;
	};
}

bool CStringEditView::AddColumns()
{
#line 286
	LTASSERT(GetDocument(), "CStringEditView::AddColumns");
	if(!GetDocument())
		return false;

	m_ColumnNames.clear();
	m_ColumnIndices.clear();
	int nWidth = 150;
	if(GetDocument()->m_Settings.IsKey(L"Header Width", L"String ID"))
		nWidth = GetDocument()->m_Settings.ReadInteger(L"Header Width", L"String ID");
	GetListCtrl().SetColumnWidth(0, nWidth);

	for(uint32 nColumn = 0; nColumn < GetDocument()->m_Columns.size(); ++nColumn)
	{
		if(!(GetDocument()->m_Columns.begin() + nColumn)->m_bCompile)
		{
			m_ColumnIndices.push_back(-1);
			continue;
		}

		std::wstring sName((GetDocument()->m_Columns.begin() + nColumn)->m_sName);
		GetDocument()->GetLanguageName(sName);

		int nWidth = 150;
		if(GetDocument()->m_Settings.IsKey(L"Header Width", sName.c_str()))
			nWidth = GetDocument()->m_Settings.ReadInteger(L"Header Width", sName.c_str());
		m_ColumnIndices.push_back(GetListCtrl().InsertColumn(nColumn + 1, sName.c_str(), LVCFMT_LEFT, nWidth));
		m_ColumnNames.push_back(GetDocument()->m_Columns[nColumn].m_sName.c_str());
	}

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(pHeader)
	{
		int* pOrder = new int[pHeader->GetItemCount()];
		std::vector<SHeaderOrder> Order;
		for(int nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
		{
			wchar_t wszName[256];
			HDITEM Item;
			Item.mask = HDI_TEXT;
			Item.pszText = wszName;
			Item.cchTextMax = LTARRAYSIZE(wszName);
			pHeader->GetItem(nColumn, &Item);
			bool bHasOrder = GetDocument()->m_Settings.IsKey(L"Header Order", wszName);
			if(bHasOrder)
				Order.push_back(SHeaderOrder(nColumn, GetDocument()->m_Settings.ReadInteger(L"Header Order", wszName)));
			else
				Order.push_back(SHeaderOrder(nColumn, pHeader->GetItemCount()));
		}
		std::sort(Order.begin(), Order.end());
		for(int nColumn = 0; nColumn < pHeader->GetItemCount(); ++nColumn)
			pOrder[nColumn] = Order[nColumn].m_nColumn;
		pHeader->SetOrderArray(pHeader->GetItemCount(), pOrder);
		delete[] pOrder;
	}
	return true;
}

bool CStringEditView::AddNewItem()
{
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
		return false;

	m_pNewItem = new SStringItem(pDocument->m_nNextID++, L"");
	if(!m_pNewItem)
		return false;

	m_pNewItem->m_Values.insert(m_pNewItem->m_Values.begin(), pDocument->m_Columns.size(), SStringValue());
	int nItem = GetListCtrl().InsertItem(GetListCtrl().GetItemCount(), L"");
	if(nItem == -1)
		return false;

	GetListCtrl().SetItemData(nItem, (DWORD_PTR)m_pNewItem);
	return true;
}

bool CStringEditView::AddItems()
{
	CWaitCursor Wait;
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
	{
#line 370
		LTASSERT(pDocument, "CStringEditView::AddItems");
		return false;
	}
	for(TStringItemMap::iterator it = pDocument->m_StringItems.begin(); it != GetDocument()->m_StringItems.end(); ++it)
	{
		SStringItem* pItem = it->second;
		if(!pItem)
		{
#line 381
			LTERROR("NULL string item in list");
		}
		else if(pDocument->MatchFilterCriteria(pItem))
		{
			int nItem = GetListCtrl().InsertItem(GetListCtrl().GetItemCount(), pItem->m_sStringID.c_str());
			if(nItem < 0)
			{
#line 393
				LTERROR("Failed to insert item into list control");
			}
			else
			{
				GetListCtrl().SetItem(nItem, 0, LVIF_PARAM, NULL, 0, 0, 0, reinterpret_cast<LPARAM>(pItem));
				for(uint32 nColumn = 0; nColumn < pItem->m_Values.size(); ++nColumn)
					GetListCtrl().SetItemText(nItem, nColumn + 1, pItem->m_Values[nColumn].m_sValue.c_str());
			}
		}
	}
	AddNewItem();
	ClearSortIndicator();
	m_nSortColumn = 0;
	m_bSortAscending = true;
	GetListCtrl().SortItems(CompareFunc, reinterpret_cast<DWORD>(this));
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = m_bSortAscending ? HDF_STRING | kHeaderSortUp : HDF_STRING | kHeaderSortDown;
	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(pHeader)
		pHeader->SetItem(m_nSortColumn, &Item);
	return true;
}

void CStringEditView::RebuildList()
{
	ClearList();
	LockWindowUpdate();
	AddColumns();
	AddItems();
	UnlockWindowUpdate();
	CWinThread* pThread = AfxGetThread();
	if(pThread)
	{
		CMainFrame* pFrame = static_cast<CMainFrame*>(pThread->GetMainWnd());
		if(pFrame)
		{
			CStringEditDoc* pDocument = GetDocument();
			if(pDocument)
			{
				pFrame->GetSoundToolbar().Update(pDocument);
				pFrame->GetFilterToolbar().Update(pDocument);
			}
		}
	}
}

namespace
{
	class CEditContext : public ILTRefCount
	{
	public:
		CEditContext(int nItem, int nSubItem, CStringEditView* pView) :
			m_nItem(nItem), m_nSubItem(nSubItem), m_pView(pView) {}

		int m_nItem;
		int m_nSubItem;
		CStringEditView* m_pView;

	private:
		virtual void Free() { delete this; }
	};
}

static COLORREF Darken(int amount, COLORREF color)
{
	int r = MulDiv(GetRValue(color), 255 - amount, 255);
	int g = MulDiv(GetGValue(color), 255 - amount, 255);
	int b = MulDiv(GetBValue(color), 255 - amount, 255);
	return RGB(r, g, b);
}

static COLORREF Lighten(int amount, COLORREF color)
{
	int r = GetRValue(color) + MulDiv(255 - GetRValue(color), amount, 255);
	int g = GetGValue(color) + MulDiv(255 - GetGValue(color), amount, 255);
	int b = GetBValue(color) + MulDiv(255 - GetBValue(color), amount, 255);
	return RGB(r, g, b);
}

IStringEditViewEdit* CStringEditView::GetEditor(int nSubItem)
{
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
		return NULL;

	if(!nSubItem)
	{
		m_TextEditor.SetOptions(L"Max=64");
		return &m_TextEditor;
	}

	int nColumn = GetColumnIndex(nSubItem);
	if(nColumn < 0 || nColumn >= static_cast<int>(pDocument->m_Columns.size()))
		return NULL;

	switch(pDocument->m_Columns[nColumn].m_eType)
	{
	case SStringColumn::TYPE_TEXT:
		m_TextEditor.SetOptions(pDocument->m_Columns[nColumn].m_sData.c_str());
		return &m_TextEditor;
	case SStringColumn::TYPE_MEMO:
		m_MultiEditor.SetOptions(pDocument->m_Columns[nColumn].m_sData.c_str());
		return &m_MultiEditor;
	case SStringColumn::TYPE_ENUM:
		m_EnumEditor.SetOptions(pDocument->m_Columns[nColumn].m_sData.c_str());
		return &m_EnumEditor;
	case SStringColumn::TYPE_FILE:
		m_FileEditor.SetOptions(pDocument->m_Columns[nColumn].m_sData.c_str());
		return &m_FileEditor;
	case SStringColumn::TYPE_SOUND:
		m_FileEditor.SetOptions(pDocument->m_Columns[nColumn].m_sData.c_str());
		return &m_FileEditor;
	}
	return NULL;
}

void CStringEditView::BeginEdit()
{
	if(m_nItem == -1)
		return;
	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONEXCLAMATION, 189, 190) == IDYES)
		{
			CStringEditDoc* pDocument = GetDocument();
			if(pDocument)
			{
				theApp.PumpMessages();
				theApp.OpenDocumentFile(pDocument->GetPathName());
			}
		}
		return;
	}

	IStringEditViewEdit* pEditor = GetEditor(m_nSubItem);
	if(!pEditor)
		return;

	CRect Rect;
	GetListCtrl().GetSubItemRect(m_nItem, m_nSubItem, LVIR_LABEL, Rect);
	if(!m_nSubItem)
		Rect.left = Rect.right - GetListCtrl().GetColumnWidth(0);
	Rect.InflateRect(-1, -1);
	ClientToScreen(&Rect);

	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	int nColumn = GetColumnIndex(m_nSubItem);
	std::wstring sText(m_nSubItem == 0 ? pItem->m_sStringID : pItem->m_Values[nColumn].m_sValue);
	pEditor->Show(&Rect, sText, EditChangeCallback, new CEditContext(m_nItem, m_nSubItem, this));
	m_pEditor = pEditor;
	DrawEditorBackground();
}

void CStringEditView::MarkItemModified(const SStringItem* pItem)
{
	CStringEditDoc* pDocument = GetDocument();
	if(pDocument)
	{
		for(uint32 nColumn = 0; nColumn < pItem->m_Values.size(); ++nColumn)
		{
			if(!pItem->m_Values[nColumn].m_sValue.empty())
			{
				pDocument->m_Columns[nColumn].m_bModified = true;
				pDocument->SetModifiedFlag();
			}
		}
	}
}

bool CStringEditView::EditChangeCallback(const wchar_t* wszText, ILTRefCount* pRef)
{
	CEditContext* pContext = static_cast<CEditContext*>(pRef);
	if(!pContext || !pContext->m_pView)
	{
#line 1436
		LTERROR("Unexpected");
		return true;
	}

	CStringEditDoc* pDocument = pContext->m_pView->GetDocument();
	if(!pDocument)
		return true;
	if(pContext->m_pView->GetListCtrl().GetItemCount() <= pContext->m_nItem)
		return true;
	SStringItem* pItem = (SStringItem*)pContext->m_pView->GetListCtrl().GetItemData(pContext->m_nItem);
	if(!pItem)
		return true;

	if(pContext->m_nSubItem == 0)
	{
		if((!pItem->m_sStringID.empty() || *wszText) && !LTStrEquals(pItem->m_sStringID.c_str(), wszText))
		{
			if(!pDocument->IsValidStringID(wszText))
			{
				static wchar_t s_wszValidChars[] =
				{
					L'!', L'@', L'#', L'$', L'%', L'^', L'*', L'(', L')', L'_', L'-', L'+', L'=', L'[', L']', L'{', L'}', L'<', L'>', L'.', L'?', L'|'
				};

				CString sSymbols;
				for(uint32 nChar = 0; nChar < LTARRAYSIZE(s_wszValidChars); ++nChar)
					sSymbols += s_wszValidChars[nChar];
				CMFCUtil::MessageBox(pContext->m_pView, MB_ICONERROR, 141, 140, sSymbols);
				pContext->m_pView->GetListCtrl().SetSelectionMark(pContext->m_nItem);
				pContext->m_pView->m_nItem = pContext->m_nItem;
				pContext->m_pView->m_nSubItem = pContext->m_nSubItem;
				return false;
			}
			if(!pDocument->IsUniqueStringID(wszText))
			{
				CMFCUtil::MessageBox(pContext->m_pView, MB_ICONERROR, 143, 142, wszText);
				pContext->m_pView->GetListCtrl().SetSelectionMark(pContext->m_nItem);
				pContext->m_pView->m_nItem = pContext->m_nItem;
				pContext->m_pView->m_nSubItem = pContext->m_nSubItem;
				return false;
			}

			pDocument->OnStringIDChange(pItem, pItem->m_sStringID.c_str(), wszText);
			if(pItem->m_sStringID.empty())
			{
				pDocument->InsertStringItem(pItem, wszText);
				pContext->m_pView->AddNewItem();
				pContext->m_pView->ClearSortIndicator();
				pContext->m_pView->m_nSortColumn = -1;
			}
			else
				pItem->m_sStringID = wszText;
			pContext->m_pView->MarkItemModified(pItem);
		}
	}
	else
	{
		int nColumn = pContext->m_pView->GetColumnIndex(pContext->m_nSubItem);
		if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size())
		{
			if(!LTStrEquals(pItem->m_Values[nColumn].m_sValue.c_str(), wszText))
			{
				pItem->m_Values[nColumn] = wszText;
				pDocument->m_Columns[nColumn].m_bModified = true;
				pDocument->SetModifiedFlag();
			}
		}
	}

	pContext->m_pView->m_pEditor = NULL;
	pContext->m_pView->Invalidate(FALSE);
	pContext->m_pView->SetFocus();
	AfxGetMainWnd()->DrawMenuBar();
	return true;
}

bool CStringEditView::GetListExtent(CPoint& Extent)
{
	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return false;

	CRect HeaderRect;
	CRect ItemRect;
	int nColumn = pHeader->GetItemCount() - 1;
	if(nColumn < 0)
		Extent.x = 0;
	else
	{
		pHeader->GetItemRect(pHeader->OrderToIndex(nColumn), &HeaderRect);
		Extent.x = HeaderRect.right;
	}

	int nItem = GetListCtrl().GetItemCount() - 1;
	if(nItem < 0)
		Extent.y = 0;
	else
	{
		GetListCtrl().GetItemRect(nItem, &ItemRect, LVIR_BOUNDS);
		Extent.y = ItemRect.bottom;
	}
	return true;
}

void CStringEditView::DrawEditorBackground()
{
	if(!m_pEditor)
		return;

	HDC hDC = ::GetDC(GetSafeHwnd());
	CRect Cell;
	GetListCtrl().GetSubItemRect(m_nItem, m_nSubItem, LVIR_LABEL, Cell);
	if(!m_nSubItem)
		Cell.left = Cell.right - GetListCtrl().GetColumnWidth(0);
	Cell.InflateRect(1, 1);
	CRect Clip = Cell;
	if(GetListCtrl().GetHeaderCtrl())
	{
		CRect Header;
		GetListCtrl().GetHeaderCtrl()->GetWindowRect(&Header);
		Clip.top = max(Header.Height() + 1, Clip.top);
		Clip.bottom = max(Header.Height() + 1, Clip.bottom);
	}
	CRect Rect = Clip;
	Rect.InflateRect(-2, -2);
	::FillRect(hDC, &Rect, GetSysColorBrush(COLOR_WINDOW));
	::ReleaseDC(GetSafeHwnd(), hDC);
}

void CStringEditView::DrawSelection()
{
	if(m_nItem < 0)
		return;

	HDC hDC = ::GetDC(GetSafeHwnd());
	SStringItem* pItem = NULL;
	if(m_nItem >= 0 && GetListCtrl().GetItemCount() > m_nItem)
		pItem = (SStringItem*)GetListCtrl().GetItemData(m_nItem);

	int nRowPenStyle = PS_SOLID;
	if(pItem && pItem->m_sStringID.empty())
		nRowPenStyle = PS_DOT;
	CPen CellPen(PS_SOLID, 2, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
	HGDIOBJ hOldBrush = ::SelectObject(hDC, GetStockObject(NULL_BRUSH));
	HGDIOBJ hOldPen = ::SelectObject(hDC, CellPen);
	CRect Cell;
	GetListCtrl().GetSubItemRect(m_nItem, m_nSubItem, LVIR_LABEL, Cell);
	if(!m_nSubItem)
		Cell.left = Cell.right - GetListCtrl().GetColumnWidth(0);
	Cell.InflateRect(1, 1);
	--Cell.right;
	++Cell.left;
	++Cell.top;
	CRect Clip = Cell;
	if(GetListCtrl().GetHeaderCtrl())
	{
		CRect Header;
		GetListCtrl().GetHeaderCtrl()->GetWindowRect(&Header);
		Clip.top = max(Header.Height() + 1, Clip.top);
		Clip.bottom = max(Header.Height() + 1, Clip.bottom);
	}

	{
		CPen RowPen(nRowPenStyle, 1, Darken(40, GetSysColor(COLOR_HIGHLIGHT)));
		HGDIOBJ hCellPen = ::SelectObject(hDC, RowPen);
		CRect Row;
		GetListCtrl().GetItemRect(m_nItem, &Row, LVIR_BOUNDS);
		CRect RowClip = Row;
		if(GetListCtrl().GetHeaderCtrl())
		{
			CRect Header;
			GetListCtrl().GetHeaderCtrl()->GetWindowRect(&Header);
			RowClip.top = max(Header.Height() + 1, RowClip.top);
			RowClip.bottom = max(Header.Height() + 1, RowClip.bottom);
		}
		CPoint Extent;
		GetListExtent(Extent);
		RowClip.right = RowClip.left + Extent.x;
		if(RowClip.top == Row.top)
		{
			MoveToEx(hDC, RowClip.left, RowClip.top, NULL);
			LineTo(hDC, RowClip.right, RowClip.top);
		}
		if(RowClip.bottom == Row.bottom)
		{
			MoveToEx(hDC, RowClip.left, RowClip.bottom, NULL);
			LineTo(hDC, RowClip.right, RowClip.bottom);
		}
		::SelectObject(hDC, hCellPen);
	}

	if(Clip.top != Clip.bottom && Clip.left != Clip.right)
	{
		if(Clip.top == Cell.top)
		{
			MoveToEx(hDC, Clip.left - 2, Clip.top, NULL);
			LineTo(hDC, Clip.right, Clip.top);
		}
		if(Clip.bottom == Cell.bottom)
		{
			MoveToEx(hDC, Clip.left, Clip.bottom, NULL);
			LineTo(hDC, Clip.right, Clip.bottom);
		}
		if(Clip.left == Cell.left)
		{
			MoveToEx(hDC, Clip.left, Clip.top, NULL);
			LineTo(hDC, Clip.left, Clip.bottom);
		}
		if(Clip.right == Cell.right)
		{
			MoveToEx(hDC, Clip.right, Clip.top, NULL);
			LineTo(hDC, Clip.right, Clip.bottom);
		}
	}
	::SelectObject(hDC, hOldPen);
	::SelectObject(hDC, hOldBrush);
	::ReleaseDC(GetSafeHwnd(), hDC);
}

void CStringEditView::OnCustomDraw(NMHDR* pHeader, LRESULT* pResult)
{
	*pResult = 0;
	NMCUSTOMDRAW* pDraw = reinterpret_cast<NMCUSTOMDRAW*>(pHeader);
	switch(pDraw->dwDrawStage)
	{
	case CDDS_PREPAINT:
		{
			CRect Client;
			GetClientRect(&Client);
			CPoint Extent;
			GetListExtent(Extent);
			CRect Right(Extent.x, 0, Client.right, Extent.y);
			::FillRect(pDraw->hdc, &Right, GetSysColorBrush(COLOR_WINDOW));
			CRect Bottom(0, Extent.y, Client.right, Client.bottom);
			::FillRect(pDraw->hdc, &Bottom, GetSysColorBrush(COLOR_WINDOW));
			DrawSelection();
		}
		break;
	}
}

void CStringEditView::UpdateDifferenceStatus()
{
	if(m_bDifference)
	{
		SStringItem* pItem = NULL;
		if(m_nItem >= 0 && GetListCtrl().GetItemCount() > m_nItem)
			pItem = (SStringItem*)GetListCtrl().GetItemData(m_nItem);
		if(!pItem)
		{
			((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"");
			return;
		}

		if(m_nSubItem == 0)
		{
			switch(pItem->m_nState)
			{
			case ITEMSTATE_NORMAL:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"Normal");
				break;
			case ITEMSTATE_DELETED:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"Deleted");
				break;
			case ITEMSTATE_NEW:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"New");
				break;
			default:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"");
				break;
			}
		}
		else
		{
			switch(pItem->m_Values[GetColumnIndex(m_nSubItem)].m_nState)
			{
			case STRINGSTATE_NORMAL:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"Normal");
				break;
			case STRINGSTATE_DELETED:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"Deleted");
				break;
			case STRINGSTATE_CHANGED:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"Modified");
				break;
			case STRINGSTATE_ADDED:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"New");
				break;
			case STRINGSTATE_NONE:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"Blank");
				break;
			default:
				((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"");
				break;
			}
		}
	}
	else
		((CMainFrame*)AfxGetMainWnd())->SetStatusBarText(180, L"");
}

void CStringEditView::OnPaint()
{
	CListView::OnPaint();
	if(m_bDrawSelection && m_nItem != -1 && m_nSubItem != -1)
	{
		DrawSelection();
		DrawEditorBackground();
		UpdateDifferenceStatus();
	}
}

void CStringEditView::DrawItem(LPDRAWITEMSTRUCT pDraw)
{
	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return;

	int nSavedDC = SaveDC(pDraw->hDC);
	CRect Text;
	CopyRect(&Text, &pDraw->rcItem);
	SetBkMode(pDraw->hDC, OPAQUE);

	SStringItem* pItem = (SStringItem*)pDraw->itemData;
	bool bColumnState = m_bDifference;
	if(m_bDifference)
	{
		switch(pItem->m_nState)
		{
		case ITEMSTATE_NORMAL:
			SetTextColor(pDraw->hDC, GetSysColor(COLOR_WINDOWTEXT));
			break;
		case ITEMSTATE_NEW:
			SetTextColor(pDraw->hDC, RGB(0, 128, 0));
			bColumnState = false;
			break;
		case ITEMSTATE_DELETED:
			SetTextColor(pDraw->hDC, RGB(255, 0, 0));
			bColumnState = false;
			break;
		}
	}
	else
		SetTextColor(pDraw->hDC, GetSysColor(COLOR_WINDOWTEXT));

	for(int nOrder = 0; nOrder < pHeader->GetItemCount(); ++nOrder)
	{
		int nSubItem = pHeader->OrderToIndex(nOrder);
		int nColumn = GetColumnIndex(nSubItem);
		if(m_bDifference && bColumnState)
		{
			if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size())
			{
				switch(pItem->m_Values[nColumn].m_nState)
				{
				case STRINGSTATE_NORMAL:
					SetTextColor(pDraw->hDC, GetSysColor(COLOR_WINDOWTEXT));
					break;
				case STRINGSTATE_CHANGED:
					SetTextColor(pDraw->hDC, RGB(0, 0, 255));
					break;
				case STRINGSTATE_DELETED:
					SetTextColor(pDraw->hDC, RGB(255, 0, 0));
					break;
				case STRINGSTATE_ADDED:
					SetTextColor(pDraw->hDC, RGB(0, 128, 0));
					break;
				}
			}
		}

		CRect Header;
		pHeader->GetItemRect(nSubItem, &Header);
		CRect Cell(Header);
		Cell.top = pDraw->rcItem.top;
		Cell.bottom = pDraw->rcItem.bottom;
		Cell.OffsetRect(pDraw->rcItem.left, 0);

		SStringColumn::EType eType = SStringColumn::TYPE_TEXT;
		if(nColumn >= 0 && nColumn < (int)GetDocument()->m_Columns.size())
			eType = GetDocument()->m_Columns[nColumn].m_eType;

		SetBkColor(pDraw->hDC, GetSysColor(COLOR_WINDOW));

		COLORREF Grid;
		if(pDraw->itemState & ODS_SELECTED)
			Grid = Darken(40, GetSysColor(COLOR_HIGHLIGHT));
		else
			Grid = GetSysColor(COLOR_3DLIGHT);
		int nStyle = PS_SOLID;
		if(pItem && pItem->m_sStringID.empty())
			nStyle = PS_DOT;
		if(pItem && pItem->m_sStringID.empty())
		{
			COLORREF Background = GetSysColor(COLOR_WINDOW);
			if(pDraw->itemState & ODS_SELECTED)
				Background = Lighten(200, GetSysColor(COLOR_HIGHLIGHT));
			else if(nSubItem == m_nSortColumn)
				Background = Darken(10, GetSysColor(COLOR_WINDOW));

			CPen Pen(PS_SOLID, 1, Background);
			HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, Pen);
			MoveToEx(pDraw->hDC, Cell.left - 1, Cell.top, NULL);
			LineTo(pDraw->hDC, Cell.right - 1, Cell.top);
			MoveToEx(pDraw->hDC, Cell.left - 1, Cell.bottom, NULL);
			LineTo(pDraw->hDC, Cell.right - 1, Cell.bottom);
			MoveToEx(pDraw->hDC, Cell.right - 1, Cell.top, NULL);
			LineTo(pDraw->hDC, Cell.right - 1, Cell.bottom);
			MoveToEx(pDraw->hDC, Cell.left - 1, Cell.top, NULL);
			LineTo(pDraw->hDC, Cell.left - 1, Cell.bottom);
			::SelectObject(pDraw->hDC, hOldPen);
		}

		{
			CPen Pen(nStyle, 1, Grid);
			HGDIOBJ hOldPen = ::SelectObject(pDraw->hDC, Pen);
			MoveToEx(pDraw->hDC, Cell.left - 1, Cell.top, NULL);
			LineTo(pDraw->hDC, Cell.right - 1, Cell.top);
			MoveToEx(pDraw->hDC, Cell.left - 1, Cell.bottom, NULL);
			LineTo(pDraw->hDC, Cell.right - 1, Cell.bottom);
			MoveToEx(pDraw->hDC, Cell.right - 1, Cell.top, NULL);
			LineTo(pDraw->hDC, Cell.right - 1, Cell.bottom);
			MoveToEx(pDraw->hDC, Cell.left - 1, Cell.top, NULL);
			LineTo(pDraw->hDC, Cell.left - 1, Cell.bottom);
			::SelectObject(pDraw->hDC, hOldPen);
		}

		CRect Inner = Cell;
		Inner.top += 1;
		Inner.right -= 1;
		if(pDraw->itemState & ODS_SELECTED)
		{
			COLORREF Background = Lighten(200, GetSysColor(COLOR_HIGHLIGHT));
			CBrush Brush(Background);
			::FillRect(pDraw->hDC, &Inner, Brush);
			SetBkColor(pDraw->hDC, Background);
		}
		else if(nSubItem == m_nSortColumn)
		{
			CBrush Brush(Darken(10, GetSysColor(COLOR_WINDOW)));
			::FillRect(pDraw->hDC, &Inner, Brush);
			SetBkColor(pDraw->hDC, Darken(10, GetSysColor(COLOR_WINDOW)));
		}
		else
		{
			::FillRect(pDraw->hDC, &Inner, GetSysColorBrush(COLOR_WINDOW));
			SetBkColor(pDraw->hDC, GetSysColor(COLOR_WINDOW));
		}

		if(pItem)
		{
			Text = Inner;
			Text.InflateRect(-6, 0);
			Text.right += 2;

			UINT nFormat = DT_SINGLELINE | DT_VCENTER;
			switch(eType)
			{
			case SStringColumn::TYPE_TEXT:
			case SStringColumn::TYPE_MEMO:
			case SStringColumn::TYPE_ENUM:
				nFormat |= DT_END_ELLIPSIS;
				break;
			case SStringColumn::TYPE_FILE:
			case SStringColumn::TYPE_SOUND:
				nFormat |= DT_PATH_ELLIPSIS;
				break;
			}

			if(nSubItem == 0)
				::DrawText(pDraw->hDC, pItem->m_sStringID.c_str(), -1, &Text, nFormat);
			else if(nColumn < (int)pItem->m_Values.size())
			{
				CString sText(pItem->m_Values[nColumn].m_sValue.c_str());
				sText.Replace(L'\n', L'\xb6');
				sText.Replace(L'\r', L'\xb6');
				::DrawText(pDraw->hDC, sText, -1, &Text, nFormat);
			}
		}
	}

	if(pDraw->itemState & ODS_SELECTED)
		m_bDrawSelection = true;

	RestoreDC(pDraw->hDC, nSavedDC);
}

bool CStringEditView::GetMonitorInfoFromPoint(MONITORINFO* pMonitorInfo, POINT Point) const
{
	HMONITOR hMonitor = MonitorFromPoint(Point, MONITOR_DEFAULTTONEAREST);
	pMonitorInfo->cbSize = sizeof(MONITORINFO);
	return GetMonitorInfo(hMonitor, pMonitorInfo) ? true : false;
}

int CStringEditView::OnToolHitTest(CPoint Point, TOOLINFO* pToolInfo) const
{
	LVHITTESTINFO Hit;
	Hit.pt = Point;
	int nItem = GetListCtrl().SubItemHitTest(&Hit);
	if(nItem < 0 || !(Hit.flags & LVHT_ONITEM))
		return -1;

	int nColumns = 1;
	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(pHeader)
		nColumns = pHeader->GetItemCount();
	GetClientRect(&pToolInfo->rect);
	pToolInfo->hwnd = GetSafeHwnd();
	pToolInfo->uId = (UINT)(nItem * nColumns + Hit.iSubItem);
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(nItem));
	if(!pItem)
		return -1;
	if(Hit.iSubItem == 0)
	{
		size_t nLength = pItem->m_sStringID.size() + 1;
		pToolInfo->lpszText = static_cast<wchar_t*>(malloc(nLength * sizeof(wchar_t)));
		LTStrCpy(pToolInfo->lpszText, pItem->m_sStringID.c_str(), nLength);
	}
	else
	{
		int nColumn = GetColumnIndex(Hit.iSubItem);
		size_t nLength = LTStrLen(pItem->m_Values[nColumn].m_sValue.c_str()) + 1;
		pToolInfo->lpszText = (wchar_t*)malloc(nLength * sizeof(wchar_t));
		if(nColumn != -1)
			LTStrCpy(pToolInfo->lpszText, pItem->m_Values[nColumn].m_sValue.c_str(), nLength);
	}

	CToolTipCtrl* pToolTip = AfxGetModuleThreadState()->m_pToolTip;
	if(pToolTip)
	{
		CRect WorkArea;
		SystemParametersInfo(SPI_GETWORKAREA, 0, &WorkArea, 0);
		CPoint Screen(Point);
		ClientToScreen(&Screen);
		MONITORINFO Monitor;
		if(GetMonitorInfoFromPoint(&Monitor, Screen))
			CopyRect(&WorkArea, &Monitor.rcWork);
		pToolTip->SetMaxTipWidth(WorkArea.Width() - 10);
		pToolTip->SetDelayTime(TTDT_AUTOPOP, 30528);
	}
	return pToolInfo->uId;
}

void CStringEditView::OnKeyDownList(NMHDR* pHeader, LRESULT* pResult)
{
	*pResult = 0;
	switch(reinterpret_cast<NMLVKEYDOWN*>(pHeader)->wVKey)
	{
	case VK_RETURN:
		BeginEdit();
		break;

	case VK_LEFT:
		{
			InvalidateCell();
			m_bDrawSelection = true;
			int* pOrder = new int[GetListCtrl().GetHeaderCtrl()->GetItemCount()];
			GetListCtrl().GetHeaderCtrl()->GetOrderArray(pOrder, GetListCtrl().GetHeaderCtrl()->GetItemCount());
			int nOrder;
			for(nOrder = 0; nOrder < GetListCtrl().GetHeaderCtrl()->GetItemCount(); ++nOrder)
			{
				if(pOrder[nOrder] == m_nSubItem)
					break;
			}
			m_nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(LTMAX(0, nOrder - 1));
			delete [] pOrder;
			*pResult = 1;
		}
		break;

	case VK_RIGHT:
		{
			InvalidateCell();
			m_bDrawSelection = true;
			int* pOrder = new int[GetListCtrl().GetHeaderCtrl()->GetItemCount()];
			GetListCtrl().GetHeaderCtrl()->GetOrderArray(pOrder, GetListCtrl().GetHeaderCtrl()->GetItemCount());
			int nOrder;
			for(nOrder = 0; nOrder < GetListCtrl().GetHeaderCtrl()->GetItemCount(); ++nOrder)
			{
				if(pOrder[nOrder] == m_nSubItem)
					break;
			}
			m_nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(LTMIN(GetListCtrl().GetHeaderCtrl()->GetItemCount() - 1, nOrder + 1));
			delete [] pOrder;
			*pResult = 1;
		}
		break;
	}
}

void CStringEditView::OnEditCut()
{
	if(m_nItem == -1)
		return;
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
		return;
	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(nSubItem && nColumn >= 0 && nColumn < static_cast<int>(pItem->m_Values.size()))
	{
		if(!pItem->m_Values[nColumn].m_sValue.empty())
		{
			SetClipboardText(pItem->m_Values[nColumn].m_sValue.c_str());
			pItem->m_Values[nColumn].m_sValue.clear();
			InvalidateCell();
		}
	}
}

void CStringEditView::OnUpdateEditCut(CCmdUI* pCmdUI)
{
	if(theApp.m_bReadOnly)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(!nSubItem)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size() && pItem->m_Values[nColumn].m_sValue.empty())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CStringEditView::OnEditCopy()
{
	if(m_nItem == -1)
		return;
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
		return;
	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(nSubItem == 0 && !pItem->m_sStringID.empty())
	{
		SetClipboardText(pItem->m_sStringID.c_str());
		return;
	}
	if(nColumn >= 0 && nColumn < static_cast<int>(pItem->m_Values.size()) && !pItem->m_Values[nColumn].m_sValue.empty())
		SetClipboardText(pItem->m_Values[nColumn].m_sValue.c_str());
}

void CStringEditView::OnUpdateEditCopy(CCmdUI* pCmdUI)
{
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(!nSubItem && pItem->m_sStringID.empty())
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size() && pItem->m_Values[nColumn].m_sValue.empty())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CStringEditView::OnEditPaste()
{
	if(m_nItem == -1)
		return;
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
		return;
	std::wstring sText;
	if(!GetClipboardText(sText))
		return;

	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONEXCLAMATION, 189, 190) == IDYES)
		{
			CStringEditDoc* pDocument = GetDocument();
			if(pDocument)
			{
				theApp.PumpMessages();
				theApp.OpenDocumentFile(pDocument->GetPathName());
			}
		}
		return;
	}

	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(nSubItem == 0)
	{
		if((!pItem->m_sStringID.empty() || *sText.c_str()) && !LTStrEquals(pItem->m_sStringID.c_str(), sText.c_str()))
		{
			if(!GetDocument()->IsValidStringID(sText.c_str()))
			{
				static wchar_t s_wszValidChars[] =
				{
					L'!', L'@', L'#', L'$', L'%', L'^', L'*', L'(', L')', L'_', L'-', L'+', L'=', L'[', L']', L'{', L'}', L'<', L'>', L'.', L'?', L'|'
				};

				CString sSymbols;
				for(uint32 nChar = 0; nChar < LTARRAYSIZE(s_wszValidChars); ++nChar)
					sSymbols += s_wszValidChars[nChar];
				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 141, 140, sSymbols);
				return;
			}
			if(!GetDocument()->IsUniqueStringID(sText.c_str()))
			{
				CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 143, 142, sText.c_str());
				return;
			}

			GetDocument()->OnStringIDChange(pItem, pItem->m_sStringID.c_str(), sText.c_str());
			if(pItem->m_sStringID.empty())
			{
				GetDocument()->InsertStringItem(pItem, sText.c_str());
				AddNewItem();
				ClearSortIndicator();
				m_nSortColumn = -1;
			}
			else
				pItem->m_sStringID = sText;
			MarkItemModified(pItem);
		}
	}
	else
	{
		if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size())
		{
			if(!LTStrEquals(pItem->m_Values[nColumn].m_sValue.c_str(), sText.c_str()))
			{
				pItem->m_Values[nColumn].m_sValue = sText;
				GetDocument()->m_Columns[nColumn].m_bModified = true;
				GetDocument()->SetModifiedFlag();
			}
		}
	}
	InvalidateCell();
}

void CStringEditView::OnUpdateEditPaste(CCmdUI* pCmdUI)
{
	if(m_nItem == -1)
		pCmdUI->Enable(FALSE);
	else if(!GetDocument())
		pCmdUI->Enable(FALSE);
	else if(!GetListCtrl().GetItemData(m_nItem))
		pCmdUI->Enable(FALSE);
	else if(!IsClipboardTextAvailable())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CStringEditView::OnDeleteCell()
{
	if(m_nItem == -1)
		return;
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
		return;
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
		return;
	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONEXCLAMATION, 189, 190) == IDYES)
		{
			theApp.PumpMessages();
			theApp.OpenDocumentFile(pDocument->GetPathName());
		}
		return;
	}

	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(nSubItem && nColumn >= 0 && nColumn < static_cast<int>(pItem->m_Values.size()) &&
		!pItem->m_Values[nColumn].m_sValue.empty())
	{
		pItem->m_Values[nColumn].m_sValue.clear();
		pDocument->m_Columns[nColumn].m_bModified = true;
		pDocument->SetModifiedFlag();
		InvalidateCell();
	}
}

void CStringEditView::OnUpdateDeleteCell(CCmdUI* pCmdUI)
{
	if(m_nItem == -1)
		pCmdUI->Enable(FALSE);
	else if(!GetDocument())
		pCmdUI->Enable(FALSE);
	else if(!GetListCtrl().GetItemData(m_nItem))
		pCmdUI->Enable(FALSE);
	else if(!m_nSubItem)
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CStringEditView::OnDeleteRow()
{
	if(m_nItem == -1)
		return;
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
		return;
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem || pItem->m_sStringID.empty())
		return;
	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONEXCLAMATION, 189, 190) == IDYES)
		{
			theApp.PumpMessages();
			theApp.OpenDocumentFile(pDocument->GetPathName());
		}
		return;
	}
	if(CMFCUtil::MessageBox(GetParentFrame(), MB_YESNO | MB_ICONQUESTION, 144, 145, pItem->m_sStringID.c_str()) == IDNO)
		return;
	if(pDocument->DeleteStringItem(pItem))
	{
		GetListCtrl().DeleteItem(m_nItem);
		GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED);
		GetListCtrl().SetItemState(m_nItem, LVIS_SELECTED, LVIS_SELECTED);
	}
}

void CStringEditView::OnInsertRow()
{
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
		return;
	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONEXCLAMATION, 189, 190) == IDYES)
		{
			theApp.PumpMessages();
			theApp.OpenDocumentFile(pDocument->GetPathName());
		}
		return;
	}
	m_nItem = GetListCtrl().GetItemCount() - 1;
	m_nSubItem = 0;
	m_bDrawSelection = true;
	GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED);
	GetListCtrl().SetItemState(m_nItem, LVIS_SELECTED, LVIS_SELECTED);
	GetListCtrl().EnsureVisible(m_nItem, FALSE);
	InvalidateCell();
	Invalidate();
}

void CStringEditView::OnUpdateRowCommand(CCmdUI* pCmdUI)
{
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(pItem->m_sStringID.empty())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CStringEditView::PlayVoice()
{
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
		return;
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
		return;

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(!pFrame)
		return;

	if((int)pDocument->m_Columns.size() >= m_nSubItem &&
		pDocument->m_Columns[m_nSubItem - 1].m_eType == SStringColumn::TYPE_SOUND)
	{
		CString sLanguage;
		pFrame->GetSoundToolbar().GetLanguage(sLanguage);

		CString sPath;
		if(!pDocument->BasePathWithSlashForLanguage(MPT2CW(sLanguage), sPath))
		{
			MessageBeep(MB_ICONERROR);
			return;
		}

		if(m_pEditor)
		{
			CString sText;
			m_pEditor->GetUnicodeText(sText);
			sPath += (LPCTSTR)sText;
		}
		else
			sPath += pItem->m_Values[m_nSubItem - 1].m_sValue.c_str();

		if(GetFileAttributes(sPath) == INVALID_FILE_ATTRIBUTES)
			MessageBeep(MB_ICONERROR);
		else
			PlaySound(sPath, NULL, SND_FILENAME | SND_ASYNC);
	}
}

void CStringEditView::OnUpdatePlayVoice(CCmdUI* pCmdUI)
{
	if(m_nItem == -1 || m_nSubItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	CStringEditDoc* pDocument = GetDocument();
	if(!pDocument)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(m_nSubItem <= 0 || (int)pDocument->m_Columns.size() < m_nSubItem)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	if(pDocument->m_Columns[m_nSubItem - 1].m_eType != SStringColumn::TYPE_SOUND)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	pCmdUI->Enable(TRUE);
}

void CStringEditView::OnResetChanges()
{
	if(m_bDifference)
	{
		CStringEditDoc* pDocument = GetDocument();
		if(pDocument)
			pDocument->ResetDifference();
	}
}

void CStringEditView::OnUpdateDifference(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
		pCmdUI->Enable(FALSE);
	else if(!GetDocument())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CStringEditView::OnPreviousChange()
{
	bool bFirstPass = true;
	int nStart = LTMAX(0, GetListCtrl().GetNextItem(-1, LVNI_SELECTED));
	int nColumns = GetListCtrl().GetHeaderCtrl()->GetItemCount();
	int* pOrder = new int[nColumns];
	GetListCtrl().GetHeaderCtrl()->GetOrderArray(pOrder, nColumns);
	int nOrder;
	for(nOrder = 0; nOrder < nColumns; ++nOrder)
	{
		if(pOrder[nOrder] == m_nSubItem)
			break;
	}
	delete [] pOrder;
	--nOrder;

	while(true)
	{
		for(int nItem = nStart; nItem >= 0; --nItem)
		{
			if(nItem == -1)
				continue;
			SStringItem* pItem = (SStringItem*)GetListCtrl().GetItemData(nItem);
			if(!pItem || pItem->m_sStringID.empty())
				continue;

			for(; nOrder >= 0; --nOrder)
			{
				int nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(nOrder);
				int nColumn = GetColumnIndex(nSubItem);
				if(nColumn == -1)
				{
					if(pItem->m_nState != ITEMSTATE_NORMAL)
					{
						InvalidateCell();
						m_bDrawSelection = true;
						m_nItem = nItem;
						m_nSubItem = nSubItem;
						GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
						GetListCtrl().SetItemState(nItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
						GetListCtrl().EnsureVisible(nItem, FALSE);
						return;
					}
				}
				else
				{
					switch(pItem->m_Values[nColumn].m_nState)
					{
					case STRINGSTATE_NONE:
					case STRINGSTATE_NORMAL:
						break;
					default:
						{
							InvalidateCell();
							m_bDrawSelection = true;
							m_nItem = nItem;
							m_nSubItem = nSubItem;
							GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
							GetListCtrl().SetItemState(nItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
							GetListCtrl().EnsureVisible(nItem, FALSE);
							return;
						}
					}
				}
			}
			nOrder = nColumns - 1;
		}

		if(bFirstPass)
		{
			bFirstPass = false;
			if(CMFCUtil::MessageBox(GetParentFrame(), MB_YESNO | MB_ICONQUESTION, 166, 167) == IDNO)
				return;
			nStart = GetListCtrl().GetItemCount() - 1;
		}
		else
		{
			CMFCUtil::MessageBox(GetParentFrame(), MB_ICONINFORMATION, 164, 165);
			return;
		}
	}
}

void CStringEditView::OnNextChange()
{
	bool bFirstPass = true;
	int nStart = LTMAX(0, GetListCtrl().GetNextItem(-1, LVNI_SELECTED));
	uint32 nColumns = GetListCtrl().GetHeaderCtrl()->GetItemCount();
	int* pOrder = new int[nColumns];
	GetListCtrl().GetHeaderCtrl()->GetOrderArray(pOrder, nColumns);
	uint32 nOrder;
	for(nOrder = 0; nOrder < nColumns; ++nOrder)
	{
		if(pOrder[nOrder] == m_nSubItem)
			break;
	}
	delete [] pOrder;
	++nOrder;

	while(true)
	{
		for(int nItem = nStart; nItem < GetListCtrl().GetItemCount(); ++nItem)
		{
			if(nItem == -1)
				continue;
			SStringItem* pItem = (SStringItem*)GetListCtrl().GetItemData(nItem);
			if(!pItem || pItem->m_sStringID.empty())
				continue;

			for(; nOrder < nColumns; ++nOrder)
			{
				int nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(nOrder);
				int nColumn = GetColumnIndex(nSubItem);
				if(nColumn == -1)
				{
					if(pItem->m_nState != ITEMSTATE_NORMAL)
					{
						InvalidateCell();
						m_bDrawSelection = true;
						m_nItem = nItem;
						m_nSubItem = nSubItem;
						GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
						GetListCtrl().SetItemState(nItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
						GetListCtrl().EnsureVisible(nItem, FALSE);
						return;
					}
				}
				else
				{
					switch(pItem->m_Values[nColumn].m_nState)
					{
					case STRINGSTATE_NONE:
					case STRINGSTATE_NORMAL:
						break;
					default:
						{
							InvalidateCell();
							m_bDrawSelection = true;
							m_nItem = nItem;
							m_nSubItem = nSubItem;
							GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
							GetListCtrl().SetItemState(nItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
							GetListCtrl().EnsureVisible(nItem, FALSE);
							return;
						}
					}
				}
			}
			nOrder = 0;
		}

		if(bFirstPass)
		{
			bFirstPass = false;
			if(CMFCUtil::MessageBox(GetParentFrame(), MB_YESNO | MB_ICONQUESTION, 162, 163) == IDNO)
				return;
			nStart = -1;
		}
		else
		{
			CMFCUtil::MessageBox(GetParentFrame(), MB_ICONINFORMATION, 164, 165);
			return;
		}
	}
}

void CStringEditView::OnMarkRowAllNormal()
{
	if(m_bDifference && GetDocument() && m_nItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			pItem->m_nState = ITEMSTATE_NORMAL;
			for(uint32 nColumn = 0; nColumn < pItem->m_Values.size(); ++nColumn)
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_NORMAL;
			Invalidate();
		}
	}
}

void CStringEditView::OnMarkRowNormal()
{
	if(m_bDifference && GetDocument() && m_nItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			pItem->m_nState = ITEMSTATE_NORMAL;
			Invalidate();
		}
	}
}

void CStringEditView::OnMarkRowNew()
{
	if(m_bDifference && GetDocument() && m_nItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			pItem->m_nState = ITEMSTATE_NEW;
			Invalidate();
		}
	}
}

void CStringEditView::OnMarkRowDeleted()
{
	if(m_bDifference && GetDocument() && m_nItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			pItem->m_nState = ITEMSTATE_DELETED;
			Invalidate();
		}
	}
}

void CStringEditView::OnUpdateMarkRowAllNormal(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_nState == ITEMSTATE_NORMAL)
	{
		for(uint32 nColumn = 0; nColumn < pItem->m_Values.size(); ++nColumn)
		{
			if(pItem->m_Values[nColumn].m_nState != STRINGSTATE_NORMAL)
			{
				pCmdUI->SetCheck(0);
				return;
			}
		}
		pCmdUI->SetCheck(1);
	}
	else
		pCmdUI->SetCheck(0);
}

void CStringEditView::OnUpdateMarkRowNormal(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_nState == ITEMSTATE_NORMAL)
		pCmdUI->SetCheck(1);
	else
		pCmdUI->SetCheck(0);
}

void CStringEditView::OnUpdateMarkRowNew(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_nState == ITEMSTATE_NEW)
		pCmdUI->SetCheck(1);
	else
		pCmdUI->SetCheck(0);
}

void CStringEditView::OnUpdateMarkRowDeleted(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_nState == ITEMSTATE_DELETED)
		pCmdUI->SetCheck(1);
	else
		pCmdUI->SetCheck(0);
}

void CStringEditView::OnMarkCellNormal()
{
	if(m_bDifference && GetDocument() && m_nItem != -1 && m_nSubItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			int nColumn = GetColumnIndex(m_nSubItem);
			if(nColumn >= 0 && nColumn <= static_cast<int>(pItem->m_Values.size()))
			{
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_NORMAL;
				Invalidate();
			}
		}
	}
}

void CStringEditView::OnMarkCellDeleted()
{
	if(m_bDifference && GetDocument() && m_nItem != -1 && m_nSubItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			int nColumn = GetColumnIndex(m_nSubItem);
			if(nColumn >= 0 && nColumn <= static_cast<int>(pItem->m_Values.size()))
			{
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_DELETED;
				Invalidate();
			}
		}
	}
}

void CStringEditView::OnMarkCellChanged()
{
	if(m_bDifference && GetDocument() && m_nItem != -1 && m_nSubItem != -1)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			int nColumn = GetColumnIndex(m_nSubItem);
			if(nColumn >= 0 && nColumn <= static_cast<int>(pItem->m_Values.size()))
			{
				pItem->m_Values[nColumn].m_nState = STRINGSTATE_CHANGED;
				Invalidate();
			}
		}
	}
}

void CStringEditView::OnUpdateMarkCellNormal(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1 || m_nSubItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	int nColumn = GetColumnIndex(m_nSubItem);
	if(nColumn < 0 || nColumn > (int)pItem->m_Values.size())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_Values[nColumn].m_nState == STRINGSTATE_NORMAL)
		pCmdUI->SetCheck(1);
	else
		pCmdUI->SetCheck(0);
}

void CStringEditView::OnUpdateMarkCellDeleted(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1 || m_nSubItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	int nColumn = GetColumnIndex(m_nSubItem);
	if(nColumn < 0 || nColumn > (int)pItem->m_Values.size())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_Values[nColumn].m_nState == STRINGSTATE_DELETED)
		pCmdUI->SetCheck(1);
	else
		pCmdUI->SetCheck(0);
}

void CStringEditView::OnUpdateMarkCellChanged(CCmdUI* pCmdUI)
{
	if(!m_bDifference)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(!GetDocument())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	if(m_nItem == -1 || m_nSubItem == -1)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
	if(!pItem)
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	int nColumn = GetColumnIndex(m_nSubItem);
	if(nColumn < 0 || nColumn > (int)pItem->m_Values.size())
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
		return;
	}
	pCmdUI->Enable(TRUE);
	if(pItem->m_Values[nColumn].m_nState == STRINGSTATE_CHANGED)
		pCmdUI->SetCheck(1);
	else
		pCmdUI->SetCheck(0);
}

int CStringEditView::FindInText(const wchar_t* wszText) const
{
	CString sText(wszText);
	CString sFind(m_sFindText.c_str());
	if(!m_bMatchCase)
	{
		sText.MakeLower();
		sFind.MakeLower();
	}
	int nMatch = sText.Find(sFind);
	if(nMatch == -1)
		return -1;
	if(m_bWholeWord)
	{
		if(nMatch > 0)
		{
			wchar_t cBefore = sText.LockBuffer()[nMatch - 1];
			sText.UnlockBuffer();
			if(!iswpunct(cBefore) && !iswspace(cBefore))
				return -1;
		}
		if(nMatch + sFind.GetLength() < sText.GetLength())
		{
			const wchar_t* wszBuffer = sText.LockBuffer();
			wchar_t cAfter = wszBuffer[nMatch + sFind.GetLength()];
			sText.UnlockBuffer();
			if(!iswpunct(cAfter) && !iswspace(cAfter))
				return -1;
		}
	}
	return nMatch;
}

LRESULT CStringEditView::FindForward(bool bReplaceAll)
{
	if(!bReplaceAll)
		InvalidateCell();

	int* pOrder = new int[GetListCtrl().GetHeaderCtrl()->GetItemCount()];
	GetListCtrl().GetHeaderCtrl()->GetOrderArray(pOrder, GetListCtrl().GetHeaderCtrl()->GetItemCount());

	m_bFound = false;
	bool bStop = false;
	int nStartItem = LTMAX(m_nItem, 0);
	int nStartSubItem = LTMAX(m_nSubItem, 0);
	int nItem = nStartItem;
	int nSubItem = nStartSubItem;
	int nOrder = 0;

	while(!bStop)
	{
		SStringItem* pItem = (SStringItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			break;

		while(true)
		{
			if(nOrder >= GetListCtrl().GetHeaderCtrl()->GetItemCount())
			{
				nOrder = 0;
				nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(nOrder);
			}
			else
			{
				for(nOrder = 0; nOrder < GetListCtrl().GetHeaderCtrl()->GetItemCount(); ++nOrder)
				{
					if(pOrder[nOrder] == nSubItem)
						break;
				}
				++nOrder;
				if(nOrder >= GetListCtrl().GetHeaderCtrl()->GetItemCount())
					break;
				nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(nOrder);
			}

			if(nItem == nStartItem && nSubItem == nStartSubItem)
			{
				if(!bReplaceAll)
					CMFCUtil::MessageBox(m_pFindDialog, MB_ICONINFORMATION, 177, 176, m_sFindText.c_str());
				goto Finished;
			}

			int nColumn = GetColumnIndex(nSubItem);
			if(nSubItem == 0)
			{
				if(FindInText(pItem->m_sStringID.c_str()) != -1)
				{
					m_nItem = nItem;
					m_nSubItem = 0;
					m_bFound = true;
					goto Finished;
				}
			}
			else
			{
				if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size())
				{
					if(!pItem->m_Values[nColumn].m_sValue.empty() && FindInText(pItem->m_Values[nColumn].m_sValue.c_str()) != -1)
					{
						m_nItem = nItem;
						m_nSubItem = nSubItem;
						m_bFound = true;
						goto Finished;
					}
				}
			}
		}

		++nItem;
		if(nItem >= GetListCtrl().GetItemCount())
		{
			if(!bReplaceAll)
			{
				if(CMFCUtil::MessageBox(m_pFindDialog, MB_YESNO | MB_ICONQUESTION, 178, 179) == IDNO)
					bStop = true;
			}
			nItem = 0;
			if(bStop)
				break;
		}
	}

Finished:
	delete [] pOrder;
	if(!bReplaceAll)
	{
		GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED);
		GetListCtrl().SetItemState(m_nItem, LVIS_SELECTED, LVIS_SELECTED);
		GetListCtrl().EnsureVisible(m_nItem, FALSE);
	}
	return 0;
}

LRESULT CStringEditView::FindBackward(bool bReplaceAll)
{
	if(!bReplaceAll)
		InvalidateCell();

	int* pOrder = new int[GetListCtrl().GetHeaderCtrl()->GetItemCount()];
	GetListCtrl().GetHeaderCtrl()->GetOrderArray(pOrder, GetListCtrl().GetHeaderCtrl()->GetItemCount());

	bool bStop = false;
	int nStartItem = LTMAX(m_nItem, 0);
	int nStartSubItem = LTMAX(m_nSubItem, 0);
	int nItem = nStartItem;
	int nSubItem = nStartSubItem;
	int nOrder = 0;

	while(!bStop)
	{
		SStringItem* pItem = (SStringItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			break;

		while(true)
		{
			if(nOrder < 0)
			{
				nOrder = GetListCtrl().GetHeaderCtrl()->GetItemCount() - 1;
				nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(nOrder);
			}
			else
			{
				for(nOrder = 0; nOrder < GetListCtrl().GetHeaderCtrl()->GetItemCount(); ++nOrder)
				{
					if(pOrder[nOrder] == nSubItem)
						break;
				}
				--nOrder;
				if(nOrder < 0)
					break;
				nSubItem = GetListCtrl().GetHeaderCtrl()->OrderToIndex(nOrder);
			}

			if(nItem == nStartItem && nSubItem == nStartSubItem)
			{
				if(!bReplaceAll)
					CMFCUtil::MessageBox(m_pFindDialog, MB_ICONINFORMATION, 177, 176, m_sFindText.c_str());
				goto Finished;
			}

			int nColumn = GetColumnIndex(nSubItem);
			if(nSubItem == 0)
			{
				if(FindInText(pItem->m_sStringID.c_str()) != -1)
				{
					m_nItem = nItem;
					m_nSubItem = 0;
					goto Finished;
				}
			}
			else
			{
				if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size())
				{
					if(!pItem->m_Values[nColumn].m_sValue.empty() && FindInText(pItem->m_Values[nColumn].m_sValue.c_str()) != -1)
					{
						m_nItem = nItem;
						m_nSubItem = nSubItem;
						goto Finished;
					}
				}
			}
		}

		--nItem;
		if(nItem < 0)
		{
			if(!bReplaceAll)
			{
				if(CMFCUtil::MessageBox(m_pFindDialog, MB_YESNO | MB_ICONQUESTION, 178, 179) == IDNO)
					bStop = true;
			}
			nItem = GetListCtrl().GetItemCount() - 1;
			if(bStop)
				break;
		}
	}

Finished:
	delete [] pOrder;
	if(!bReplaceAll)
	{
		GetListCtrl().SetItemState(-1, 0, LVIS_SELECTED);
		GetListCtrl().SetItemState(m_nItem, LVIS_SELECTED, LVIS_SELECTED);
		GetListCtrl().EnsureVisible(m_nItem, FALSE);
	}
	return 0;
}

LRESULT CStringEditView::Search(const wchar_t* wszText, bool bWholeWord, bool bMatchCase, bool bDown, bool bReplaceAll)
{
	m_sFindText = wszText;
	m_bMatchCase = bMatchCase;
	m_bWholeWord = bWholeWord;
	m_bSearchDown = bDown;
	if(bDown)
		return FindForward(bReplaceAll);
	return FindBackward(bReplaceAll);
}

LRESULT CStringEditView::ReplaceCell(const wchar_t* wszReplacement)
{
	if(m_nItem == -1 || m_nSubItem == -1)
		return 0;
	SStringItem* pItem = (SStringItem*)GetListCtrl().GetItemData(m_nItem);
	if(!pItem)
		return 0;

	int nSubItem = m_nSubItem;
	int nColumn = GetColumnIndex(nSubItem);
	if(nSubItem == 0)
	{
		int nMatch = FindInText(pItem->m_sStringID.c_str());
		if(nMatch != -1)
		{
			pItem->m_sStringID.erase(nMatch, LTStrLen(m_sFindText.c_str()));
			pItem->m_sStringID.insert(nMatch, wszReplacement, LTStrLen(wszReplacement));
			MarkItemModified(pItem);
			InvalidateCell();
		}
	}
	else
	{
		if(nColumn >= 0 && nColumn < (int)pItem->m_Values.size())
		{
			if(!pItem->m_Values[nColumn].m_sValue.empty())
			{
				int nMatch = FindInText(pItem->m_Values[nColumn].m_sValue.c_str());
				if(nMatch != -1)
				{
					pItem->m_Values[nColumn].m_sValue.erase(nMatch, LTStrLen(m_sFindText.c_str()));
					pItem->m_Values[nColumn].m_sValue.insert(nMatch, wszReplacement, LTStrLen(wszReplacement));
					GetDocument()->m_Columns[nColumn].m_bModified = true;
					GetDocument()->SetModifiedFlag();
					InvalidateCell();
				}
			}
		}
	}
	return 0;
}

void CStringEditView::OnEditFind()
{
	CString sText;
	if(m_nItem >= 0)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			int nSubItem = m_nSubItem;
			int nColumn = GetColumnIndex(nSubItem);
			if(!nSubItem)
				sText = pItem->m_sStringID.c_str();
			else if(nColumn >= 0 && nColumn < static_cast<int>(pItem->m_Values.size()) && !pItem->m_Values[nColumn].m_sValue.empty())
				sText = pItem->m_Values[nColumn].m_sValue.c_str();
		}
	}
	m_bFound = false;
	m_pFindDialog = new CFindReplaceDialog;
	m_pFindDialog->Create(TRUE, sText, NULL, FR_DOWN, this);
}

void CStringEditView::OnEditFindNext()
{
	if(!*m_sFindText.c_str())
		OnEditFind();
	else if(m_bSearchDown)
		FindForward(false);
	else
		FindBackward(false);
}

void CStringEditView::OnEditReplace()
{
	if(theApp.m_bReadOnly)
	{
		if(CMFCUtil::MessageBox(NULL, MB_YESNO | MB_ICONEXCLAMATION, 189, 190) == IDYES)
		{
			CStringEditDoc* pDocument = GetDocument();
			if(pDocument)
			{
				theApp.PumpMessages();
				theApp.OpenDocumentFile(pDocument->GetPathName());
			}
		}
		return;
	}
	CString sText;
	if(m_nItem >= 0)
	{
		SStringItem* pItem = reinterpret_cast<SStringItem*>(GetListCtrl().GetItemData(m_nItem));
		if(pItem)
		{
			int nSubItem = m_nSubItem;
			int nColumn = GetColumnIndex(nSubItem);
			if(!nSubItem)
				sText = pItem->m_sStringID.c_str();
			else if(nColumn >= 0 && nColumn < static_cast<int>(pItem->m_Values.size()) && !pItem->m_Values[nColumn].m_sValue.empty())
				sText = pItem->m_Values[nColumn].m_sValue.c_str();
		}
	}
	m_bFound = false;
	m_pFindDialog = new CFindReplaceDialog;
	m_pFindDialog->Create(FALSE, sText, NULL, FR_DOWN, this);
}

void CStringEditView::OnUpdateFind(CCmdUI* pCmdUI)
{
	if(!GetDocument())
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

LRESULT CStringEditView::OnFindReplace(WPARAM, LPARAM)
{
	if(!m_pFindDialog)
		return 0;

	if(m_pFindDialog->IsTerminating())
	{
		m_pFindDialog = NULL;
		m_bFound = false;
		return 0;
	}

	if(m_pFindDialog->FindNext())
	{
		CWaitCursor Wait;
		Search(MPT2CW(m_pFindDialog->GetFindString()), m_pFindDialog->MatchWholeWord() == TRUE,
				m_pFindDialog->MatchCase() == TRUE, m_pFindDialog->SearchDown() == TRUE, false);
	}
	else if(m_pFindDialog->ReplaceCurrent())
	{
		CWaitCursor Wait;
		if(!m_bFound)
			Search(MPT2CW(m_pFindDialog->GetFindString()), m_pFindDialog->MatchWholeWord() == TRUE,
				m_pFindDialog->MatchCase() == TRUE, m_pFindDialog->SearchDown() == TRUE, false);
		else
		{
			ReplaceCell(MPT2CW(m_pFindDialog->GetReplaceString()));
			Search(MPT2CW(m_pFindDialog->GetFindString()), m_pFindDialog->MatchWholeWord() == TRUE,
				m_pFindDialog->MatchCase() == TRUE, m_pFindDialog->SearchDown() == TRUE, false);
		}
	}
	else if(m_pFindDialog->ReplaceAll())
	{
		CWaitCursor Wait;
		int nReplaced = 0;
		if(!m_bFound)
			Search(MPT2CW(m_pFindDialog->GetFindString()), m_pFindDialog->MatchWholeWord() == TRUE,
				m_pFindDialog->MatchCase() == TRUE, m_pFindDialog->SearchDown() == TRUE, true);
		while(m_bFound)
		{
			ReplaceCell(MPT2CW(m_pFindDialog->GetReplaceString()));
			Search(MPT2CW(m_pFindDialog->GetFindString()), m_pFindDialog->MatchWholeWord() == TRUE,
				m_pFindDialog->MatchCase() == TRUE, m_pFindDialog->SearchDown() == TRUE, true);
			++nReplaced;
		}
		CMFCUtil::MessageBox(m_pFindDialog, MB_OK, 0xef14, 0xef15, nReplaced,
			MPT2CW(m_pFindDialog->GetFindString()), MPT2CW(m_pFindDialog->GetReplaceString()));
	}
	return 0;
}
