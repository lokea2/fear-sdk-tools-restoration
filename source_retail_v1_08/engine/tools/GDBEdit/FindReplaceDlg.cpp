// Finds and replaces values of a type in all records. (The class name and FindReplaceDlg.cpp are the authors'; the members are
// reconstructed.)
#include "stdafx.h"
#include "resource.h"
#include "GDBEdit.h"
#include "FindReplaceDlg.h"
#include "GDBEditRecord.h"
#include "GDBEditType.h"
#include "MainFrm.h"
#include "UndoMgr.h"

// Not in the headers of this SDK
#ifndef HDF_SORTUP
#define HDF_SORTUP		0x0400
#define HDF_SORTDOWN	0x0200
#endif

IMPLEMENT_DYNAMIC(CFindReplaceDlg, CDialog)
BEGIN_MESSAGE_MAP(CFindReplaceDlg, CDialog)
	ON_MESSAGE(WM_USER + 100, OnSelect)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_MESSAGE(WM_EXITSIZEMOVE, OnExitSizeMove)
	ON_WM_SYSCOMMAND()
	ON_NOTIFY(LVN_ITEMACTIVATE, 1096, OnListActivate)
	ON_NOTIFY(LVN_DELETEITEM, 1096, OnDeleteItem)
	ON_NOTIFY(HDN_ITEMCLICKW, 0, OnHeaderClick)
	ON_CBN_SELCHANGE(1079, OnTypeChange)
	ON_BN_CLICKED(1095, OnFind)
	ON_BN_CLICKED(1100, OnReplace)
	ON_BN_CLICKED(1101, OnFindAll)
	ON_WM_DESTROY()
	ON_NOTIFY(NM_CLICK, 1096, OnListClick)
	ON_NOTIFY(LVN_KEYDOWN, 1096, OnListKey)
	ON_NOTIFY(NM_DBLCLK, 1096, OnListClick)
END_MESSAGE_MAP()

// Shows the record of a result
void CFindReplaceDlg::OnListActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CResult* pItem = (CResult*)m_Results.GetItemData(((NMITEMACTIVATE*)pNMHDR)->iItem);
	CGDBEditAttrib* pAttrib = pItem->m_pAttrib;
	if (pAttrib)
	{
		CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
		((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
	}
}

void CFindReplaceDlg::OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CResult* pItem = (CResult*)m_Results.GetItemData(((NMLISTVIEW*)pNMHDR)->iItem);
	if (pItem)
		delete pItem;
}

LRESULT CFindReplaceDlg::OnExitSizeMove(WPARAM wParam, LPARAM lParam)
{
	return DefWindowProc(WM_EXITSIZEMOVE, wParam, lParam);
}

CFindReplaceDlg::CFindReplaceDlg(CWnd* pParent) : CDialog(195, pParent)
{
	m_nSort = SORT_NONE;
	m_pFind = NULL;
	m_pView = NULL;
}

CFindReplaceDlg::~CFindReplaceDlg()
{
}

void CFindReplaceDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1079, m_Types);
	DDX_Control(pDX, 1095, m_Find);
	DDX_Control(pDX, 1096, m_Results);
	DDX_Control(pDX, 1099, m_Grip);
	DDX_Control(pDX, 1097, m_ResultsLine);
	DDX_Control(pDX, 1098, m_SearchLine);
	DDX_Control(pDX, IDCANCEL, m_Close);
	DDX_Control(pDX, 1100, m_Replace);
	DDX_Control(pDX, 1102, m_ObjectLine);
	DDX_Control(pDX, 1101, m_FindAll);
}

void CFindReplaceDlg::MoveLine(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(&wndBottom, 0, 0, nWidth - rc.left - 16, rc.Height(), SWP_NOMOVE);
	}
}

void CFindReplaceDlg::MoveButton(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, nWidth - rc.Width() - 16, rc.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CFindReplaceDlg::ResizeCombo(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, 0, 0, nWidth - rc.left - 102, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}

void CFindReplaceDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	pRect->right = max(pRect->left + m_MinSize.cx, pRect->right);
	pRect->bottom = max(pRect->top + m_MinSize.cy, pRect->bottom);
}

void CFindReplaceDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	CDialog::OnSysCommand(nID, lParam);
}

int CALLBACK CFindReplaceDlg::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CResult* pResult1 = (CResult*)lParam1;
	CResult* pResult2 = (CResult*)lParam2;
	CFindReplaceDlg* pDialog = (CFindReplaceDlg*)lParamSort;
	switch (pDialog->m_nSort)
	{
	case SORT_TYPE:
		return LTStrICmp(static_cast<CGDBEditType*>(pResult1->GetAttrib())->GetDisplayTypeName(), static_cast<CGDBEditType*>(pResult2->GetAttrib())->GetDisplayTypeName());
	case SORT_TYPE_DESCENDING:
		return LTStrICmp(static_cast<CGDBEditType*>(pResult2->GetAttrib())->GetDisplayTypeName(), static_cast<CGDBEditType*>(pResult1->GetAttrib())->GetDisplayTypeName());
	case SORT_RECORD:
		{
			std::wstring sPath1;
			theApp.m_GDBEditMgr.GetRecordPath(pResult1->GetAttrib()->GetParentRecord(), sPath1);
			std::wstring sPath2;
			theApp.m_GDBEditMgr.GetRecordPath(pResult2->GetAttrib()->GetParentRecord(), sPath2);
			return LTStrICmp(sPath1.c_str(), sPath2.c_str());
		}
	case SORT_RECORD_DESCENDING:
		{
			std::wstring sPath1;
			theApp.m_GDBEditMgr.GetRecordPath(pResult1->GetAttrib()->GetParentRecord(), sPath1);
			std::wstring sPath2;
			theApp.m_GDBEditMgr.GetRecordPath(pResult2->GetAttrib()->GetParentRecord(), sPath2);
			return LTStrICmp(sPath2.c_str(), sPath1.c_str());
		}
	case SORT_NAME:
		return LTStrICmp(pResult1->GetAttrib()->GetName(), pResult2->GetAttrib()->GetName());
	case SORT_NAME_DESCENDING:
		return LTStrICmp(pResult2->GetAttrib()->GetName(), pResult1->GetAttrib()->GetName());
	case SORT_VALUE:
		return LTStrICmp(pResult1->GetAttrib()->GetValue(pResult1->GetValue()), pResult2->GetAttrib()->GetValue(pResult2->GetValue()));
	case SORT_VALUE_DESCENDING:
		return LTStrICmp(pResult2->GetAttrib()->GetValue(pResult2->GetValue()), pResult1->GetAttrib()->GetValue(pResult1->GetValue()));
	case SORT_INDEX:
		return pResult1->GetValue() - pResult2->GetValue();
	case SORT_INDEX_DESCENDING:
		return pResult2->GetValue() - pResult1->GetValue();
	}
	return 0;
}

// Takes the arrow away from the header of the last sorted column
void CFindReplaceDlg::ClearSort()
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (m_nSort)
	{
	case SORT_TYPE:
	case SORT_TYPE_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(1, &Item);
		break;
	case SORT_RECORD:
	case SORT_RECORD_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(0, &Item);
		break;
	case SORT_NAME:
	case SORT_NAME_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(2, &Item);
		break;
	case SORT_INDEX:
	case SORT_INDEX_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(3, &Item);
		break;
	case SORT_VALUE:
	case SORT_VALUE_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(4, &Item);
		break;
	}
}

// Another type was chosen: shows its fields
void CFindReplaceDlg::OnTypeChange()
{
	int nType = m_Types.GetCurSel();
	if (nType != CB_ERR)
	{
		IGDBEditFind* pOldFind = m_pFind;
		CWnd* pOldView = m_pView;
		m_pFind = (IGDBEditFind*)m_Types.GetItemData(nType);
		if (m_pFind && pOldFind != m_pFind)
		{
			m_Results.DeleteAllItems();
			ClearSort();
			m_Replace.EnableWindow(FALSE);
			m_pView = m_pFind->CreateView(this);
			if (m_pView && ::IsWindow(m_pView->GetSafeHwnd()))
			{
				m_pView->SetWindowPos(&m_Types, m_rcView.left, m_rcView.top, m_rcView.Width(), m_rcView.Height(), 0);
				m_pView->UpdateWindow();
				m_pView->ShowWindow(SW_SHOW);
				m_Types.SetFocus();
				if (pOldFind && pOldView)
					pOldFind->DestroyView();
			}
		}
	}
}

void CFindReplaceDlg::OnReplace()
{
	if (m_pFind && m_pFind->ReadReplaceValue())
	{
		CWaitCursor Wait;
#line 567
		g_UndoMgr.BeginGroup(__FILE__, __LINE__);
		for (uint32 i = 0; i < (uint32)m_Results.GetItemCount(); ++i)
		{
			if (m_Results.GetCheck(i))
			{
				CResult* pResult = (CResult*)m_Results.GetItemData(i);
				if (pResult && pResult->m_pAttrib)
				{
					CGDBEditAttrib* pAttrib = pResult->m_pAttrib;
					CString sValue = m_Results.GetItemText(i, 3);
					int nValue = _wtoi(sValue);
					m_pFind->Replace(pAttrib, nValue);
					m_Results.SetItemText(i, 4, pAttrib->GetValue(nValue));
				}
			}
		}
		g_UndoMgr.AcceptGroup(L"Find and Replace");
		m_pFind->EnableReplaceValue();
	}
}

bool CFindReplaceDlg::AddResult(CGDBEditAttrib* pAttrib, int nValue)
{
	CString sValue;
	sValue.Format(L"%d", nValue);
	std::wstring sPath;
	CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
	theApp.m_GDBEditMgr.GetRecordPath(pRecord, sPath);
	const wchar_t* szPath = sPath.c_str();
	int nCount = m_Results.GetItemCount();
	int nItem = m_Results.InsertItem(nCount, szPath);
	m_Results.SetItemText(nItem, 1, static_cast<CGDBEditType*>(pAttrib)->GetDisplayTypeName());
	m_Results.SetItemText(nItem, 2, pAttrib->GetName());
	m_Results.SetItemText(nItem, 3, sValue);
	m_Results.SetItemText(nItem, 4, pAttrib->GetValue(nValue));
	m_Results.SetItemData(nItem, (DWORD_PTR)new CResult(pAttrib, nValue));
	m_Replace.EnableWindow(TRUE);
	return true;
}

void CFindReplaceDlg::SaveWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	if (!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"Dialogs\\Find Replace", L"Window.Left", rc.left);
		theApp.WriteProfileInt(L"Dialogs\\Find Replace", L"Window.Right", rc.right);
		theApp.WriteProfileInt(L"Dialogs\\Find Replace", L"Window.Top", rc.top);
		theApp.WriteProfileInt(L"Dialogs\\Find Replace", L"Window.Bottom", rc.bottom);
	}
	if (!IsIconic())
		theApp.WriteProfileInt(L"Dialogs\\Find Replace", L"Zoomed", IsZoomed() == TRUE);
}

void CFindReplaceDlg::RestoreWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	rc.left = theApp.GetProfileInt(L"Dialogs\\Find Replace", L"Window.Left", rc.left);
	rc.right = theApp.GetProfileInt(L"Dialogs\\Find Replace", L"Window.Right", rc.right);
	rc.top = theApp.GetProfileInt(L"Dialogs\\Find Replace", L"Window.Top", rc.top);
	rc.bottom = theApp.GetProfileInt(L"Dialogs\\Find Replace", L"Window.Bottom", rc.bottom);
	SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	if (theApp.GetProfileInt(L"Dialogs\\Find Replace", L"Zoomed", 0))
		ShowWindow(SW_MAXIMIZE);
}

void CFindReplaceDlg::OnListClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CPoint pt;
	GetCursorPos(&pt);
	m_Results.ScreenToClient(&pt);
	UINT nFlags;
	int nItem = m_Results.HitTest(pt, &nFlags);
	if (nFlags == LVHT_ONITEMSTATEICON)
	{
		LPARAM nKeys = 0;
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			nKeys |= 2;
		if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			nKeys |= 1;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			nKeys |= 4;
		m_Results.LockWindowUpdate();
		PostMessage(WM_USER + 100, nItem, nKeys);
	}
}

void CFindReplaceDlg::OnListKey(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	switch (((NMLVKEYDOWN*)pNMHDR)->wVKey)
	{
	case VK_SPACE:
		{
			LPARAM nKeys = 0;
			if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
				nKeys |= 2;
			if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
				nKeys |= 1;
			if (GetAsyncKeyState(VK_SPACE) & 0x8000)
				nKeys |= 4;
			m_Results.LockWindowUpdate();
			PostMessage(WM_USER + 100, m_Results.GetSelectionMark(), nKeys);
		}
		break;
	case 'A':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_Results.GetItemCount(); ++i)
				m_Results.SetItemState(i, LVIS_SELECTED, LVIS_SELECTED);
		}
		break;
	case 'Q':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_Results.GetItemCount(); ++i)
				m_Results.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		}
		break;
	}
}

// A check box was clicked: all selected lines follow
LRESULT CFindReplaceDlg::OnSelect(WPARAM wParam, LPARAM lParam)
{
	bool bCheck = m_Results.GetCheck((int)wParam) != 0;
	if (m_Results.GetItemState((int)wParam, LVIS_SELECTED) & LVIS_SELECTED)
	{
		int nItem = -1;
		for (uint32 i = 0; i < m_Results.GetSelectedCount(); ++i)
		{
			nItem = m_Results.GetNextItem(nItem, LVNI_SELECTED);
			m_Results.SetCheck(nItem, bCheck);
		}
	}
	else
	{
		for (int i = 0; i < m_Results.GetItemCount(); ++i)
			m_Results.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		m_Results.SetItemState((int)wParam, LVIS_SELECTED, LVIS_SELECTED);
	}
	::LockWindowUpdate(NULL);
	return 0;
}

// Fills the list of the types that can be searched for
bool CFindReplaceDlg::PopulateTypes()
{
	m_Types.ResetContent();
	uint32 nCount = CGDBEditFindMgr::GetClassCount();
	for (uint32 i = 0; i < nCount; ++i)
	{
		IGDBEditFind* pFind = CGDBEditFindMgr::GetClass(i);
		if (pFind->IsSelectable())
			m_Types.SetItemData(m_Types.AddString(pFind->GetName()), (DWORD_PTR)pFind);
	}
	if (m_Types.GetCount())
	{
		m_Types.SetCurSel(0);
		OnTypeChange();
		m_Find.EnableWindow(TRUE);
		m_FindAll.EnableWindow(TRUE);
	}
	else
		m_Types.EnableWindow(FALSE);
	return true;
}

void CFindReplaceDlg::RepositionControls(int cx, int cy)
{
	CRect rc;
	if (::IsWindow(m_Grip.GetSafeHwnd()))
	{
		m_Grip.GetWindowRect(&rc);
		m_Grip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_Grip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	MoveButton(&m_Find, cx, cy);
	MoveButton(&m_FindAll, cx, cy);
	MoveButton(&m_Replace, cx, cy);
	MoveLine(&m_ResultsLine, cx, cy);
	MoveLine(&m_SearchLine, cx, cy);
	MoveLine(&m_ObjectLine, cx, cy);
	ResizeCombo(&m_Types, cx, cy);
	if (::IsWindow(m_Results.GetSafeHwnd()))
	{
		m_Results.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Results.SetWindowPos(NULL, 0, 0, cx - rc.left - 16, cy - rc.top - 50, SWP_NOMOVE | SWP_NOZORDER);
	}
	if (::IsWindow(m_Close.GetSafeHwnd()))
	{
		m_Close.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Close.SetWindowPos(NULL, cx - rc.Width() - 16, cy - rc.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	m_rcView.left = 16;
	m_rcView.right = cx - 102;
	if (m_pView)
		m_pView->SetWindowPos(NULL, m_rcView.left, m_rcView.top, m_rcView.Width(), m_rcView.Height(), SWP_NOZORDER);
}

void CFindReplaceDlg::OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NMHEADER* pHeader = (NMHEADER*)pNMHDR;
	ClearSort();
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (pHeader->iItem)
	{
	case 1:
		if (m_nSort == SORT_TYPE)
		{
			m_nSort = SORT_TYPE_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_TYPE;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 0:
		if (m_nSort == SORT_RECORD)
		{
			m_nSort = SORT_RECORD_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_RECORD;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 2:
		if (m_nSort == SORT_NAME)
		{
			m_nSort = SORT_NAME_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_NAME;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 3:
		if (m_nSort == SORT_INDEX)
		{
			m_nSort = SORT_INDEX_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_INDEX;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 4:
		if (m_nSort == SORT_VALUE)
		{
			m_nSort = SORT_VALUE_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_VALUE;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}
	m_Results.SortItems(CompareItems, (DWORD_PTR)this);
	m_Results.GetHeaderCtrl()->SetItem(pHeader->iItem, &Item);
}

bool CFindReplaceDlg::OnFound(CGDBEditAttrib* pAttrib, int nValue, void* pUser)
{
	return ((CFindReplaceDlg*)pUser)->AddResult(pAttrib, nValue);
}

void CFindReplaceDlg::OnDestroy()
{
	CDialog::OnDestroy();
	SaveWindowPosition();
}

BOOL CFindReplaceDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_ObjectLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_SearchLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ResultsLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Close.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	CRect rc;
	GetWindowRect(&rc);
	m_MinSize = rc.Size();
	m_MinSize.cx = 550;
	SetWindowPos(NULL, 0, 0, m_MinSize.cx, m_MinSize.cy, SWP_NOMOVE | SWP_NOZORDER);
	CRect rcLine;
	m_ResultsLine.GetWindowRect(&rcLine);
	ScreenToClient(&rcLine);
	m_MinSize.cy = rcLine.top + 80;
	m_Results.InsertColumn(0, L"Record", LVCFMT_LEFT, 250);
	m_Results.InsertColumn(1, L"Type", LVCFMT_LEFT, 100);
	m_Results.InsertColumn(2, L"Attribute", LVCFMT_LEFT, 150);
	m_Results.InsertColumn(3, L"Value", LVCFMT_LEFT, 50);
	m_Results.InsertColumn(4, L"Data", LVCFMT_LEFT, 300);
	m_Results.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	CWnd* pPlace = GetDlgItem(1094);
	if (pPlace)
	{
		pPlace->GetWindowRect(&m_rcView);
		pPlace->DestroyWindow();
	}
	ScreenToClient(&m_rcView);
	CRect rcClient;
	GetClientRect(&rcClient);
	RepositionControls(rcClient.Width(), rcClient.Height());
	PopulateTypes();
	RestoreWindowPosition();
	return TRUE;
}

void CFindReplaceDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

// Every class looks at every attribute, so that a struct can hand the search to its own attributes
bool CFindReplaceDlg::FindInRecord(CGDBEditRecord* pRecord, void* pUser)
{
	CFindReplaceDlg* pDialog = (CFindReplaceDlg*)pUser;
	if (!pDialog)
		return false;
	if (!pDialog->m_pFind)
		return false;
	uint32 nCount = CGDBEditFindMgr::GetClassCount();
	for (uint32 i = 0; i < pRecord->m_aAttributes.size(); ++i)
	{
		CGDBEditAttrib* pAttrib = pRecord->m_aAttributes[i];
		for (uint32 j = 0; j < nCount; ++j)
			CGDBEditFindMgr::GetClass(j)->Find(pDialog->m_pFind, OnFound, pAttrib, pUser);
	}
	return true;
}

bool CFindReplaceDlg::FindAllInRecord(CGDBEditRecord* pRecord, void* pUser)
{
	CFindReplaceDlg* pDialog = (CFindReplaceDlg*)pUser;
	if (!pDialog)
		return false;
	if (!pDialog->m_pFind)
		return false;
	uint32 nCount = CGDBEditFindMgr::GetClassCount();
	for (uint32 i = 0; i < pRecord->m_aAttributes.size(); ++i)
	{
		CGDBEditAttrib* pAttrib = pRecord->m_aAttributes[i];
		for (uint32 j = 0; j < nCount; ++j)
			CGDBEditFindMgr::GetClass(j)->FindAll(pDialog->m_pFind, OnFound, pAttrib, pUser);
	}
	return true;
}

void CFindReplaceDlg::OnFindAll()
{
	CWaitCursor Wait;
	m_Results.DeleteAllItems();
	ClearSort();
	m_Replace.EnableWindow(FALSE);
	theApp.m_GDBEditMgr.EnumerateRecords(FindAllInRecord, this);
}

void CFindReplaceDlg::OnFind()
{
	if (m_pFind && m_pFind->ReadFindValue())
	{
		CWaitCursor Wait;
		m_Results.DeleteAllItems();
		ClearSort();
		m_Replace.EnableWindow(FALSE);
		theApp.m_GDBEditMgr.EnumerateRecords(FindInRecord, this);
		m_pFind->EnableFindValue();
	}
}
