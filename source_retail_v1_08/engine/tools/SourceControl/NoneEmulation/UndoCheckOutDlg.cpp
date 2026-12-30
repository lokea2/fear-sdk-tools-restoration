// UndoCheckOutDlg.cpp
#include "stdafx.h"
#include <string>
#include <algorithm>
#include "UndoCheckOutDlg.h"

// Sent when the check mark of a file may have changed: the item and the keys (the name is ours)
#define WM_CHECKSTATECHANGE (WM_USER + 100)

IMPLEMENT_DYNAMIC(CUndoCheckOutDlg, CDialog)

CUndoCheckOutDlg::CUndoCheckOutDlg(CWnd* pParent)
	: CDialog(CUndoCheckOutDlg::IDD, pParent)
{
}

CUndoCheckOutDlg::~CUndoCheckOutDlg()
{
}

void CUndoCheckOutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_UNDO_CHECKOUT, m_UndoCheckOut);
	DDX_Control(pDX, IDC_FILES, m_Files);
	DDX_Control(pDX, IDCANCEL, m_Cancel);
}

BEGIN_MESSAGE_MAP(CUndoCheckOutDlg, CDialog)
	ON_BN_CLICKED(IDC_UNDO_CHECKOUT, OnUndoCheckOut)
	ON_MESSAGE(WM_CHECKSTATECHANGE, OnCheckStateChange)
	ON_NOTIFY(TVN_KEYDOWN, IDC_FILES, OnTvnKeydownFiles)
	ON_NOTIFY(NM_CLICK, IDC_FILES, OnNMClickFiles)
END_MESSAGE_MAP()

int CUndoCheckOutDlg::DoModal(LPCSTR pszFile)
{
	m_pszFile = pszFile;
	return CDialog::DoModal();
}

int CUndoCheckOutDlg::DoModal(std::vector<std::string>* paFiles)
{
	m_pszFile = NULL;
	m_paFiles = paFiles;
	return CDialog::DoModal();
}

BOOL CUndoCheckOutDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// The style has to be taken away and set again, or the first check mark isn't shown
	m_Files.ModifyStyle(TVS_CHECKBOXES, 0, SWP_FRAMECHANGED);
	m_Files.ModifyStyle(0, TVS_CHECKBOXES, SWP_FRAMECHANGED);

	if (m_pszFile)
	{
		HTREEITEM hItem = m_Files.InsertItem(m_pszFile, 0, 0, TVI_ROOT, TVI_SORT);
		m_Files.SetCheck(hItem, TRUE);
		m_Files.SetItemData(hItem, 0);
	}
	else
	{
		for (uint32 i = 0; i < m_paFiles->size(); i++)
		{
			HTREEITEM hItem = m_Files.InsertItem((*m_paFiles)[i].c_str(), 0, 0, TVI_ROOT, TVI_SORT);
			m_Files.SetCheck(hItem, TRUE);
			m_Files.SetItemData(hItem, i);
		}
	}

	return TRUE;
}

void CUndoCheckOutDlg::OnUndoCheckOut()
{
	// Take the files without a check mark out of the list, the last one first
	if (!m_pszFile)
	{
		std::vector<uint32> aUnchecked;
		for (HTREEITEM hItem = m_Files.GetChildItem(TVI_ROOT); hItem; hItem = m_Files.GetNextItem(hItem, TVGN_NEXT))
		{
			if (!m_Files.GetCheck(hItem))
				aUnchecked.push_back((uint32)m_Files.GetItemData(hItem));
		}

		std::sort(aUnchecked.begin(), aUnchecked.end());

		for (int i = (int)aUnchecked.size() - 1; i >= 0; i--)
			m_paFiles->erase(m_paFiles->begin() + aUnchecked[i]);
	}

	EndDialog(IDOK);
}

LRESULT CUndoCheckOutDlg::OnCheckStateChange(WPARAM wParam, LPARAM lParam)
{
	HTREEITEM hItem = (HTREEITEM)wParam;

	bool bChecked = m_Files.GetCheck(hItem) != 0;
	m_Files.SelectItem(hItem);

	// Something else checked? (the same item is asked again every time)
	if (!bChecked)
	{
		for (HTREEITEM hOther = m_Files.GetChildItem(TVI_ROOT); hOther; hOther = m_Files.GetNextItem(hOther, TVGN_NEXT))
		{
			if (m_Files.GetCheck(hItem))
				bChecked = true;
			else
				bChecked = false;

			if (bChecked)
				break;
		}
	}

	m_UndoCheckOut.EnableWindow(bChecked);
	return 0;
}

void CUndoCheckOutDlg::OnTvnKeydownFiles(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTVKEYDOWN pKeyDown = reinterpret_cast<LPNMTVKEYDOWN>(pNMHDR);
	*pResult = 0;

	if (pKeyDown->wVKey == VK_SPACE)
	{
		uint32 nKeys = 0;
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			nKeys |= 2;
		if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			nKeys |= 1;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			nKeys |= 4;

		PostMessage(WM_CHECKSTATECHANGE, (WPARAM)m_Files.GetSelectedItem(), nKeys);
	}
}

void CUndoCheckOutDlg::OnNMClickFiles(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	uint32 nKeys = 0;
	CPoint pt;
	GetCursorPos(&pt);
	m_Files.ScreenToClient(&pt);

	UINT nFlags;
	HTREEITEM hItem = m_Files.HitTest(pt, &nFlags);
	if (nFlags == TVHT_ONITEMSTATEICON)
	{
		if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
			nKeys |= 2;
		if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			nKeys |= 1;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000)
			nKeys |= 4;

		PostMessage(WM_CHECKSTATECHANGE, (WPARAM)hItem, nKeys);
	}
}
