//------------------------------------------------------------------
// ArchiveListView_Msg.cpp
//
// The commands of the list of files
//------------------------------------------------------------------
#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveListView.h"
#include "DataTransfer.h"
#include "OleArchiveDataSource.h"
#include "PropertiesGeneralPage.h"
#include "PropertiesRootPage.h"
#include "PropertiesSheet.h"
#include "ltstrutils.h"

void CArchiveListView::OnItemExtract()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	uint32 nSelected = GetListCtrl().GetSelectedCount();
	if(!nSelected)
		return;

	std::vector<CString> Files;
	int nItem = -1;
	for(uint32 nSelection = 0; nSelection < nSelected; ++nSelection)
	{
		nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
		if(nItem == -1)
			break;

		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			continue;

		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			Files.push_back(GetListCtrl().GetItemText(nItem, COLUMN_NAME));
			break;

		case SListItem::TYPE_FOLDER:
			{
				std::wstring sFolder(pDoc->GetActiveFolder());
				sFolder += GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				sFolder += _T("\\");
				pDoc->AddFilesWithinFolderToList(Files, sFolder.c_str(), pDoc->GetActiveFolder(), NULL);
			}
			break;
		}
	}
	pDoc->Extract(Files, pDoc->GetActiveFolder());
}

void CArchiveListView::OnUpdateItemExtract(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetListCtrl().GetSelectedCount() > 0);
}

void CArchiveListView::OnEditCopy()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	std::vector<CString> Files;
	std::vector<std::wstring> Folders;
	CreateFileListFromSelection(Files, Folders);
	CDataTransfer::Get().CopyToClipboard(pDoc, Files, Folders, pDoc->GetActiveFolder(), false);
}

void CArchiveListView::OnUpdateEditCopy(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetListCtrl().GetSelectedCount() > 0);
}

void CArchiveListView::OnEditCut()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	std::vector<CString> Files;
	std::vector<std::wstring> Folders;
	CreateFileListFromSelection(Files, Folders);
	CDataTransfer::Get().CopyToClipboard(pDoc, Files, Folders, pDoc->GetActiveFolder(), true);
}

void CArchiveListView::OnUpdateEditCut(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetListCtrl().GetSelectedCount() > 0);
}

bool CArchiveListView::OnEditPaste_ArchiveEditInProc(int nItem, const SInProcInfo* pArchiveEditInProc, LPCTSTR pszRelativeFolder, LPCTSTR pDataBuffer, DROPEFFECT nEffect)
{
	if(!pArchiveEditInProc || !pszRelativeFolder || !pDataBuffer)
		return false;

	CWaitCursor Wait;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return false;

	std::wstring sFolder(pDoc->GetActiveFolder());
	if(nItem != -1)
	{
		CString sName = GetListCtrl().GetItemText(nItem, COLUMN_NAME);
		sFolder += (LPCTSTR)sName;
		sFolder += _T("\\");
	}
	return pDoc->CopyFilesFromInProcData(pArchiveEditInProc, pszRelativeFolder, sFolder.c_str(), pDataBuffer, nEffect);
}

void CArchiveListView::OnEditPaste()
{
	if(IsClipboardFormatAvailable(m_nInProcInfo) && IsClipboardFormatAvailable(m_nInProcData))
	{
		DROPEFFECT nEffect = CDataTransfer::Get().GetPreferredDropEffect();
		if(OpenClipboard())
		{
			HANDLE hInfo = GetClipboardData(m_nInProcInfo);
			if(hInfo)
			{
				SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hInfo);
				if(pInfo && pInfo->m_nProcessID == GetCurrentProcessId())
				{
					HANDLE hData = GetClipboardData(m_nInProcData);
					if(hData)
					{
						LPCTSTR pData = (LPCTSTR)GlobalLock(hData);
						if(pData)
						{
							if(OnEditPaste_ArchiveEditInProc(-1, pInfo, (LPCTSTR)(pInfo + 1), pData, nEffect))
							{
								GlobalUnlock(hData);
								GlobalUnlock(hInfo);
								CloseClipboard();
								CDataTransfer::Get().PasteSucceeded();
								return;
							}
						}
						GlobalUnlock(hData);
					}
				}
				GlobalUnlock(hInfo);
			}
			CloseClipboard();
		}
	}

	if(IsClipboardFormatAvailable(CF_HDROP))
	{
		if(OpenClipboard())
		{
			HDROP hDrop = (HDROP)GetClipboardData(CF_HDROP);
			if(hDrop)
				AddDroppedFiles(hDrop);
			CloseClipboard();
		}
	}
}

void CArchiveListView::OnUpdateEditPaste(CCmdUI* pCmdUI)
{
	if(IsClipboardFormatAvailable(m_nInProcInfo))
	{
		if(OpenClipboard())
		{
			HANDLE hInfo = GetClipboardData(m_nInProcInfo);
			if(hInfo)
			{
				SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hInfo);
				if(pInfo && pInfo->m_nProcessID == GetCurrentProcessId())
				{
					GlobalUnlock(hInfo);
					pCmdUI->Enable(TRUE);
					CloseClipboard();
					return;
				}
				GlobalUnlock(hInfo);
			}
			CloseClipboard();
		}
	}
	pCmdUI->Enable(IsClipboardFormatAvailable(CF_HDROP));
}

void CArchiveListView::OnArrangeName()
{
	ClearSortArrow();
	if(m_Sort.m_nColumn == COLUMN_NAME)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = COLUMN_NAME;
	GetListCtrl().SortItems(CompareItems, (LPARAM)this);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_Sort.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_Sort.m_nColumn, &Item);
	SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
}

void CArchiveListView::OnUpdateArrangeName(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_Sort.m_nColumn == COLUMN_NAME);
}

void CArchiveListView::OnArrangeType()
{
	ClearSortArrow();
	if(m_Sort.m_nColumn == COLUMN_TYPE)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = COLUMN_TYPE;
	GetListCtrl().SortItems(CompareItems, (LPARAM)this);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_Sort.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_Sort.m_nColumn, &Item);
	SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
}

void CArchiveListView::OnUpdateArrangeType(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_Sort.m_nColumn == COLUMN_TYPE);
}

void CArchiveListView::OnArrangeCompressed()
{
	ClearSortArrow();
	if(m_Sort.m_nColumn == COLUMN_COMPRESSED)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = COLUMN_COMPRESSED;
	GetListCtrl().SortItems(CompareItems, (LPARAM)this);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_Sort.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_Sort.m_nColumn, &Item);
	SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
}

void CArchiveListView::OnUpdateArrangeCompressed(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_Sort.m_nColumn == COLUMN_COMPRESSED);
}

void CArchiveListView::OnArrangeUncompressed()
{
	ClearSortArrow();
	if(m_Sort.m_nColumn == COLUMN_UNCOMPRESSED)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = COLUMN_UNCOMPRESSED;
	GetListCtrl().SortItems(CompareItems, (LPARAM)this);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_Sort.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_Sort.m_nColumn, &Item);
	SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
}

void CArchiveListView::OnUpdateArrangeUncompressed(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_Sort.m_nColumn == COLUMN_UNCOMPRESSED);
}

void CArchiveListView::OnArrangeRatio()
{
	ClearSortArrow();
	if(m_Sort.m_nColumn == COLUMN_RATIO)
		m_Sort.m_bAscending = !m_Sort.m_bAscending;
	else
		m_Sort.m_bAscending = true;
	m_Sort.m_nColumn = COLUMN_RATIO;
	GetListCtrl().SortItems(CompareItems, (LPARAM)this);

	CHeaderCtrl* pHeader = GetListCtrl().GetHeaderCtrl();
	if(!pHeader)
		return;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	pHeader->GetItem(m_Sort.m_nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	if(m_Sort.m_bAscending)
		Item.fmt |= HDF_SORTUP;
	else
		Item.fmt |= HDF_SORTDOWN;
	pHeader->SetItem(m_Sort.m_nColumn, &Item);
	SendMessage(LVM_SETSELECTEDCOLUMN, m_Sort.m_nColumn);
}

void CArchiveListView::OnUpdateArrangeRatio(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_Sort.m_nColumn == COLUMN_RATIO);
}

void CArchiveListView::OnItemProperties()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	CWaitCursor Wait;
	std::vector<CString> Files;
	int nFolders = 0;
	int nSelectedFiles = 0;
	int nSelectedFolders = 0;
	std::wstring sName;
	uint32 nSelected = GetListCtrl().GetSelectedCount();
	if(!nSelected)
	{
		// the current folder
		nFolders = 1;
		std::wstring sFolder(pDoc->GetActiveFolder());
		std::vector<std::wstring> Parts;
		TokenizeString(sFolder.c_str(), Parts, _T("\\/"));
		if(Parts.size() >= 2)
			sName = Parts[Parts.size() - 2];

		std::wstring::size_type nEnd = sFolder.find_last_of(_T('\\'));
		if(nEnd != std::wstring::npos)
			sFolder.erase(nEnd, sFolder.size());
		nEnd = sFolder.find_last_of(_T('\\'));
		if(nEnd != std::wstring::npos)
			sFolder.erase(nEnd + 1, sFolder.size());

		pDoc->AddFilesWithinFolderToList(Files, pDoc->GetActiveFolder(), sFolder.c_str(), &nFolders);
		if(sFolder.empty())
		{
			CPropertiesSheet Sheet(_T("Properties"));
			CPropertiesRootPage Page(pDoc, &Files, sFolder.c_str(), nFolders);
			Sheet.AddPage(&Page);
			Sheet.DoModal();
		}
		else
		{
			CPropertiesSheet Sheet(_T("Properties"));
			CPropertiesGeneralPage Page(pDoc, &Files, sFolder.c_str(), nFolders, sName.c_str());
			Sheet.AddPage(&Page);
			Sheet.DoModal();
		}
	}
	else
	{
		int nItem = -1;
		for(uint32 nSelection = 0; nSelection < nSelected; ++nSelection)
		{
			nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
			if(nItem == -1)
				break;

			SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
			if(!pItem)
				continue;

			switch(pItem->m_eType)
			{
			case SListItem::TYPE_FILE:
				++nSelectedFiles;
				Files.push_back(GetListCtrl().GetItemText(nItem, COLUMN_NAME));
				break;

			case SListItem::TYPE_FOLDER:
				{
					++nFolders;
					++nSelectedFolders;
					std::wstring sFolder(pDoc->GetActiveFolder());
					sFolder += GetListCtrl().GetItemText(nItem, COLUMN_NAME);
					sFolder += _T("\\");
					if(sName.empty())
						sName = GetListCtrl().GetItemText(nItem, COLUMN_NAME);
					pDoc->AddFilesWithinFolderToList(Files, sFolder.c_str(), pDoc->GetActiveFolder(), &nFolders);
				}
				break;
			}
		}

		if(nSelectedFiles == 0 && nSelectedFolders == 1)
		{
			CPropertiesSheet Sheet(_T("Properties"));
			CPropertiesGeneralPage Page(pDoc, &Files, pDoc->GetActiveFolder(), nFolders, sName.c_str());
			Sheet.AddPage(&Page);
			Sheet.DoModal();
		}
		else
		{
			CPropertiesSheet Sheet(_T("Properties"));
			CPropertiesGeneralPage Page(pDoc, &Files, pDoc->GetActiveFolder(), nFolders);
			Sheet.AddPage(&Page);
			Sheet.DoModal();
		}
	}
}

void CArchiveListView::OnUpdateItemProperties(CCmdUI* pCmdUI)
{
}

void CArchiveListView::OnViewRefresh()
{
	int nMode = GetViewMode();
	bool bList = nMode == LV_VIEW_LIST || nMode == LV_VIEW_DETAILS;
	if(bList)
	{
		CRect Rect;
		GetListCtrl().GetViewRect(&Rect);
		FillList(true);
	}
	else
	{
		CPoint ptOrigin;
		GetListCtrl().GetOrigin(&ptOrigin);
		FillList(true);
	}
}

void CArchiveListView::OnItemOpen()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	int nItem = -1;
	for(uint32 nSelection = 0; nSelection < GetListCtrl().GetSelectedCount(); ++nSelection)
	{
		nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
		if(nItem == -1)
			return;

		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			return;

		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			{
				CString sName = GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				pDoc->ExecuteFileInActiveFolder(sName);
			}
			break;

		case SListItem::TYPE_FOLDER:
			{
				CString sFolder(pDoc->GetActiveFolder());
				CString sName = GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				sFolder += (LPCTSTR)sName;
				pDoc->SetFolder(sFolder);
			}
			break;
		}
	}
}

void CArchiveListView::OnUpdateItemOpen(CCmdUI* pCmdUI)
{
	int nFolders = 0;
	int nFiles = 0;
	int nItem = -1;
	for(uint32 nSelection = 0; nSelection < GetListCtrl().GetSelectedCount(); ++nSelection)
	{
		nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
		if(nItem == -1)
			break;

		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			return;

		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			++nFiles;
			break;

		case SListItem::TYPE_FOLDER:
			++nFolders;
			break;
		}
	}

	// files or one folder
	if((nFolders == 0 && nFiles == 0) || (nFolders && nFiles) || nFolders > 1)
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CArchiveListView::OnItemNewFolder()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	CString sName(_T("New Folder"));
	pDoc->CreateFolder(sName, pDoc->GetActiveFolder());

	uint32 nItems = GetListCtrl().GetItemCount();
	for(uint32 nItem = 0; nItem < nItems; ++nItem)
	{
		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			continue;

		if(pItem->m_eType == SListItem::TYPE_FOLDER && LTStrIEquals(GetListCtrl().GetItemText(nItem, COLUMN_NAME), sName))
		{
			GetListCtrl().EditLabel(nItem);
			break;
		}
	}
}

void CArchiveListView::OnItemSelectAll()
{
	GetListCtrl().SetItemState(-1, LVIS_SELECTED, LVIS_SELECTED);
}

void CArchiveListView::OnUpdateItemSelectAll(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetListCtrl().GetItemCount() > 0);
}

void CArchiveListView::OnItemRename()
{
	if(GetListCtrl().GetSelectedCount() == 1)
	{
		int nItem = GetListCtrl().GetNextItem(-1, LVNI_SELECTED);
		if(nItem != -1)
			GetListCtrl().EditLabel(nItem);
	}
}

void CArchiveListView::OnUpdateItemRename(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetListCtrl().GetSelectedCount() == 1);
}

void CArchiveListView::OnItemDelete()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	std::vector<std::wstring> Files;
	std::vector<std::wstring> Folders;
	uint32 nSelected = GetListCtrl().GetSelectedCount();
	int nItem = -1;
	for(uint32 nSelection = 0; nSelection < nSelected; ++nSelection)
	{
		nItem = GetListCtrl().GetNextItem(nItem, LVNI_SELECTED);
		if(nItem == -1)
			break;

		SListItem* pItem = (SListItem*)GetListCtrl().GetItemData(nItem);
		if(!pItem)
			continue;

		switch(pItem->m_eType)
		{
		case SListItem::TYPE_FILE:
			{
				std::wstring sFile(pDoc->GetActiveFolder());
				sFile += GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				Files.push_back(sFile);
			}
			break;

		case SListItem::TYPE_FOLDER:
			{
				std::wstring sFolder(pDoc->GetActiveFolder());
				sFolder += GetListCtrl().GetItemText(nItem, COLUMN_NAME);
				Folders.push_back(sFolder);
			}
			break;
		}
	}
	pDoc->Delete(Files, Folders);
}

void CArchiveListView::OnUpdateItemDelete(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetListCtrl().GetSelectedCount() != 0);
}

void CArchiveListView::OnViewUp()
{
	if(GetArchiveDoc())
		GetArchiveDoc()->GoUp();
}

void CArchiveListView::OnUpdateViewUp(CCmdUI* pCmdUI)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	CString sFolder(pDoc->GetActiveFolder());
	if(sFolder.IsEmpty() || sFolder == _T("\\"))
		pCmdUI->Enable(FALSE);
	else
		pCmdUI->Enable(TRUE);
}

void CArchiveListView::OnViewBack()
{
	if(GetArchiveDoc())
		GetArchiveDoc()->GoBack();
}

void CArchiveListView::OnUpdateViewBack(CCmdUI* pCmdUI)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	pCmdUI->Enable(pDoc->CanGoBack());
}

void CArchiveListView::OnViewForward()
{
	if(GetArchiveDoc())
		GetArchiveDoc()->GoForward();
}

void CArchiveListView::OnUpdateViewForward(CCmdUI* pCmdUI)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	pCmdUI->Enable(pDoc->CanGoForward());
}
