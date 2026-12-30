//------------------------------------------------------------------
// ArchiveTreeView_Msg.cpp
//
// The commands of the tree of folders
//------------------------------------------------------------------
#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveTreeView.h"
#include "DataTransfer.h"
#include "OleArchiveDataSource.h"
#include "PropertiesGeneralPage.h"
#include "PropertiesRootPage.h"
#include "PropertiesSheet.h"
#include "ltstrutils.h"

void CArchiveTreeView::OnViewRefresh()
{
	FillTree();
}

void CArchiveTreeView::OnViewUp()
{
	if(GetArchiveDoc())
		GetArchiveDoc()->GoUp();
}

void CArchiveTreeView::OnUpdateViewUp(CCmdUI* pCmdUI)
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

void CArchiveTreeView::OnViewBack()
{
	if(GetArchiveDoc())
		GetArchiveDoc()->GoBack();
}

void CArchiveTreeView::OnUpdateViewBack(CCmdUI* pCmdUI)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	pCmdUI->Enable(pDoc->CanGoBack());
}

void CArchiveTreeView::OnViewForward()
{
	if(GetArchiveDoc())
		GetArchiveDoc()->GoForward();
}

void CArchiveTreeView::OnUpdateViewForward(CCmdUI* pCmdUI)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	pCmdUI->Enable(pDoc->CanGoForward());
}

bool CArchiveTreeView::OnEditPaste_ArchiveEditInProc(HTREEITEM hItem, const SInProcInfo* pArchiveEditInProc, LPCTSTR pszRelativeFolder, LPCTSTR pDataBuffer, DROPEFFECT nEffect)
{
	if(!pArchiveEditInProc || !pszRelativeFolder || !pDataBuffer)
		return false;

	CWaitCursor Wait;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return false;

	CString sFolder;
	GetFolder(hItem, sFolder);
	LPCTSTR pszFolder = sFolder;
	return pDoc->CopyFilesFromInProcData(pArchiveEditInProc, pszRelativeFolder, pszFolder, pDataBuffer, nEffect);
}

void CArchiveTreeView::OnTreeCollapse()
{
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;
	GetTreeCtrl().Expand(hItem, TVE_COLLAPSE);
}

void CArchiveTreeView::OnUpdateTreeCollapse(CCmdUI* pCmdUI)
{
	HTREEITEM hItem = GetCommandItem();
	HTREEITEM hChild = GetTreeCtrl().GetChildItem(hItem);
	pCmdUI->Enable(hItem && hChild);
}

void CArchiveTreeView::OnTreeExpand()
{
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;
	if(GetTreeCtrl().GetChildItem(hItem))
		GetTreeCtrl().Expand(hItem, TVE_EXPAND);
}

void CArchiveTreeView::OnUpdateTreeExpand(CCmdUI* pCmdUI)
{
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
	{
		pCmdUI->Enable(FALSE);
		return;
	}
	HTREEITEM hChild = GetTreeCtrl().GetChildItem(hItem);
	pCmdUI->Enable(hChild != NULL);
}

void CArchiveTreeView::OnItemOpen()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;

	CString sFolder;
	GetFolder(hItem, sFolder);
	pDoc->SetFolder(sFolder);
	GetTreeCtrl().SelectItem(hItem);
}

void CArchiveTreeView::OnUpdateItemOpen(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetCommandItem() != NULL);
}

void CArchiveTreeView::OnItemNewFolder()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;

	CString sFolder;
	GetFolder(hItem, sFolder);
	CString sName(_T("New Folder"));
	pDoc->CreateFolder(sName, sFolder);

	HTREEITEM hNew = AddChild(hItem, sName);
	if(hNew)
	{
		GetTreeCtrl().EnsureVisible(hNew);
		GetTreeCtrl().EditLabel(hNew);
	}
}

void CArchiveTreeView::OnUpdateItemNewFolder(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetCommandItem() != NULL);
}

void CArchiveTreeView::OnItemRename()
{
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;
	if(hItem != m_hRoot)
		GetTreeCtrl().EditLabel(hItem);
}

void CArchiveTreeView::OnUpdateItemRename(CCmdUI* pCmdUI)
{
	HTREEITEM hItem = GetCommandItem();
	pCmdUI->Enable(hItem && hItem != m_hRoot);
}

void CArchiveTreeView::OnEditPaste()
{
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;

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
							if(OnEditPaste_ArchiveEditInProc(hItem, pInfo, (LPCTSTR)(pInfo + 1), pData, nEffect))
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
				AddDroppedFiles(hItem, hDrop);
			CloseClipboard();
		}
	}
}

void CArchiveTreeView::OnUpdateEditPaste(CCmdUI* pCmdUI)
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

void CArchiveTreeView::OnItemExtract()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;

	CString sFolder;
	GetFolder(hItem, sFolder);
	sFolder.Delete(sFolder.GetLength() - 1);
	std::wstring sParent(sFolder);
	std::wstring::size_type nEnd = sParent.find_last_of(_T('\\'));
	if(nEnd != std::wstring::npos)
		sParent.erase(nEnd + 1, sParent.size() - nEnd - 1);
	sFolder += _T("\\");

	LPCTSTR pszFolder = sFolder;
	std::vector<CString> Files;
	pDoc->AddFilesWithinFolderToList(Files, pszFolder, sParent.c_str(), NULL);
	pDoc->Extract(Files, sParent.c_str());
}

void CArchiveTreeView::OnUpdateItemExtract(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetCommandItem() != NULL);
}

void CArchiveTreeView::OnEditCut()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = GetCommandItem();

	std::vector<CString> Files;
	std::wstring sFolder;
	std::vector<std::wstring> Folders;
	if(CreateFileListFromSelection(Files, sFolder, hItem, Folders))
		CDataTransfer::Get().CopyToClipboard(pDoc, Files, Folders, sFolder.c_str(), true);
}

void CArchiveTreeView::OnUpdateEditCut(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetCommandItem() != NULL);
}

void CArchiveTreeView::OnEditCopy()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = GetCommandItem();

	std::vector<CString> Files;
	std::wstring sFolder;
	std::vector<std::wstring> Folders;
	if(CreateFileListFromSelection(Files, sFolder, hItem, Folders))
		CDataTransfer::Get().CopyToClipboard(pDoc, Files, Folders, sFolder.c_str(), false);
}

void CArchiveTreeView::OnUpdateEditCopy(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetCommandItem() != NULL);
}

void CArchiveTreeView::OnItemProperties()
{
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	CWaitCursor Wait;
	CString sName = GetTreeCtrl().GetItemText(hItem);
	CString sFolder;
	GetFolder(hItem, sFolder);
	sFolder.Delete(sFolder.GetLength() - 1);
	std::wstring sParent(sFolder);
	std::wstring::size_type nEnd = sParent.find_last_of(_T('\\'));
	if(nEnd != std::wstring::npos)
		sParent.erase(nEnd + 1, sParent.size() - nEnd - 1);
	sFolder += _T("\\");

	LPCTSTR pszFolder = sFolder;
	int nFolders = 1;
	std::vector<CString> Files;
	pDoc->AddFilesWithinFolderToList(Files, pszFolder, sParent.c_str(), &nFolders);
	if(hItem == m_hRoot)
	{
		CPropertiesSheet Sheet(_T("Properties"));
		CPropertiesRootPage Page(pDoc, &Files, sParent.c_str(), nFolders);
		Sheet.AddPage(&Page);
		Sheet.DoModal();
	}
	else
	{
		CPropertiesSheet Sheet(_T("Properties"));
		LPCTSTR pszName = sName;
		CPropertiesGeneralPage Page(pDoc, &Files, sParent.c_str(), nFolders, pszName);
		Sheet.AddPage(&Page);
		Sheet.DoModal();
	}
}

void CArchiveTreeView::OnUpdateItemProperties(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetCommandItem() != NULL);
}

void CArchiveTreeView::OnItemDelete()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = GetCommandItem();
	if(!hItem)
		return;
	if(hItem == m_hRoot)
		return;

	std::vector<std::wstring> Files;
	std::vector<std::wstring> Folders;
	CString sFolder;
	GetFolder(hItem, sFolder);
	Folders.push_back((LPCTSTR)sFolder);
	pDoc->Delete(Files, Folders);
}

void CArchiveTreeView::OnUpdateItemDelete(CCmdUI* pCmdUI)
{
	HTREEITEM hItem = GetCommandItem();
	pCmdUI->Enable(hItem && hItem != m_hRoot);
}
