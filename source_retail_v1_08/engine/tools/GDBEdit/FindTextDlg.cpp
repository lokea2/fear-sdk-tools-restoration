// Searches the whole database for a text. (The class name is the authors'; the members are reconstructed.)
#include "stdafx.h"
#include "resource.h"
#include <atlbase.h>
#include <atlconv.h>
#include "GDBEdit.h"
#include "FindTextDlg.h"
#include "GDBEditRecord.h"
#include "GDBEditType.h"
#include "MainFrm.h"

// Not in the headers of this SDK
#ifndef HDF_SORTUP
#define HDF_SORTUP		0x0400
#define HDF_SORTDOWN	0x0200
#endif

// By the type and by the value of a CGDBEditFindItem
static const wchar_t* s_aObjects[] = { L"[Category]", L"[Record]", L"[Attribute]" };
static const wchar_t* s_aSections[] = { L"Name", L"Data", L"Comment", L"Help" };

IMPLEMENT_DYNAMIC(CFindTextDlg, CDialog)
BEGIN_MESSAGE_MAP(CFindTextDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_SYSCOMMAND()
	ON_BN_CLICKED(1095, OnFind)
	ON_NOTIFY(LVN_ITEMACTIVATE, 1096, OnListActivate)
	ON_NOTIFY(LVN_DELETEITEM, 1096, OnDeleteItem)
	ON_NOTIFY(HDN_ITEMCLICKW, 0, OnHeaderClick)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

// Shows the record of a result
void CFindTextDlg::OnListActivate(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CGDBEditFindItem* pItem = (CGDBEditFindItem*)m_Results.GetItemData(((NMITEMACTIVATE*)pNMHDR)->iItem);
	switch (pItem->GetType())
	{
	case CGDBEditFindItem::TYPE_ATTRIBUTE:
		{
			CGDBEditAttrib* pAttrib = pItem->GetAttrib();
			if (pAttrib)
			{
				CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
				((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
			}
		}
		break;
	case CGDBEditFindItem::TYPE_RECORD:
		{
			CGDBEditRecord* pRecord = pItem->GetRecord();
			if (pRecord)
				((CMainFrame*)AfxGetMainWnd())->OpenRecord(pRecord, true);
		}
		break;
	}
}

void CFindTextDlg::OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	CGDBEditFindItem* pItem = (CGDBEditFindItem*)m_Results.GetItemData(((NMLISTVIEW*)pNMHDR)->iItem);
	if (pItem)
		delete pItem;
}

void CFindTextDlg::GetLocation(const CGDBEditFindItem& Item, std::wstring& sLocation)
{
	switch (Item.GetType())
	{
	case CGDBEditFindItem::TYPE_CATEGORY:
		theApp.m_GDBEditMgr.GetCategoryPath(Item.GetCategory(), sLocation);
		break;
	case CGDBEditFindItem::TYPE_RECORD:
		theApp.m_GDBEditMgr.GetRecordPath(Item.GetRecord(), sLocation);
		break;
	case CGDBEditFindItem::TYPE_ATTRIBUTE:
		{
			theApp.m_GDBEditMgr.GetRecordPath(Item.GetAttrib()->GetParentRecord(), sLocation);
			sLocation += L"/";
			CString sAttribute;
			Item.GetAttrib()->GetFullName(sAttribute, L".");
			sLocation += (const wchar_t*)sAttribute;
		}
		break;
	}
}

void CFindTextDlg::GetData(const CGDBEditFindItem& Item, std::wstring& sData)
{
	switch (Item.GetType())
	{
	case CGDBEditFindItem::TYPE_CATEGORY:
		switch (Item.GetValue())
		{
		case 0:
			sData = Item.GetCategory()->GetName();
			break;
		case 2:
			sData = Item.GetCategory()->GetComment();
			break;
		case 3:
			sData = Item.GetCategory()->GetHelpText();
			break;
		}
		break;
	case CGDBEditFindItem::TYPE_RECORD:
		switch (Item.GetValue())
		{
		case 0:
			sData = Item.GetRecord()->GetName();
			break;
		case 2:
			sData = Item.GetRecord()->GetComment();
			break;
		}
		break;
	case CGDBEditFindItem::TYPE_ATTRIBUTE:
		switch (Item.GetValue())
		{
		case 0:
			sData = Item.GetAttrib()->GetName();
			break;
		case 1:
			sData = Item.GetAttrib()->GetValue(0);
			break;
		}
		break;
	}
}

// (The authors forgot to set m_nSort, until the first click on a header it has any value.)
CFindTextDlg::CFindTextDlg(CWnd* pParent) : CDialog(194, pParent)
{
}

CFindTextDlg::~CFindTextDlg()
{
}

void CFindTextDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1076, m_Text);
	DDX_Control(pDX, 1095, m_Find);
	DDX_Control(pDX, 1077, m_Case);
	DDX_Control(pDX, 1078, m_Word);
	DDX_Control(pDX, 1080, m_Categories);
	DDX_Control(pDX, 1082, m_Attributes);
	DDX_Control(pDX, 1086, m_Comments);
	DDX_Control(pDX, 1081, m_Records);
	DDX_Control(pDX, 1083, m_Values);
	DDX_Control(pDX, 1091, m_Help);
	DDX_Control(pDX, 1096, m_Results);
	DDX_Control(pDX, 1099, m_Grip);
	DDX_Control(pDX, 1098, m_SearchLine);
	DDX_Control(pDX, 1092, m_OptionsLine);
	DDX_Control(pDX, 1097, m_ResultsLine);
	DDX_Control(pDX, IDCANCEL, m_Close);
}

bool CFindTextDlg::CreateImages()
{
	m_Images.DeleteImageList();
	m_Images.Create(16, 16, ILC_COLOR24 | ILC_MASK, 2, 0);
	m_Images.SetBkColor(GetSysColor(COLOR_WINDOW));
	HICON hWarning = (HICON)LoadImage(NULL, IDI_WARNING, IMAGE_ICON, 16, 16, LR_SHARED);
	HICON hError = (HICON)LoadImage(NULL, IDI_ERROR, IMAGE_ICON, 16, 16, LR_SHARED);
	if (hWarning)
		m_Images.Add(hWarning);
	if (hError)
		m_Images.Add(hError);
	return true;
}

void CFindTextDlg::MoveLine(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(&wndBottom, 0, 0, nWidth - rc.left - 16, rc.Height(), SWP_NOMOVE);
	}
}

void CFindTextDlg::MoveButton(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, nWidth - rc.Width() - 16, rc.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

void CFindTextDlg::ResizeCombo(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(NULL, 0, 0, nWidth - rc.left - 102, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
}

void CFindTextDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	pRect->right = max(pRect->left + m_MinSize.cx, pRect->right);
	pRect->bottom = max(pRect->top + m_MinSize.cy, pRect->bottom);
}

// A maximized window has no size grip
void CFindTextDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	switch (nID)
	{
	case SC_MAXIMIZE:
		m_Grip.ShowWindow(SW_HIDE);
		break;
	case SC_RESTORE:
		m_Grip.ShowWindow(SW_SHOW);
		break;
	}
	CDialog::OnSysCommand(nID, lParam);
}

int CALLBACK CFindTextDlg::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CGDBEditFindItem* pItem1 = (CGDBEditFindItem*)lParam1;
	CGDBEditFindItem* pItem2 = (CGDBEditFindItem*)lParam2;
	CFindTextDlg* pDialog = (CFindTextDlg*)lParamSort;
	switch (pDialog->m_nSort)
	{
	case SORT_OBJECT:
		{
			const wchar_t* sz1 = pItem1->GetType() == CGDBEditFindItem::TYPE_ATTRIBUTE ? static_cast<CGDBEditType*>(pItem1->m_pRef)->GetDisplayTypeName() : s_aObjects[pItem1->GetType()];
			const wchar_t* sz2 = pItem2->GetType() == CGDBEditFindItem::TYPE_ATTRIBUTE ? static_cast<CGDBEditType*>(pItem2->m_pRef)->GetDisplayTypeName() : s_aObjects[pItem2->GetType()];
			return LTStrICmp(sz1, sz2);
		}
	case SORT_OBJECT_DESCENDING:
		{
			const wchar_t* sz1 = pItem1->GetType() == CGDBEditFindItem::TYPE_ATTRIBUTE ? static_cast<CGDBEditType*>(pItem1->m_pRef)->GetDisplayTypeName() : s_aObjects[pItem1->GetType()];
			const wchar_t* sz2 = pItem2->GetType() == CGDBEditFindItem::TYPE_ATTRIBUTE ? static_cast<CGDBEditType*>(pItem2->m_pRef)->GetDisplayTypeName() : s_aObjects[pItem2->GetType()];
			return LTStrICmp(sz2, sz1);
		}
	case SORT_SECTION:
		return LTStrICmp(s_aSections[pItem1->GetValue()], s_aSections[pItem2->GetValue()]);
	case SORT_SECTION_DESCENDING:
		return LTStrICmp(s_aSections[pItem2->GetValue()], s_aSections[pItem1->GetValue()]);
	case SORT_LOCATION:
		{
			std::wstring sLocation1;
			pDialog->GetLocation(*pItem1, sLocation1);
			std::wstring sLocation2;
			pDialog->GetLocation(*pItem2, sLocation2);
			return LTStrICmp(sLocation1.c_str(), sLocation2.c_str());
		}
	case SORT_LOCATION_DESCENDING:
		{
			std::wstring sLocation1;
			pDialog->GetLocation(*pItem1, sLocation1);
			std::wstring sLocation2;
			pDialog->GetLocation(*pItem2, sLocation2);
			return LTStrICmp(sLocation2.c_str(), sLocation1.c_str());
		}
	case SORT_DATA:
		{
			std::wstring sData1;
			pDialog->GetData(*pItem1, sData1);
			std::wstring sData2;
			pDialog->GetData(*pItem2, sData2);
			return LTStrICmp(sData1.c_str(), sData2.c_str());
		}
	case SORT_DATA_DESCENDING:
		{
			std::wstring sData1;
			pDialog->GetData(*pItem1, sData1);
			std::wstring sData2;
			pDialog->GetData(*pItem2, sData2);
			return LTStrICmp(sData2.c_str(), sData1.c_str());
		}
	}
	return 0;
}

// Takes the arrow away from the header of the last sorted column
void CFindTextDlg::ClearSort()
{
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (m_nSort)
	{
	case SORT_OBJECT:
	case SORT_OBJECT_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(0, &Item);
		break;
	case SORT_SECTION:
	case SORT_SECTION_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(1, &Item);
		break;
	case SORT_LOCATION:
	case SORT_LOCATION_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(2, &Item);
		break;
	case SORT_DATA:
	case SORT_DATA_DESCENDING:
		m_Results.GetHeaderCtrl()->SetItem(3, &Item);
		break;
	}
}

bool CFindTextDlg::OnFound(CGDBEditFindItem Item, void* pUser)
{
	CFindTextDlg* pDialog = (CFindTextDlg*)pUser;
	int nCount = pDialog->m_Results.GetItemCount();
	int nItem = pDialog->m_Results.InsertItem(LVIF_TEXT | LVIF_IMAGE, nCount, L"", 0, 0, -1, 0);
	const wchar_t* szObject = s_aObjects[Item.GetType()];
	pDialog->m_Results.SetItemText(nItem, 0, szObject);
	const wchar_t* szSection = s_aSections[Item.GetValue()];
	pDialog->m_Results.SetItemText(nItem, 1, szSection);
	std::wstring sLocation;
	std::wstring sData;
	pDialog->GetLocation(Item, sLocation);
	pDialog->GetData(Item, sData);
	if (Item.GetType() == CGDBEditFindItem::TYPE_ATTRIBUTE)
	{
		CGDBEditType* pType = static_cast<CGDBEditType*>(Item.GetAttrib());
		const wchar_t* szType = pType->GetDisplayTypeName();
		pDialog->m_Results.SetItemText(nItem, 0, szType);
	}
	pDialog->m_Results.SetItemText(nItem, 2, sLocation.c_str());
	pDialog->m_Results.SetItemText(nItem, 3, sData.c_str());
	pDialog->m_Results.SetItemData(nItem, (DWORD_PTR)new CGDBEditFindItem(Item));
	return true;
}

// Keeps the last ten texts, the options and the place of the window
void CFindTextDlg::SaveSettings()
{
	CString sKey;
	CString sText;
	for (uint32 i = 0; i < (uint32)m_Text.GetCount() && i < 10; ++i)
	{
		sKey.Format(L"Item%d", i);
		m_Text.GetLBText(i, sText);
		theApp.WriteProfileString(L"Dialogs\\Find Text", sKey, sText);
	}
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Categories", m_Categories.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Records", m_Records.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Attributes", m_Attributes.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Values", m_Values.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Comments", m_Comments.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Help", m_Help.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"MatchCase", m_Case.GetCheck() == BST_CHECKED);
	theApp.WriteProfileInt(L"Dialogs\\Find Text", L"MatchWholeWord", m_Word.GetCheck() == BST_CHECKED);
	CRect rc;
	GetWindowRect(&rc);
	if (!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Window.Left", rc.left);
		theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Window.Right", rc.right);
		theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Window.Top", rc.top);
		theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Window.Bottom", rc.bottom);
	}
	if (!IsIconic())
		theApp.WriteProfileInt(L"Dialogs\\Find Text", L"Zoomed", IsZoomed() == TRUE);
}

void CFindTextDlg::RestoreSettings()
{
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Categories", 1))
		m_Categories.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Records", 1))
		m_Records.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Attributes", 1))
		m_Attributes.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Values", 1))
		m_Values.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Comments", 1))
		m_Comments.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Help", 1))
		m_Help.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"MatchCase", 0))
		m_Case.SetCheck(BST_CHECKED);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"MatchWholeWord", 0))
		m_Word.SetCheck(BST_CHECKED);
	CString sKey;
	CString sText;
	int nItem = 0;
	while (true)
	{
		sKey.Format(L"Item%d", nItem);
		sText = theApp.GetProfileString(L"Dialogs\\Find Text", sKey);
		if (sText.IsEmpty())
			break;
		m_Text.AddString(sText);
		++nItem;
	}
	CRect rc;
	GetWindowRect(&rc);
	rc.left = theApp.GetProfileInt(L"Dialogs\\Find Text", L"Window.Left", rc.left);
	rc.right = theApp.GetProfileInt(L"Dialogs\\Find Text", L"Window.Right", rc.right);
	rc.top = theApp.GetProfileInt(L"Dialogs\\Find Text", L"Window.Top", rc.top);
	rc.bottom = theApp.GetProfileInt(L"Dialogs\\Find Text", L"Window.Bottom", rc.bottom);
	SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	if (theApp.GetProfileInt(L"Dialogs\\Find Text", L"Zoomed", 0))
		ShowWindow(SW_MAXIMIZE);
}

BOOL CFindTextDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	CreateImages();
	m_SearchLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_OptionsLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_ResultsLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	CRect rc;
	GetWindowRect(&rc);
	m_MinSize = rc.Size();
	CRect rcLine;
	m_ResultsLine.GetWindowRect(&rcLine);
	ScreenToClient(&rcLine);
	m_MinSize.cy = rcLine.top + 80;
	m_Results.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_Results.InsertColumn(0, L"Object", LVCFMT_LEFT, 100);
	m_Results.InsertColumn(1, L"Section", LVCFMT_LEFT, 100);
	m_Results.InsertColumn(2, L"Location", LVCFMT_LEFT, 250);
	m_Results.InsertColumn(3, L"Data", LVCFMT_LEFT, 250);
	RestoreSettings();
	return TRUE;
}

void CFindTextDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	CRect rc;
	if (::IsWindow(m_Grip.GetSafeHwnd()))
	{
		m_Grip.GetWindowRect(&rc);
		m_Grip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	MoveButton(&m_Find, cx, cy);
	MoveLine(&m_OptionsLine, cx, cy);
	MoveLine(&m_SearchLine, cx, cy);
	MoveLine(&m_ResultsLine, cx, cy);
	ResizeCombo(&m_Text, cx, cy);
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
}

// The low bits say where to look, the high ones how (the dwFlags of CGDBEditMgr::FindAll)
void CFindTextDlg::OnFind()
{
	m_Results.DeleteAllItems();
	ClearSort();
	uint32 dwFlags = 0;
	if (m_Categories.GetCheck() == BST_CHECKED)
		dwFlags |= 0x01;
	if (m_Records.GetCheck() == BST_CHECKED)
		dwFlags |= 0x02;
	if (m_Attributes.GetCheck() == BST_CHECKED)
		dwFlags |= 0x04;
	if (m_Values.GetCheck() == BST_CHECKED)
		dwFlags |= 0x08;
	if (m_Comments.GetCheck() == BST_CHECKED)
		dwFlags |= 0x10;
	if (m_Help.GetCheck() == BST_CHECKED)
		dwFlags |= 0x20;
	if (m_Case.GetCheck() == BST_CHECKED)
		dwFlags |= 0x10000;
	if (m_Word.GetCheck() == BST_CHECKED)
		dwFlags |= 0x20000;
	CString sText;
	m_Text.GetWindowText(sText);
	if (sText.IsEmpty())
		return;
	int nItem = m_Text.FindStringExact(-1, sText);
	if (nItem != CB_ERR)
		m_Text.DeleteString(nItem);
	m_Text.SetCurSel(m_Text.InsertString(0, sText));
	theApp.m_GDBEditMgr.FindAll(ATL::CW2W(sText), dwFlags, OnFound, this);
}

void CFindTextDlg::OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;
	NMHEADER* pHeader = (NMHEADER*)pNMHDR;
	ClearSort();
	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	Item.fmt = HDF_STRING;
	switch (pHeader->iItem)
	{
	case 0:
		if (m_nSort == SORT_OBJECT)
		{
			m_nSort = SORT_OBJECT_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_OBJECT;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 1:
		if (m_nSort == SORT_SECTION)
		{
			m_nSort = SORT_SECTION_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_SECTION;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 2:
		if (m_nSort == SORT_LOCATION)
		{
			m_nSort = SORT_LOCATION_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_LOCATION;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	case 3:
		if (m_nSort == SORT_DATA)
		{
			m_nSort = SORT_DATA_DESCENDING;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nSort = SORT_DATA;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}
	m_Results.SortItems(CompareItems, (DWORD_PTR)this);
	m_Results.GetHeaderCtrl()->SetItem(pHeader->iItem, &Item);
}

void CFindTextDlg::OnDestroy()
{
	CDialog::OnDestroy();
	SaveSettings();
}
