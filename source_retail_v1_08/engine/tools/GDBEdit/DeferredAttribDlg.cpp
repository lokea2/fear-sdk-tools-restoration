// Lists the attributes that the schemas and structs have for other builds, and deletes them. (The class name and AddStruct are
// the authors'; the other members are reconstructed.)
#include "stdafx.h"
#include <algorithm>
#include "resource.h"
#include "GDBEdit.h"
#include "DeferredAttribDlg.h"
#include "GDBEditRecord.h"
#include "GDBEditSchema.h"
#include "GDBEditType.h"
#include "GDBEditTypeStructData.h"
#include "MainFrm.h"

// Not in the headers of this SDK
#ifndef HDF_SORTUP
#define HDF_SORTUP		0x0400
#define HDF_SORTDOWN	0x0200
#endif
#ifndef LVM_SETSELECTEDCOLUMN
#define LVM_SETSELECTEDCOLUMN	(LVM_FIRST + 140)
#endif

// Sent by the lists after a click on a check box
#define WM_SELECT_SCHEMA	(WM_USER + 100)
#define WM_SELECT_RECORD	(WM_USER + 101)

IMPLEMENT_DYNAMIC(CDeferredAttribDlg, CDialog)
BEGIN_MESSAGE_MAP(CDeferredAttribDlg, CDialog)
	ON_MESSAGE(WM_SELECT_RECORD, OnSelectRecord)
	ON_MESSAGE(WM_SELECT_SCHEMA, OnSelectSchema)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_DESTROY()
	ON_BN_CLICKED(1184, OnFind)
	ON_NOTIFY(LVN_ITEMACTIVATE, 1185, OnRecordActivate)
	ON_NOTIFY(HDN_ITEMCLICKW, 0, OnHeaderClick)
	ON_NOTIFY(LVN_DELETEITEM, 1189, OnDeleteSchemaItem)
	ON_NOTIFY(LVN_DELETEITEM, 1185, OnDeleteRecordItem)
	ON_NOTIFY(NM_CLICK, 1189, OnSchemaClick)
	ON_NOTIFY(LVN_KEYDOWN, 1189, OnSchemaKey)
	ON_NOTIFY(NM_CLICK, 1185, OnRecordClick)
	ON_NOTIFY(LVN_KEYDOWN, 1185, OnRecordKey)
	ON_NOTIFY(NM_DBLCLK, 1189, OnSchemaClick)
	ON_NOTIFY(NM_DBLCLK, 1185, OnRecordClick)
	ON_BN_CLICKED(1183, OnDelete)
END_MESSAGE_MAP()

CDeferredAttribDlg::~CDeferredAttribDlg()
{
}

// Shows the record of an attribute
void CDeferredAttribDlg::OnRecordActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CGDBEditAttrib* pAttrib = (CGDBEditAttrib*)m_Records.GetItemData(((NMITEMACTIVATE*)pNMHDR)->iItem);
	if (pAttrib)
	{
		CGDBEditRecord* pRecord = pAttrib->GetParentRecord();
		((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
	}
}

void CDeferredAttribDlg::OnDeleteSchemaItem(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CItem* pItem = (CItem*)m_Schemas.GetItemData(((NMLISTVIEW*)pNMHDR)->iItem);
	if (pItem)
		delete pItem;
}

void CDeferredAttribDlg::OnDeleteRecordItem(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CGDBEditAttrib* pAttrib = (CGDBEditAttrib*)m_Records.GetItemData(((NMLISTVIEW*)pNMHDR)->iItem);
	if (pAttrib)
		pAttrib->Release();
}

void CDeferredAttribDlg::OnSchemaClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CPoint pt;
	GetCursorPos(&pt);
	m_Schemas.ScreenToClient(&pt);
	UINT nFlags;
	int nItem = m_Schemas.HitTest(pt, &nFlags);
	if (nFlags == LVHT_ONITEMSTATEICON)
	{
		LPARAM nKeys = 0;
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			nKeys |= 2;
		if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			nKeys |= 1;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			nKeys |= 4;
		m_Schemas.LockWindowUpdate();
		PostMessage(WM_SELECT_SCHEMA, nItem, nKeys);
	}
}

void CDeferredAttribDlg::OnRecordClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CPoint pt;
	GetCursorPos(&pt);
	m_Records.ScreenToClient(&pt);
	UINT nFlags;
	int nItem = m_Records.HitTest(pt, &nFlags);
	if (nFlags == LVHT_ONITEMSTATEICON)
	{
		LPARAM nKeys = 0;
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			nKeys |= 2;
		if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			nKeys |= 1;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			nKeys |= 4;
		m_Records.LockWindowUpdate();
		PostMessage(WM_SELECT_RECORD, nItem, nKeys);
	}
}

CDeferredAttribDlg::CDeferredAttribDlg(CWnd* pParent) : CDialog(IDD_DEFERRED_ATTRIBUTES, pParent)
{
	// The authors do not initialize m_nRecordSort and m_nSchemaSort here
}

void CDeferredAttribDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1181, m_Build);
	DDX_Control(pDX, 1180, m_Operation);
	DDX_Control(pDX, 1182, m_Criteria);
	DDX_Control(pDX, 1184, m_Find);
	DDX_Control(pDX, 1183, m_Delete);
	DDX_Control(pDX, 1099, m_Grip);
	DDX_Control(pDX, IDCANCEL, m_Close);
	DDX_Control(pDX, 1190, m_SchemaLine);
	DDX_Control(pDX, 1189, m_Schemas);
	DDX_Control(pDX, 1185, m_Records);
	DDX_Control(pDX, 1186, m_RecordLine);
	DDX_Control(pDX, 1191, m_RecordLabel);
}

void CDeferredAttribDlg::MoveLine(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(&wndBottom, 0, 0, nWidth - rc.left - 16, rc.Height(), SWP_NOMOVE);
	}
}

void CDeferredAttribDlg::MoveButton(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, nWidth - rc.Width() - 16, rc.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CDeferredAttribDlg::ResizeCombo(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, 0, 0, nWidth - rc.left - 102, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}

// Keeps the window position and the builds that were searched for
void CDeferredAttribDlg::SaveWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	if (!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Left", rc.left);
		theApp.WriteProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Right", rc.right);
		theApp.WriteProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Top", rc.top);
		theApp.WriteProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Bottom", rc.bottom);
	}
	if (!IsIconic())
		theApp.WriteProfileInt(L"Dialogs\\Deferred Attribute", L"Zoomed", IsZoomed() == TRUE);
	wchar_t szKey[100];
	CString sBuild;
	for (int i = 0; i < m_Build.GetCount(); ++i)
	{
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Build.Item.%d", i);
		m_Build.GetLBText(i, sBuild);
		theApp.WriteProfileString(L"Dialogs\\Deferred Attribute", szKey, sBuild);
	}
}

void CDeferredAttribDlg::RestoreWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	rc.left = theApp.GetProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Left", rc.left);
	rc.right = theApp.GetProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Right", rc.right);
	rc.top = theApp.GetProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Top", rc.top);
	rc.bottom = theApp.GetProfileInt(L"Dialogs\\Deferred Attribute", L"Window.Bottom", rc.bottom);
	SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	if (theApp.GetProfileInt(L"Dialogs\\Deferred Attribute", L"Zoomed", 0))
		ShowWindow(SW_MAXIMIZE);
	wchar_t szKey[100];
	wchar_t szNotFound[] = L"[Not Found]";
	CString sBuild;
	int nItem = 0;
	for (;;)
	{
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Build.Item.%d", nItem);
		sBuild = theApp.GetProfileString(L"Dialogs\\Deferred Attribute", szKey, szNotFound);
		const wchar_t* szBuild = sBuild;
		if (LTStrCmp(szBuild, szNotFound) == 0)
			break;
		m_Build.AddString(sBuild);
		++nItem;
	}
}

// Puts a build in front of the list of the last ones
void CDeferredAttribDlg::AddBuild(const wchar_t* szBuild)
{
	for (int i = 0; i < m_Build.GetCount(); ++i)
	{
		CString sText;
		m_Build.GetLBText(i, sText);
		if (LTStrCmp(szBuild, sText) == 0)
		{
			m_Build.DeleteString(i);
			--i;
		}
	}
	m_Build.InsertString(0, szBuild);
	m_Build.SetCurSel(0);
}

// The builds that have an attribute of a schema. pPrev: the attribute before it, which has the same name if it is newer
static bool GetTemplateBuildRange(CGDBEditAttrib* pAttrib, CGDBEditAttrib* pPrev, int& nFirst, int& nLast)
{
	if (pAttrib->m_pParentAttrib)
		return pAttrib->m_pParentAttrib->GetChildBuildRange(pAttrib, nFirst, nLast);
	nFirst = pAttrib->m_nBuild;
	nLast = -1;
	if (!pPrev)
	{
		if (pAttrib->m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_DEFERRED)
		{
			nLast = nFirst;
			return true;
		}
	}
	else if (LTStrIEquals(pPrev->GetName(), pAttrib->GetName()))
	{
		nLast = pPrev->m_nBuild - 1;
		return true;
	}
	nLast = -1;
	return true;
}

bool CDeferredAttribDlg::AddStruct(CGDBEditTypeStructData* pStruct, CGDBEditAttrib* pAttrib, int nIndex)
{
#line 727
	LTASSERT(pAttrib, "CDeferredAttribDlg::AddStruct");
	LTASSERT(pStruct, "CDeferredAttribDlg::AddStruct");
	if (!pStruct || !pAttrib)
		return false;
	nIndex = pStruct->FindSameAttribute(pAttrib);
	for (int i = 0; i < m_Schemas.GetItemCount(); ++i)
	{
		CItem* pItem = (CItem*)m_Schemas.GetItemData(i);
		if (pItem && pItem->m_eType == CItem::TYPE_STRUCT)
		{
			if (pItem->GetStruct() == pStruct && pItem->m_nIndex == nIndex)
				return true;
			if (pItem->GetStruct()->GetStructFile() == pStruct->GetStructFile() && pItem->m_nIndex == nIndex)
				return true;
		}
	}
	CGDBEditStructFile* pStructFile = pStruct->GetStructFile();
	std::wstring sName(L"[Unknown]");
	if (pStructFile)
		pStructFile->GetName(sName);
	const wchar_t* szName = sName.c_str();
	int nCount = m_Schemas.GetItemCount();
	int nItem = m_Schemas.InsertItem(nCount, szName);
	m_Schemas.SetItemText(nItem, 2, static_cast<CGDBEditType*>(pAttrib)->GetDisplayTypeName());
	m_Schemas.SetItemText(nItem, 4, pAttrib->GetName());
	m_Schemas.SetItemText(nItem, 1, L"Struct");
	wchar_t szBuild[30];
	int nBuild = pAttrib->m_nBuild;
	LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", nBuild);
	m_Schemas.SetItemText(nItem, 3, szBuild);
	m_Schemas.SetItemData(nItem, (DWORD_PTR)new CItem(pStruct, nIndex, CItem::TYPE_STRUCT));
	return true;
}

// Takes the arrow away from the header of the last sorted column
void CDeferredAttribDlg::ClearRecordSort(CListCtrl& List, int& nSort)
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	List.SendMessage(LVM_SETSELECTEDCOLUMN, (WPARAM)-1, 0);
	switch (nSort)
	{
	case SORT_RECORD:
	case SORT_RECORD_DESCENDING:
		List.GetHeaderCtrl()->SetItem(0, &Item);
		break;
	case SORT_TYPE:
	case SORT_TYPE_DESCENDING:
		List.GetHeaderCtrl()->SetItem(1, &Item);
		break;
	case SORT_BUILD:
	case SORT_BUILD_DESCENDING:
		Item.fmt |= HDF_RIGHT;
		List.GetHeaderCtrl()->SetItem(2, &Item);
		break;
	case SORT_NAME:
	case SORT_NAME_DESCENDING:
		List.GetHeaderCtrl()->SetItem(3, &Item);
		break;
	case SORT_MODIFIED:
	case SORT_MODIFIED_DESCENDING:
		List.GetHeaderCtrl()->SetItem(4, &Item);
		break;
	}
}

// Takes the arrow away from the header of the last sorted column
void CDeferredAttribDlg::ClearSchemaSort(CListCtrl& List, int& nSort)
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	List.SendMessage(LVM_SETSELECTEDCOLUMN, (WPARAM)-1, 0);
	switch (nSort)
	{
	case SORT_SCHEMA_OWNER:
	case SORT_SCHEMA_OWNER_DESCENDING:
		List.GetHeaderCtrl()->SetItem(0, &Item);
		break;
	case SORT_SCHEMA_TYPE:
	case SORT_SCHEMA_TYPE_DESCENDING:
		List.GetHeaderCtrl()->SetItem(2, &Item);
		break;
	case SORT_SCHEMA_BUILD:
	case SORT_SCHEMA_BUILD_DESCENDING:
		Item.fmt |= HDF_RIGHT;
		List.GetHeaderCtrl()->SetItem(3, &Item);
		break;
	case SORT_SCHEMA_NAME:
	case SORT_SCHEMA_NAME_DESCENDING:
		List.GetHeaderCtrl()->SetItem(4, &Item);
		break;
	case SORT_SCHEMA_OBJECT:
	case SORT_SCHEMA_OBJECT_DESCENDING:
		List.GetHeaderCtrl()->SetItem(1, &Item);
		break;
	}
}

// A header was clicked: changes what the list is sorted by and shows the arrow
LRESULT CDeferredAttribDlg::SortRecords(CListCtrl& List, int& nSort, NMHEADER* pHeader)
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	ClearRecordSort(List, nSort);
	List.SendMessage(LVM_SETSELECTEDCOLUMN, pHeader->iItem, 0);
	switch (pHeader->iItem)
	{
	case 1:
		if (nSort == SORT_TYPE)
		{
			nSort = SORT_TYPE_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_TYPE;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 0:
		if (nSort == SORT_RECORD)
		{
			nSort = SORT_RECORD_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_RECORD;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 3:
		if (nSort == SORT_NAME)
		{
			nSort = SORT_NAME_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_NAME;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 2:
		Item.fmt |= HDF_RIGHT;
		if (nSort == SORT_BUILD)
		{
			nSort = SORT_BUILD_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_BUILD;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 4:
		if (nSort == SORT_MODIFIED)
		{
			nSort = SORT_MODIFIED_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_MODIFIED;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}
	List.GetHeaderCtrl()->SetItem(pHeader->iItem, &Item);
	return 0;
}

// A header was clicked: changes what the list is sorted by and shows the arrow
LRESULT CDeferredAttribDlg::SortSchemas(CListCtrl& List, int& nSort, NMHEADER* pHeader)
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	ClearSchemaSort(List, nSort);
	List.SendMessage(LVM_SETSELECTEDCOLUMN, pHeader->iItem, 0);
	switch (pHeader->iItem)
	{
	case 2:
		if (nSort == SORT_SCHEMA_TYPE)
		{
			nSort = SORT_SCHEMA_TYPE_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_SCHEMA_TYPE;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 0:
		if (nSort == SORT_SCHEMA_OWNER)
		{
			nSort = SORT_SCHEMA_OWNER_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_SCHEMA_OWNER;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 4:
		if (nSort == SORT_SCHEMA_NAME)
		{
			nSort = SORT_SCHEMA_NAME_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_SCHEMA_NAME;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 3:
		Item.fmt |= HDF_RIGHT;
		if (nSort == SORT_SCHEMA_BUILD)
		{
			nSort = SORT_SCHEMA_BUILD_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_SCHEMA_BUILD;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 1:
		if (nSort == SORT_SCHEMA_OBJECT)
		{
			nSort = SORT_SCHEMA_OBJECT_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			nSort = SORT_SCHEMA_OBJECT;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}
	List.GetHeaderCtrl()->SetItem(pHeader->iItem, &Item);
	return 0;
}

int CALLBACK CDeferredAttribDlg::CompareRecords(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CGDBEditType* pAttrib1 = (CGDBEditType*)lParam1;
	CGDBEditType* pAttrib2 = (CGDBEditType*)lParam2;
	CDeferredAttribDlg* pDialog = (CDeferredAttribDlg*)lParamSort;
	switch (pDialog->m_nRecordSort)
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

void CDeferredAttribDlg::OnSchemaKey(NMHDR* pNMHDR, LRESULT* pResult)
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
			m_Schemas.LockWindowUpdate();
			PostMessage(WM_SELECT_SCHEMA, m_Schemas.GetSelectionMark(), nKeys);
		}
		break;
	case 'A':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_Schemas.GetItemCount(); ++i)
				m_Schemas.SetItemState(i, LVIS_SELECTED, LVIS_SELECTED);
		}
		break;
	case 'Q':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_Schemas.GetItemCount(); ++i)
				m_Schemas.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		}
		break;
	}
}

void CDeferredAttribDlg::OnRecordKey(NMHDR* pNMHDR, LRESULT* pResult)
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
			m_Records.LockWindowUpdate();
			PostMessage(WM_SELECT_RECORD, m_Records.GetSelectionMark(), nKeys);
		}
		break;
	case 'A':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_Records.GetItemCount(); ++i)
				m_Records.SetItemState(i, LVIS_SELECTED, LVIS_SELECTED);
		}
		break;
	case 'Q':
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			for (int i = 0; i < m_Records.GetItemCount(); ++i)
				m_Records.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		}
		break;
	}
}

// Attributes can be deleted when at least one is checked
void CDeferredAttribDlg::UpdateDelete()
{
	for (int i = 0; i < m_Schemas.GetItemCount(); ++i)
	{
		if (m_Schemas.GetCheck(i))
		{
			m_Delete.EnableWindow(TRUE);
			return;
		}
	}
	for (int i = 0; i < m_Records.GetItemCount(); ++i)
	{
		if (m_Records.GetCheck(i))
		{
			m_Delete.EnableWindow(TRUE);
			return;
		}
	}
	m_Delete.EnableWindow(FALSE);
}

void CDeferredAttribDlg::RepositionControls(int cx, int cy)
{
	CRect rcSchemas;
	CRect rcRecords;
	if (::IsWindow(m_Grip.GetSafeHwnd()))
	{
		CRect rc;
		m_Grip.GetWindowRect(&rc);
		m_Grip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_Grip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	MoveLine(&m_RecordLine, cx, cy);
	MoveLine(&m_SchemaLine, cx, cy);
	MoveButton(&m_Find, cx, cy);
	MoveButton(&m_Delete, cx, cy);
	ResizeCombo(&m_Build, cx, cy);
	ResizeCombo(&m_Operation, cx, cy);
	ResizeCombo(&m_Criteria, cx, cy);
	if (::IsWindow(m_Schemas.GetSafeHwnd()))
	{
		m_Schemas.GetWindowRect(&rcSchemas);
		ScreenToClient(&rcSchemas);
	}
	if (::IsWindow(m_Records.GetSafeHwnd()))
	{
		m_Records.GetWindowRect(&rcRecords);
		ScreenToClient(&rcRecords);
	}
	int nGap = rcRecords.top - rcSchemas.bottom;
	uint32 nTotal = cy - rcSchemas.top - nGap - 50;
	uint32 nHeight = nTotal / 2;
	if (::IsWindow(m_Schemas.GetSafeHwnd()))
		m_Schemas.SetWindowPos(NULL, 0, 0, cx - rcSchemas.left - 16, nHeight, SWP_NOMOVE | SWP_NOZORDER);
	if (::IsWindow(m_Records.GetSafeHwnd()))
	{
		int nTop = rcSchemas.top + nHeight + nGap;
		m_Records.SetWindowPos(NULL, rcRecords.left, nTop, cx - rcRecords.left - 16, nHeight, SWP_NOZORDER);
	}
	if (::IsWindow(m_RecordLabel.GetSafeHwnd()))
	{
		CRect rc;
		m_RecordLabel.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_RecordLabel.SetWindowPos(NULL, rc.left, nHeight + rcSchemas.top + 16, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_RecordLine.GetSafeHwnd()))
	{
		CRect rc;
		m_RecordLine.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_RecordLine.SetWindowPos(NULL, rc.left, nHeight + rcSchemas.top + 24, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_Close.GetSafeHwnd()))
	{
		CRect rc;
		m_Close.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Close.SetWindowPos(NULL, rc.left - rc.right + cx - 16, rc.top - rc.bottom + cy - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CDeferredAttribDlg::OnDestroy()
{
	CDialog::OnDestroy();
	SaveWindowPosition();
}

bool CDeferredAttribDlg::AddRecord(CGDBEditAttrib* pAttrib)
{
	std::wstring sPath;
	CGDBEditRecord* pRecord = pAttrib->GetParentRecord();
	theApp.m_GDBEditMgr.GetRecordPath(pRecord, sPath);
	const wchar_t* szPath = sPath.c_str();
	int nCount = m_Records.GetItemCount();
	int nItem = m_Records.InsertItem(nCount, szPath);
	m_Records.SetItemText(nItem, 1, static_cast<CGDBEditType*>(pAttrib)->GetDisplayTypeName());
	m_Records.SetItemText(nItem, 3, pAttrib->GetName());
	wchar_t szBuild[30];
	uint32 nBuild = pAttrib->m_nBuild;
	LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", nBuild);
	m_Records.SetItemText(nItem, 2, szBuild);
	m_Records.SetItemText(nItem, 4, pAttrib->IsModified() ? L"True" : L"False");
	pAttrib->AddRef();
	m_Records.SetItemData(nItem, (DWORD_PTR)pAttrib);
	if (pAttrib->m_pParentAttrib)
		AddStruct((CGDBEditTypeStructData*)pAttrib->m_pParentAttrib->m_pAttribData, pAttrib, 0);
	return true;
}

// A check box was clicked: all selected lines follow
LRESULT CDeferredAttribDlg::OnSelectRecord(WPARAM wParam, LPARAM lParam)
{
	bool bCheck = m_Records.GetCheck((int)wParam) != 0;
	if (m_Records.GetItemState((int)wParam, LVIS_SELECTED) & LVIS_SELECTED)
	{
		int nItem = -1;
		for (uint32 i = 0; i < m_Records.GetSelectedCount(); ++i)
		{
			nItem = m_Records.GetNextItem(nItem, LVNI_SELECTED);
			m_Records.SetCheck(nItem, bCheck);
		}
	}
	else
	{
		for (int i = 0; i < m_Records.GetItemCount(); ++i)
			m_Records.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		m_Records.SetItemState((int)wParam, LVIS_SELECTED, LVIS_SELECTED);
	}
	::LockWindowUpdate(NULL);
	UpdateDelete();
	return 0;
}

// A check box was clicked: all selected lines follow
LRESULT CDeferredAttribDlg::OnSelectSchema(WPARAM wParam, LPARAM lParam)
{
	bool bCheck = m_Schemas.GetCheck((int)wParam) != 0;
	if (m_Schemas.GetItemState((int)wParam, LVIS_SELECTED) & LVIS_SELECTED)
	{
		int nItem = -1;
		for (uint32 i = 0; i < m_Schemas.GetSelectedCount(); ++i)
		{
			nItem = m_Schemas.GetNextItem(nItem, LVNI_SELECTED);
			m_Schemas.SetCheck(nItem, bCheck);
		}
	}
	else
	{
		for (int i = 0; i < m_Schemas.GetItemCount(); ++i)
			m_Schemas.SetItemState(i, 0, LVIS_SELECTED | LVIS_FOCUSED);
		m_Schemas.SetItemState((int)wParam, LVIS_SELECTED, LVIS_SELECTED);
	}
	::LockWindowUpdate(NULL);
	UpdateDelete();
	return 0;
}

BOOL CDeferredAttribDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_SchemaLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_RecordLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_RecordLabel.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Close.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Close.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	m_Operation.SetCurSel(0);
	m_Criteria.SetCurSel(0);
	CRect rc;
	GetWindowRect(&rc);
	m_MinSize = rc.Size();
	SetWindowPos(NULL, 0, 0, m_MinSize.cx, m_MinSize.cy, SWP_NOMOVE | SWP_NOZORDER);
	m_MinSize.cx -= 80;
	m_MinSize.cy -= 140;
	wchar_t szBuild[30];
	LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", theApp.m_GDBEditMgr.m_nBuild);
	m_Build.SetWindowText(szBuild);
	m_Build.SetEditSel(0, -1);
	m_Records.InsertColumn(0, L"Record", LVCFMT_LEFT, 250);
	m_Records.InsertColumn(1, L"Type", LVCFMT_LEFT, 100);
	m_Records.InsertColumn(2, L"Build", LVCFMT_RIGHT, 65);
	m_Records.InsertColumn(3, L"Attribute", LVCFMT_LEFT, 150);
	m_Records.InsertColumn(4, L"Modified", LVCFMT_LEFT, 90);
	m_Records.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_Schemas.InsertColumn(0, L"Schema / Struct", LVCFMT_LEFT, 250);
	m_Schemas.InsertColumn(1, L"Object", LVCFMT_LEFT, 100);
	m_Schemas.InsertColumn(2, L"Type", LVCFMT_LEFT, 100);
	m_Schemas.InsertColumn(3, L"Build", LVCFMT_RIGHT, 65);
	m_Schemas.InsertColumn(4, L"Attribute", LVCFMT_LEFT, 150);
	m_Schemas.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	RestoreWindowPosition();
	CRect rcClient;
	GetClientRect(&rcClient);
	RepositionControls(rcClient.Width(), rcClient.Height());
	m_Build.SetFocus();
	return FALSE;
}

void CDeferredAttribDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

void CDeferredAttribDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	pRect->right = max(pRect->left + m_MinSize.cx, pRect->right);
	pRect->bottom = max(pRect->top + m_MinSize.cy, pRect->bottom);
}

bool CDeferredAttribDlg::FindAttribute(CGDBEditAttrib* pAttrib, void* pUser)
{
	CDeferredAttribDlg* pDialog = (CDeferredAttribDlg*)pUser;
	if (!pDialog)
		return false;
	// The original evaluates this comparison without using its result.
	const wchar_t* szType = static_cast<CGDBEditType*>(pAttrib)->GetDisplayTypeName();
	LTStrICmp(szType, L"Struct");
	switch (pDialog->m_Criteria.GetCurSel())
	{
	case 0:
		if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pAttrib, pDialog->m_nBuild))
			return true;
		break;
	case 1:
		if (!theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pAttrib, pDialog->m_nBuild))
			return true;
		break;
	}
	switch (pDialog->m_Operation.GetCurSel())
	{
	case 0:
		if (pAttrib->m_nBuild < pDialog->m_nBuild)
		{
			pDialog->AddRecord(pAttrib);
			return true;
		}
		break;
	case 1:
		if (pAttrib->m_nBuild <= pDialog->m_nBuild)
		{
			pDialog->AddRecord(pAttrib);
			return true;
		}
		break;
	case 2:
		if (pAttrib->m_nBuild == pDialog->m_nBuild)
		{
			pDialog->AddRecord(pAttrib);
			return true;
		}
		break;
	case 3:
		if (pAttrib->m_nBuild >= pDialog->m_nBuild)
		{
			pDialog->AddRecord(pAttrib);
			return true;
		}
		break;
	case 4:
		if (pAttrib->m_nBuild > pDialog->m_nBuild)
			pDialog->AddRecord(pAttrib);
		break;
	}
	return true;
}

bool CDeferredAttribDlg::AddSchema(CGDBEditSchema* pSchema, uint32 nAttrib)
{
	const wchar_t* szName = pSchema->GetName();
	int nCount = m_Schemas.GetItemCount();
	int nItem = m_Schemas.InsertItem(nCount, szName);
	m_Schemas.SetItemText(nItem, 2, pSchema->GetTemplateRecord()->GetAttributeList()[nAttrib]->GetDisplayTypeName());
	m_Schemas.SetItemText(nItem, 4, pSchema->GetTemplateRecord()->GetAttributeList()[nAttrib]->GetName());
	m_Schemas.SetItemText(nItem, 1, L"Schema");
	wchar_t szBuild[30];
	int nBuild = pSchema->GetTemplateRecord()->GetAttributeList()[nAttrib]->m_nBuild;
	LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", nBuild);
	m_Schemas.SetItemText(nItem, 3, szBuild);
	m_Schemas.SetItemData(nItem, (DWORD_PTR)new CItem(pSchema, nAttrib, CItem::TYPE_SCHEMA));
	return true;
}

int CALLBACK CDeferredAttribDlg::CompareSchemas(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CItem* pItem1 = (CItem*)lParam1;
	CItem* pItem2 = (CItem*)lParam2;
	CDeferredAttribDlg* pDialog = (CDeferredAttribDlg*)lParamSort;
	if (pItem1->m_eType == CItem::TYPE_SCHEMA && pItem2->m_eType == CItem::TYPE_SCHEMA)
	{
		switch (pDialog->m_nSchemaSort)
		{
		case SORT_SCHEMA_TYPE:
			return LTStrICmp(pItem1->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem1->m_nIndex]->GetDisplayTypeName(), pItem2->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem2->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_TYPE_DESCENDING:
			return LTStrICmp(pItem2->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem2->m_nIndex]->GetDisplayTypeName(), pItem1->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem1->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_OWNER:
			{
				CGDBEditSchema* pLeft = pItem1->GetSchema();
				CGDBEditSchema* pRight = pItem2->GetSchema();
				const wchar_t* szName = pLeft->GetName();
				return LTStrICmp(szName, pRight->GetName());
			}
		case SORT_SCHEMA_OWNER_DESCENDING:
			{
				CGDBEditSchema* pLeft = pItem2->GetSchema();
				CGDBEditSchema* pRight = pItem1->GetSchema();
				const wchar_t* szName = pLeft->GetName();
				return LTStrICmp(szName, pRight->GetName());
			}
		case SORT_SCHEMA_NAME:
			return LTStrICmp(pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetName(), pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetName());
		case SORT_SCHEMA_NAME_DESCENDING:
			return LTStrICmp(pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetName(), pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetName());
		case SORT_SCHEMA_BUILD:
			return pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetBuild() - pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetBuild();
		case SORT_SCHEMA_BUILD_DESCENDING:
			return pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetBuild() - pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetBuild();
		default:
			return 0;
		}
	}
	else if (pItem1->m_eType == CItem::TYPE_STRUCT && pItem2->m_eType == CItem::TYPE_STRUCT)
	{
		switch (pDialog->m_nSchemaSort)
		{
		case SORT_SCHEMA_TYPE:
			return LTStrICmp(pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetDisplayTypeName(), pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_TYPE_DESCENDING:
			return LTStrICmp(pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetDisplayTypeName(), pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_OWNER:
			{
				std::wstring sOwner1;
				pItem1->GetStruct()->m_pStructFile->GetName(sOwner1);
				std::wstring sOwner2;
				pItem2->GetStruct()->m_pStructFile->GetName(sOwner2);
				return LTStrICmp(sOwner1.c_str(), sOwner2.c_str());
			}
		case SORT_SCHEMA_OWNER_DESCENDING:
			{
				std::wstring sOwner1;
				pItem1->GetStruct()->m_pStructFile->GetName(sOwner1);
				std::wstring sOwner2;
				pItem2->GetStruct()->m_pStructFile->GetName(sOwner2);
				return LTStrICmp(sOwner2.c_str(), sOwner1.c_str());
			}
		case SORT_SCHEMA_NAME:
			return LTStrICmp(pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetName(), pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetName());
		case SORT_SCHEMA_NAME_DESCENDING:
			return LTStrICmp(pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetName(), pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetName());
		case SORT_SCHEMA_BUILD:
			return pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetBuild() - pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetBuild();
		case SORT_SCHEMA_BUILD_DESCENDING:
			return pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetBuild() - pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetBuild();
		default:
			return 0;
		}
	}
	else if (pItem1->m_eType == CItem::TYPE_SCHEMA && pItem2->m_eType == CItem::TYPE_STRUCT)
	{
		switch (pDialog->m_nSchemaSort)
		{
		case SORT_SCHEMA_TYPE:
			return LTStrICmp(pItem1->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem1->m_nIndex]->GetDisplayTypeName(), pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_TYPE_DESCENDING:
			return LTStrICmp(pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetDisplayTypeName(), pItem1->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem1->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_OWNER:
			{
				std::wstring sOwner2;
				pItem2->GetStruct()->m_pStructFile->GetName(sOwner2);
				return LTStrICmp(pItem1->GetSchema()->GetName(), sOwner2.c_str());
			}
		case SORT_SCHEMA_OWNER_DESCENDING:
			{
				std::wstring sOwner2;
				pItem2->GetStruct()->m_pStructFile->GetName(sOwner2);
				return LTStrICmp(sOwner2.c_str(), pItem1->GetSchema()->GetName());
			}
		case SORT_SCHEMA_NAME:
			return LTStrICmp(pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetName(), pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetName());
		case SORT_SCHEMA_NAME_DESCENDING:
			return LTStrICmp(pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetName(), pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetName());
		case SORT_SCHEMA_BUILD:
			return pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetBuild() - pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetBuild();
		case SORT_SCHEMA_BUILD_DESCENDING:
			return pItem2->GetStruct()->m_pStructFile->m_aAttributes[pItem2->m_nIndex]->GetAttribData()->GetBuild() - pItem1->GetSchema()->GetAttribDataList()[pItem1->m_nIndex]->GetBuild();
		case SORT_SCHEMA_OBJECT:
			return -1;
		case SORT_SCHEMA_OBJECT_DESCENDING:
			return 1;
		}
	}
	else if (pItem1->m_eType == CItem::TYPE_STRUCT && pItem2->m_eType == CItem::TYPE_SCHEMA)
	{
		switch (pDialog->m_nSchemaSort)
		{
		case SORT_SCHEMA_TYPE:
			return LTStrICmp(pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetDisplayTypeName(), pItem2->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem2->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_TYPE_DESCENDING:
			return LTStrICmp(pItem2->GetSchema()->GetTemplateRecord()->GetAttributeList()[pItem2->m_nIndex]->GetDisplayTypeName(), pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetDisplayTypeName());
		case SORT_SCHEMA_OWNER:
			{
				std::wstring sOwner1;
				pItem1->GetStruct()->m_pStructFile->GetName(sOwner1);
				return LTStrICmp(sOwner1.c_str(), pItem2->GetSchema()->GetName());
			}
		case SORT_SCHEMA_OWNER_DESCENDING:
			{
				std::wstring sOwner1;
				pItem1->GetStruct()->m_pStructFile->GetName(sOwner1);
				return LTStrICmp(pItem2->GetSchema()->GetName(), sOwner1.c_str());
			}
		case SORT_SCHEMA_NAME:
			return LTStrICmp(pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetName(), pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetName());
		case SORT_SCHEMA_NAME_DESCENDING:
			return LTStrICmp(pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetName(), pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetName());
		case SORT_SCHEMA_BUILD:
			return pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetBuild() - pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetBuild();
		case SORT_SCHEMA_BUILD_DESCENDING:
			return pItem2->GetSchema()->GetAttribDataList()[pItem2->m_nIndex]->GetBuild() - pItem1->GetStruct()->m_pStructFile->m_aAttributes[pItem1->m_nIndex]->GetAttribData()->GetBuild();
		case SORT_SCHEMA_OBJECT:
			return 1;
		case SORT_SCHEMA_OBJECT_DESCENDING:
			return -1;
		}
	}
	return 0;
}

bool CDeferredAttribDlg::FindSchema(CGDBEditSchema* pSchema, void* pUser)
{
	CDeferredAttribDlg* pDialog = (CDeferredAttribDlg*)pUser;
	if (!pDialog)
		return false;
	CGDBEditAttrib* pAttrib = NULL;
	for (uint32 i = 0; i < pSchema->m_aAttribData.size(); ++i)
	{
		CGDBEditAttrib* pPrev = pAttrib;
		pAttrib = pSchema->m_pTemplateRecord->GetAttributeList()[i];
		switch (pDialog->m_Criteria.GetCurSel())
		{
		case 0:
			{
				int nFirst;
				int nLast;
				GetTemplateBuildRange(pAttrib, pPrev, nFirst, nLast);
				if ((uint32)nFirst <= (uint32)pDialog->m_nBuild && (nLast == -1 || (uint32)nLast >= (uint32)pDialog->m_nBuild) && !pAttrib->m_pAttribData->IsDeferred())
					continue;
			}
			break;
		case 1:
			{
				int nFirst;
				int nLast;
				GetTemplateBuildRange(pAttrib, pPrev, nFirst, nLast);
				if ((uint32)nFirst > (uint32)pDialog->m_nBuild || (nLast != -1 && (uint32)nLast < (uint32)pDialog->m_nBuild) || pAttrib->m_pAttribData->IsDeferred())
					continue;
			}
			break;
		}
		switch (pDialog->m_Operation.GetCurSel())
		{
		case 0:
			if (pSchema->m_aAttribData[i]->m_nBuild < pDialog->m_nBuild)
				pDialog->AddSchema(pSchema, i);
			break;
		case 1:
			if (pSchema->m_aAttribData[i]->m_nBuild <= pDialog->m_nBuild)
				pDialog->AddSchema(pSchema, i);
			break;
		case 2:
			if (pSchema->m_aAttribData[i]->m_nBuild == pDialog->m_nBuild)
				pDialog->AddSchema(pSchema, i);
			break;
		case 3:
			if (pSchema->m_aAttribData[i]->m_nBuild >= pDialog->m_nBuild)
				pDialog->AddSchema(pSchema, i);
			break;
		case 4:
			if (pSchema->m_aAttribData[i]->m_nBuild > pDialog->m_nBuild)
				pDialog->AddSchema(pSchema, i);
			break;
		default:
			continue;
		}
	}
	return true;
}

void CDeferredAttribDlg::OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	if (pNMHDR->hwndFrom == m_Records.GetHeaderCtrl()->GetSafeHwnd())
	{
		*pResult = SortRecords(m_Records, m_nRecordSort, (NMHEADER*)pNMHDR);
		m_Records.SortItems(CompareRecords, (DWORD_PTR)this);
	}
	else if (pNMHDR->hwndFrom == m_Schemas.GetHeaderCtrl()->GetSafeHwnd())
	{
		*pResult = SortSchemas(m_Schemas, m_nSchemaSort, (NMHEADER*)pNMHDR);
		m_Schemas.SortItems(CompareSchemas, (DWORD_PTR)this);
	}
}

void CDeferredAttribDlg::OnFind()
{
	CWaitCursor Wait;
	CString sBuild;
	m_Build.GetWindowText(sBuild);
	m_nBuild = _wtoi(sBuild);
	wchar_t szBuild[30];
	LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", m_nBuild);
	AddBuild(szBuild);
	m_Records.DeleteAllItems();
	ClearRecordSort(m_Records, m_nRecordSort);
	m_Schemas.DeleteAllItems();
	ClearSchemaSort(m_Schemas, m_nSchemaSort);
	m_Build.EnableWindow(FALSE);
	m_Operation.EnableWindow(FALSE);
	m_Find.EnableWindow(FALSE);
	m_Delete.EnableWindow(FALSE);
	theApp.m_GDBEditMgr.EnumerateAttributes(FindAttribute, this);
	theApp.m_GDBEditMgr.EnumerateSchemas(FindSchema, this);
	m_Build.EnableWindow(TRUE);
	m_Operation.EnableWindow(TRUE);
	m_Find.EnableWindow(TRUE);
}

// An attribute to delete. They are sorted by the owner
template<class T>
struct SDeleteAttrib
{
	bool operator<(const SDeleteAttrib& Other) const
	{
		if (m_pOwner == Other.m_pOwner)
			return false;
		return m_pOwner - Other.m_pOwner < 0;
	}

	T*				m_pOwner;
	CGDBEditAttrib*	m_pAttrib;
	uint32			m_nIndex;
};

void CDeferredAttribDlg::OnDelete()
{
	CWaitCursor Wait;
	std::vector< SDeleteAttrib<CGDBEditTypeStructData> > aStructs;
	std::vector< SDeleteAttrib<CGDBEditSchema> > aSchemas;
	for (int i = m_Schemas.GetItemCount() - 1; i >= 0; --i)
	{
		if (m_Schemas.GetCheck(i))
		{
			CItem* pItem = (CItem*)m_Schemas.GetItemData(i);
			switch (pItem->m_eType)
			{
			case CItem::TYPE_SCHEMA:
				{
					uint32 nIndex = pItem->m_nIndex;
					CGDBEditAttrib* pAttrib = pItem->GetSchema()->GetTemplateRecord()->GetAttributeList()[nIndex];
					if (pAttrib)
						pAttrib->AddRef();
					SDeleteAttrib<CGDBEditSchema> Item;
					Item.m_pAttrib = pAttrib;
					Item.m_nIndex = pItem->m_nIndex;
					Item.m_pOwner = pItem->GetSchema();
					aSchemas.push_back(Item);
					m_Schemas.DeleteItem(i);
				}
				break;
			case CItem::TYPE_STRUCT:
				{
					uint32 nIndex = pItem->m_nIndex;
					CGDBEditAttrib* pAttrib = pItem->GetStruct()->GetStructFile()->m_aAttributes[nIndex];
					if (pAttrib)
						pAttrib->AddRef();
					SDeleteAttrib<CGDBEditTypeStructData> Item;
					Item.m_pAttrib = pAttrib;
					Item.m_nIndex = pItem->m_nIndex;
					Item.m_pOwner = pItem->GetStruct();
					aStructs.push_back(Item);
					m_Schemas.DeleteItem(i);
				}
				break;
			default:
				continue;
			}
		}
	}
	std::sort(aSchemas.begin(), aSchemas.end());
	for (uint32 i = 0; i < aSchemas.size(); ++i)
	{
		if (!theApp.m_GDBEditMgr.DeleteDeferredAttribute(aSchemas[i].m_pOwner, aSchemas[i].m_nIndex))
		{
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to delete attribute.", L"Delete Failed", MB_ICONERROR);
			if (aSchemas[i].m_pAttrib)
				aSchemas[i].m_pAttrib->Release();
			return;
		}
		if (aSchemas[i].m_pAttrib)
		{
			for (int j = m_Records.GetItemCount() - 1; j >= 0; --j)
			{
				CGDBEditAttrib* pAttrib = (CGDBEditAttrib*)m_Records.GetItemData(j);
				if (pAttrib && aSchemas[i].m_pAttrib->IsSame(pAttrib))
					m_Records.DeleteItem(j);
			}
			aSchemas[i].m_pAttrib->Release();
		}
	}
	std::sort(aStructs.begin(), aStructs.end());
	for (uint32 i = 0; i < aStructs.size(); ++i)
	{
		if (!theApp.m_GDBEditMgr.DeleteDeferredAttribute(aStructs[i].m_pOwner, aStructs[i].m_nIndex))
		{
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to delete attribute.", L"Delete Failed", MB_ICONERROR);
			if (aStructs[i].m_pAttrib)
				aStructs[i].m_pAttrib->Release();
			return;
		}
		if (aStructs[i].m_pAttrib)
		{
			for (int j = m_Records.GetItemCount() - 1; j >= 0; --j)
			{
				CGDBEditAttrib* pAttrib = (CGDBEditAttrib*)m_Records.GetItemData(j);
				if (pAttrib && aStructs[i].m_pAttrib->IsSame(pAttrib))
					m_Records.DeleteItem(j);
			}
			aStructs[i].m_pAttrib->Release();
		}
	}
	UpdateDelete();
}
