// Lists the attributes that change with a build. (The class name is the authors'; the members are reconstructed.)
#include "stdafx.h"
#include "resource.h"
#include "GDBEdit.h"
#include "DeferredModifiedDlg.h"
#include "GDBEditRecord.h"
#include "GDBEditType.h"
#include "MainFrm.h"

// Not in the headers of this SDK
#ifndef HDF_SORTUP
#define HDF_SORTUP		0x0400
#define HDF_SORTDOWN	0x0200
#endif

IMPLEMENT_DYNAMIC(CDeferredModifiedDlg, CDialog)
BEGIN_MESSAGE_MAP(CDeferredModifiedDlg, CDialog)
	ON_MESSAGE(WM_USER + 100, OnSelect)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_DESTROY()
	ON_NOTIFY(HDN_BEGINTRACKW, 0, OnHeaderBeginTrack)
	ON_NOTIFY(LVN_ITEMACTIVATE, 1196, OnListActivate)
	ON_NOTIFY(HDN_ITEMCLICKW, 0, OnHeaderClick)
	ON_NOTIFY(NM_CLICK, 1196, OnListClick)
	ON_NOTIFY(LVN_KEYDOWN, 1196, OnListKey)
	ON_NOTIFY(NM_DBLCLK, 1196, OnListClick)
	ON_BN_CLICKED(3, OnApply)
END_MESSAGE_MAP()

void CDeferredModifiedDlg::OnHeaderBeginTrack(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	if (((NMHEADER*)pNMHDR)->iItem == 0)
		*pResult = 1;
}

// Shows the record of an attribute
void CDeferredModifiedDlg::OnListActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CGDBEditAttrib* pAttrib = (CGDBEditAttrib*)m_List.GetItemData(((NMITEMACTIVATE*)pNMHDR)->iItem);
	if (pAttrib)
	{
		CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
		if (pRecord)
			((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
	}
}

void CDeferredModifiedDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1197, m_Text);
	DDX_Control(pDX, 1196, m_List);
	DDX_Control(pDX, IDOK, m_OK);
	DDX_Control(pDX, IDCANCEL, m_Cancel);
	DDX_Control(pDX, 1198, m_Grip);
	DDX_Control(pDX, 3, m_Apply);
}

bool CDeferredModifiedDlg::AddAttribute(CGDBEditAttrib* pAttrib)
{
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetRecordPath(pAttrib->GetParentRecord(), sPath);
	int nItem = m_List.InsertItem(m_List.GetItemCount(), L"Modified");
	const wchar_t* szPath = sPath.c_str();
	m_List.SetItemText(nItem, 1, szPath);
	const wchar_t* szType = static_cast<CGDBEditType*>(pAttrib)->GetDisplayTypeName();
	m_List.SetItemText(nItem, 2, szType);
	const wchar_t* szName = pAttrib->GetName();
	m_List.SetItemText(nItem, 4, szName);
	wchar_t szBuild[30];
	LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", pAttrib->GetBuild());
	m_List.SetItemText(nItem, 3, szBuild);
	m_List.SetItemText(nItem, 0, pAttrib->IsModified() ? L"True" : L"False");
	m_List.SetItemData(nItem, (DWORD_PTR)pAttrib);
	m_List.SetCheck(nItem);
	return true;
}

void CDeferredModifiedDlg::RepositionControls(int cx, int cy)
{
	CRect rc;
	if (::IsWindow(m_Grip.GetSafeHwnd()))
	{
		m_Grip.GetWindowRect(&rc);
		m_Grip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_Grip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	if (::IsWindow(m_OK.GetSafeHwnd()))
	{
		m_OK.GetWindowRect(&rc);
		m_OK.SetWindowPos(NULL, cx - rc.Width() * 3 - 28, cy - rc.Height() - 10, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_Cancel.GetSafeHwnd()))
	{
		m_Cancel.GetWindowRect(&rc);
		m_Cancel.SetWindowPos(NULL, cx - rc.Width() * 2 - 20, cy - rc.Height() - 10, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_Apply.GetSafeHwnd()))
	{
		m_Apply.GetWindowRect(&rc);
		m_Apply.SetWindowPos(NULL, cx - rc.Width() - 12, cy - rc.Height() - 10, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_List.GetSafeHwnd()))
	{
		m_List.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_List.SetWindowPos(NULL, 12, rc.top, cx - 24, cy - rc.top - 40, SWP_NOZORDER);
	}
	if (::IsWindow(m_Text.GetSafeHwnd()))
	{
		m_Text.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Text.SetWindowPos(NULL, 12, rc.top, cx - 24, rc.Height(), SWP_NOZORDER);
		m_Text.Invalidate(FALSE);
	}
}

void CDeferredModifiedDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	Default();
	int nRight = pRect->left + m_MinSize.cx;
	pRect->right = nRight > pRect->right ? nRight : pRect->right;
	int nBottom = pRect->top + m_MinSize.cy;
	pRect->bottom = nBottom > pRect->bottom ? nBottom : pRect->bottom;
}

void CDeferredModifiedDlg::RestoreWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	rc.left = theApp.GetProfileInt(L"Dialogs\\Modified Attribute", L"Window.Left", rc.left);
	rc.right = theApp.GetProfileInt(L"Dialogs\\Modified Attribute", L"Window.Right", rc.right);
	rc.top = theApp.GetProfileInt(L"Dialogs\\Modified Attribute", L"Window.Top", rc.top);
	rc.bottom = theApp.GetProfileInt(L"Dialogs\\Modified Attribute", L"Window.Bottom", rc.bottom);
	SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	if (theApp.GetProfileInt(L"Dialogs\\Modified Attribute", L"Zoomed", 0))
		ShowWindow(SW_MAXIMIZE);
}

void CDeferredModifiedDlg::SaveWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	if (!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"Dialogs\\Modified Attribute", L"Window.Left", rc.left);
		theApp.WriteProfileInt(L"Dialogs\\Modified Attribute", L"Window.Right", rc.right);
		theApp.WriteProfileInt(L"Dialogs\\Modified Attribute", L"Window.Top", rc.top);
		theApp.WriteProfileInt(L"Dialogs\\Modified Attribute", L"Window.Bottom", rc.bottom);
	}
	if (!IsIconic())
		theApp.WriteProfileInt(L"Dialogs\\Modified Attribute", L"Zoomed", IsZoomed() == TRUE);
}

// Takes the arrow away from the header of the last sorted column
void CDeferredModifiedDlg::ClearSortArrow(CListCtrl& List, int& nSort)
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (nSort)
	{
	case SORT_RECORD:
	case SORT_RECORD_DESCENDING:
		List.GetHeaderCtrl()->SetItem(1, &Item);
		break;
	case SORT_TYPE:
	case SORT_TYPE_DESCENDING:
		List.GetHeaderCtrl()->SetItem(2, &Item);
		break;
	case SORT_BUILD:
	case SORT_BUILD_DESCENDING:
		Item.fmt |= HDF_RIGHT;
		List.GetHeaderCtrl()->SetItem(3, &Item);
		break;
	case SORT_NAME:
	case SORT_NAME_DESCENDING:
		List.GetHeaderCtrl()->SetItem(4, &Item);
		break;
	case SORT_MODIFIED:
	case SORT_MODIFIED_DESCENDING:
		List.GetHeaderCtrl()->SetItem(0, &Item);
		break;
	}
}

int CALLBACK CDeferredModifiedDlg::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CGDBEditType* pAttrib1 = (CGDBEditType*)lParam1;
	CGDBEditType* pAttrib2 = (CGDBEditType*)lParam2;
	CDeferredModifiedDlg* pDialog = (CDeferredModifiedDlg*)lParamSort;
	switch (pDialog->m_nSort)
	{
	case SORT_TYPE:
		return LTStrICmp(pAttrib1->GetDisplayTypeName(), pAttrib2->GetDisplayTypeName());
	case SORT_TYPE_DESCENDING:
		return LTStrICmp(pAttrib2->GetDisplayTypeName(), pAttrib1->GetDisplayTypeName());
	case SORT_RECORD:
		{
			std::wstring sPath1;
			theApp.m_GDBEditMgr.GetRecordPath(pAttrib1->GetParentRecord(), sPath1);
			std::wstring sPath2;
			theApp.m_GDBEditMgr.GetRecordPath(pAttrib2->GetParentRecord(), sPath2);
			return LTStrICmp(sPath1.c_str(), sPath2.c_str());
		}
	case SORT_RECORD_DESCENDING:
		{
			std::wstring sPath1;
			theApp.m_GDBEditMgr.GetRecordPath(pAttrib1->GetParentRecord(), sPath1);
			std::wstring sPath2;
			theApp.m_GDBEditMgr.GetRecordPath(pAttrib2->GetParentRecord(), sPath2);
			return LTStrICmp(sPath2.c_str(), sPath1.c_str());
		}
	case SORT_NAME:
		return LTStrICmp(pAttrib1->GetName(), pAttrib2->GetName());
	case SORT_NAME_DESCENDING:
		return LTStrICmp(pAttrib2->GetName(), pAttrib1->GetName());
	case SORT_BUILD:
		return pAttrib1->m_nBuild - pAttrib2->m_nBuild;
	case SORT_BUILD_DESCENDING:
		return pAttrib2->m_nBuild - pAttrib1->m_nBuild;
	case SORT_MODIFIED:
		return pAttrib1->IsModified() - pAttrib2->IsModified();
	case SORT_MODIFIED_DESCENDING:
		return pAttrib2->IsModified() - pAttrib1->IsModified();
	}
	return 0;
}

void CDeferredModifiedDlg::OnListClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CPoint pt;
	GetCursorPos(&pt);
	m_List.ScreenToClient(&pt);
	UINT nFlags;
	int nItem = m_List.HitTest(pt, &nFlags);
	if (nFlags == LVHT_ONITEMSTATEICON)
	{
		LPARAM nKeys = 0;
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			nKeys |= 2;
		if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			nKeys |= 1;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			nKeys |= 4;
		m_List.LockWindowUpdate();
		PostMessage(WM_USER + 100, nItem, nKeys);
	}
}

void CDeferredModifiedDlg::OnListKey(NMHDR* pNMHDR, LRESULT* pResult)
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
			m_List.LockWindowUpdate();
			PostMessage(WM_USER + 100, m_List.GetSelectionMark(), nKeys);
		}
		break;
	case 'A':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_List.GetItemCount(); ++i)
				m_List.SetItemState(i, LVIS_SELECTED, LVIS_SELECTED);
		}
		break;
	case 'Q':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_List.GetItemCount(); ++i)
				m_List.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		}
		break;
	}
}

// A check box was clicked: all selected attributes follow
LRESULT CDeferredModifiedDlg::OnSelect(WPARAM wParam, LPARAM lParam)
{
	bool bCheck = m_List.GetCheck((int)wParam) != 0;
	if (m_List.GetItemState((int)wParam, LVIS_SELECTED) & LVIS_SELECTED)
	{
		int nItem = -1;
		for (uint32 i = 0; i < m_List.GetSelectedCount(); ++i)
		{
			nItem = m_List.GetNextItem(nItem, LVNI_SELECTED);
			m_List.SetCheck(nItem, bCheck);
		}
	}
	else
	{
		for (int i = 0; i < m_List.GetItemCount(); ++i)
			m_List.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		m_List.SetItemState((int)wParam, LVIS_SELECTED, LVIS_SELECTED);
	}
	::LockWindowUpdate(NULL);
	m_Apply.EnableWindow();
	return 0;
}

void CDeferredModifiedDlg::Apply()
{
	CWaitCursor Wait;
	for (int i = 0; i < m_List.GetItemCount(); ++i)
	{
		bool bModified = m_List.GetCheck(i) == TRUE;
		CGDBEditAttrib* pAttrib = (CGDBEditAttrib*)m_List.GetItemData(i);
		if (pAttrib)
		{
			if (pAttrib->IsModified() != bModified)
			{
				pAttrib->SetModified(bModified);
				CGDBEditRecord* pRecord = pAttrib->GetParentRecord();
				if (pRecord)
					pRecord->SetModified(true);
			}
		}
	}
}

void CDeferredModifiedDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

void CDeferredModifiedDlg::OnDestroy()
{
	CDialog::OnDestroy();
	SaveWindowPosition();
}

void CDeferredModifiedDlg::OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMHEADER* pHeader = (NMHEADER*)pNMHDR;
	*pResult = 0;
	if (pHeader->iItem == 0)
		return;
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	ClearSortArrow(m_List, m_nSort);
	switch (pHeader->iItem)
	{
	case 2:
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
	case 1:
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
	case 4:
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
		Item.fmt |= HDF_RIGHT;
		if (m_nSort == SORT_BUILD)
		{
			m_nSort = SORT_BUILD_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_BUILD;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 0:
		if (m_nSort == SORT_MODIFIED)
		{
			m_nSort = SORT_MODIFIED_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_MODIFIED;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}
	m_List.GetHeaderCtrl()->SetItem(pHeader->iItem, &Item);
	m_List.SortItems(CompareItems, (DWORD_PTR)this);
}

void CDeferredModifiedDlg::OnOK()
{
	Apply();
	CDialog::OnOK();
}

void CDeferredModifiedDlg::OnApply()
{
	Apply();
	m_Apply.EnableWindow(FALSE);
}

BOOL CDeferredModifiedDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_OK.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Cancel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Apply.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Apply.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	CRect rc;
	GetWindowRect(&rc);
	m_MinSize = rc.Size();
	SetWindowPos(NULL, 0, 0, m_MinSize.cx, m_MinSize.cy, SWP_NOMOVE | SWP_NOZORDER);
	m_MinSize.cx -= 80;
	m_MinSize.cy -= 140;
	m_List.InsertColumn(0, L"", LVCFMT_LEFT, 22);
	m_List.InsertColumn(1, L"Record", LVCFMT_LEFT, 250);
	m_List.InsertColumn(2, L"Type", LVCFMT_LEFT, 100);
	m_List.InsertColumn(3, L"Build", LVCFMT_RIGHT, 65);
	m_List.InsertColumn(4, L"Attribute", LVCFMT_LEFT, 150);
	m_List.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		AddAttribute(m_aAttributes[i].m_pAttrib);
	RestoreWindowPosition();
	CRect rcClient;
	GetClientRect(&rcClient);
	RepositionControls(rcClient.Width(), rcClient.Height());
	return TRUE;
}

CDeferredModifiedDlg::CDeferredModifiedDlg(CWnd* pParent) : CDialog(IDD_ATTRIBUTES_MODIFIED, pParent)
{
	m_nSort = 0;
	m_nBuild = 0;
	m_bAllModified = false;
}

CDeferredModifiedDlg::~CDeferredModifiedDlg()
{
}

bool CDeferredModifiedDlg::CollectAttribute(CGDBEditAttrib* pAttrib, void* pUser)
{
	CDeferredModifiedDlg* pDialog = (CDeferredModifiedDlg*)pUser;
	if (!pDialog)
		return false;
	if ((pDialog->m_bAllModified && pAttrib->IsModified()) || theApp.m_GDBEditMgr.IsAttributeModifiedForBuild(pAttrib, pDialog->m_nBuild))
		pDialog->m_aAttributes.push_back(CAttribRef(pAttrib));
	return true;
}

bool CDeferredModifiedDlg::Collect(uint32 nBuild, bool bAllModified)
{
	m_nBuild = nBuild;
	m_bAllModified = bAllModified;
	theApp.m_GDBEditMgr.EnumerateAttributes(CollectAttribute, this);
	return m_aAttributes.size() != 0;
}
