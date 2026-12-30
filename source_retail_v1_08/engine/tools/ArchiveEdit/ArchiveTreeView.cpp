//------------------------------------------------------------------
// ArchiveTreeView.cpp
//
// The folders of the archive. The commands of the menus are in ArchiveTreeView_Msg.cpp
//------------------------------------------------------------------
#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "ArchiveTreeView.h"
#include "DataTransfer.h"
#include "MainFrm.h"
#include "MFCUtil.h"
#include "OleArchiveDataSource.h"
#include "ltstrutils.h"
#include "resourceextensions.h"
#include "sys/win/mpstrconv.h"

// posted by AddDroppedFiles
#define WM_ADD_DROPPED_FILES	(WM_APP + 10)
// posted by OnRClick, the command of the menu comes before it
#define WM_MENU_CLOSED			(WM_APP + 20)

// the shell asks for the picture that is dragged
static const UINT s_nGetDragImage = RegisterWindowMessage(DI_GETDRAGIMAGE);

// images of the tree
enum
{
	IMAGE_ARCHIVE,
	IMAGE_FOLDER,
	IMAGE_FOLDER_OPEN
};

IMPLEMENT_DYNCREATE(CArchiveTreeView, CTreeView)

BEGIN_MESSAGE_MAP(CArchiveTreeView, CTreeView)
	ON_WM_CREATE()
	ON_MESSAGE(WM_ARCHIVE_FOLDER_ADDED, OnArchiveAddFolder)
	ON_MESSAGE(WM_ARCHIVE_FILE_ADDED, OnArchiveAddFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_CHANGED, OnArchiveSetActiveFolder)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_RENAMED, OnArchiveMoveFolder)
	ON_MESSAGE(WM_ARCHIVE_FILE_MOVED, OnArchiveMoveFile)
	ON_MESSAGE(WM_ARCHIVE_FILE_COPIED, OnArchiveCopyFile)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_DELETED, OnArchiveDeleteFolder)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_CUT, OnArchiveSelectCutFolder)
	ON_MESSAGE(WM_ARCHIVE_FOLDER_UNCUT, OnArchiveUnselectCutFolder)
	ON_MESSAGE(WM_ARCHIVE_CHANGED, OnArchiveChanged)
	ON_NOTIFY_REFLECT(TVN_SELCHANGED, OnSelChanged)
	ON_MESSAGE(WM_APPCOMMAND, OnAppCommand)
	ON_COMMAND(ID_ITEM_EXTRACT, OnItemExtract)
	ON_UPDATE_COMMAND_UI(ID_ITEM_EXTRACT, OnUpdateItemExtract)
	ON_COMMAND(ID_EDIT_CUT, OnEditCut)
	ON_UPDATE_COMMAND_UI(ID_EDIT_CUT, OnUpdateEditCut)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
	ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
	ON_COMMAND(ID_VIEW_REFRESH, OnViewRefresh)
	ON_NOTIFY_REFLECT(NM_RCLICK, OnRClick)
	ON_NOTIFY_REFLECT(TVN_BEGINDRAG, OnBeginDrag)
	ON_NOTIFY_REFLECT(TVN_BEGINRDRAG, OnBeginDrag)
	ON_COMMAND(ID_TREE_COLLAPSE, OnTreeCollapse)
	ON_UPDATE_COMMAND_UI(ID_TREE_COLLAPSE, OnUpdateTreeCollapse)
	ON_COMMAND(ID_TREE_EXPAND, OnTreeExpand)
	ON_UPDATE_COMMAND_UI(ID_TREE_EXPAND, OnUpdateTreeExpand)
	ON_COMMAND(ID_ITEM_OPEN, OnItemOpen)
	ON_UPDATE_COMMAND_UI(ID_ITEM_OPEN, OnUpdateItemOpen)
	ON_COMMAND(ID_ITEM_PROPERTIES, OnItemProperties)
	ON_UPDATE_COMMAND_UI(ID_ITEM_PROPERTIES, OnUpdateItemProperties)
	ON_COMMAND(ID_ITEM_NEW_FOLDER, OnItemNewFolder)
	ON_UPDATE_COMMAND_UI(ID_ITEM_NEW_FOLDER, OnUpdateItemNewFolder)
	ON_COMMAND(ID_ITEM_RENAME, OnItemRename)
	ON_UPDATE_COMMAND_UI(ID_ITEM_RENAME, OnUpdateItemRename)
	ON_COMMAND(ID_ITEM_DELETE, OnItemDelete)
	ON_UPDATE_COMMAND_UI(ID_ITEM_DELETE, OnUpdateItemDelete)
	ON_MESSAGE(WM_ADD_DROPPED_FILES, OnAddDroppedFiles)
	ON_MESSAGE(WM_MENU_CLOSED, OnMenuClosed)
	ON_REGISTERED_MESSAGE(s_nGetDragImage, OnGetDragImage)
	ON_NOTIFY_REFLECT(TVN_BEGINLABELEDIT, OnBeginLabelEdit)
	ON_NOTIFY_REFLECT(TVN_ENDLABELEDIT, OnEndLabelEdit)
	ON_COMMAND(ID_VIEW_UP, OnViewUp)
	ON_UPDATE_COMMAND_UI(ID_VIEW_UP, OnUpdateViewUp)
	ON_COMMAND(ID_VIEW_BACK, OnViewBack)
	ON_UPDATE_COMMAND_UI(ID_VIEW_BACK, OnUpdateViewBack)
	ON_COMMAND(ID_VIEW_FORWARD, OnViewForward)
	ON_UPDATE_COMMAND_UI(ID_VIEW_FORWARD, OnUpdateViewForward)
END_MESSAGE_MAP()

CArchiveTreeView::CArchiveTreeView()
{
	CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC_SERVER, IID_IDropTargetHelper, (void**)&m_pDropTargetHelper);
	m_hMenuItem = NULL;
	m_nInProcInfo = RegisterClipboardFormat(_T("ArchiveEditInProcInfo"));
	m_nInProcData = RegisterClipboardFormat(_T("ArchiveEditInProcData"));
}

CArchiveTreeView::~CArchiveTreeView()
{
}

BOOL CArchiveTreeView::PreCreateWindow(CREATESTRUCT& cs)
{
	return CTreeView::PreCreateWindow(cs);
}

int CArchiveTreeView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if(CTreeView::OnCreate(lpCreateStruct) == -1)
		return -1;

	m_Images.Create(16, 16, ILC_COLOR24 | ILC_MASK, 3, 0);
	m_Images.SetBkColor(GetSysColor(COLOR_WINDOW));
	m_Images.Add((HICON)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_ARCHIVE), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));

	SHFILEINFO Info;
	SHGetFileInfo(_T("C:\\Windows"), FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
	m_Images.Add(Info.hIcon);
	DestroyIcon(Info.hIcon);
	SHGetFileInfo(_T("C:\\Windows"), FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_OPENICON | SHGFI_USEFILEATTRIBUTES);
	m_Images.Add(Info.hIcon);
	DestroyIcon(Info.hIcon);
	GetTreeCtrl().SetImageList(&m_Images, TVSIL_NORMAL);

	ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Menu.LoadMenu(IDR_TREE);
	m_DropTarget.Register(this);
	return 0;
}

void CArchiveTreeView::OnInitialUpdate()
{
	CTreeView::OnInitialUpdate();
	FillTree();
}

void CArchiveTreeView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
}

LRESULT CArchiveTreeView::OnAppCommand(WPARAM wParam, LPARAM lParam)
{
	switch(GET_APPCOMMAND_LPARAM(lParam))
	{
	case APPCOMMAND_BROWSER_BACKWARD:
		if(GetArchiveDoc())
			GetArchiveDoc()->GoBack();
		break;

	case APPCOMMAND_BROWSER_FORWARD:
		if(GetArchiveDoc())
			GetArchiveDoc()->GoForward();
		break;

	case APPCOMMAND_BROWSER_REFRESH:
		FillTree();
		break;
	}
	return 0;
}

void CArchiveTreeView::FillTree()
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;

	CWaitCursor Wait;
	GetTreeCtrl().DeleteAllItems();

	TCHAR szName[256];
	LTStrCpy(szName, pDoc->GetTitle(), LTARRAYSIZE(szName));
	CResExtUtil::StripFileExtension(szName, LTARRAYSIZE(szName));
	m_hRoot = GetTreeCtrl().InsertItem(szName, IMAGE_ARCHIVE, IMAGE_ARCHIVE);
	GetTreeCtrl().SetItemState(m_hRoot, TVIS_EXPANDED | TVIS_BOLD, TVIS_EXPANDED | TVIS_BOLD);
	GetTreeCtrl().SetItemData(m_hRoot, (DWORD_PTR)m_hRoot);

	pDoc->EnumerateFolders(AddFolderCallback, this);
}

void CArchiveTreeView::AddFolderCallback(const char* pszName, bool bCut, void* pUser)
{
	CArchiveTreeView* pThis = (CArchiveTreeView*)pUser;
	if(!pThis)
		return;

	std::vector<std::string> Parts;
	TokenizeString(pszName, Parts, "\\/");
	HTREEITEM hItem = pThis->m_hRoot;
	for(uint32 nPart = 1; nPart < Parts.size(); ++nPart)
	{
		if(!Parts[nPart].empty())
		{
			hItem = pThis->AddChild(hItem, MPA2W(Parts[nPart].c_str()));
			pThis->GetTreeCtrl().SetItemState(hItem, bCut ? TVIS_CUT : 0, TVIS_CUT);
		}
	}
}

int CALLBACK CArchiveTreeView::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	CArchiveTreeView* pThis = (CArchiveTreeView*)lParamSort;
	if(!pThis)
		return 0;
	if(!lParam1)
		return -1;
	if(!lParam2)
		return 1;

	CString sName1 = pThis->GetTreeCtrl().GetItemText((HTREEITEM)lParam1);
	CString sName2 = pThis->GetTreeCtrl().GetItemText((HTREEITEM)lParam2);
	return LTStrICmp(sName1, sName2);
}

void CArchiveTreeView::SortChildren(HTREEITEM hParent)
{
	TVSORTCB Sort;
	Sort.hParent = hParent;
	Sort.lParam = (LPARAM)this;
	Sort.lpfnCompare = CompareItems;
	GetTreeCtrl().SortChildrenCB(&Sort);
}

HTREEITEM CArchiveTreeView::FindChild(HTREEITEM hParent, LPCTSTR pszName)
{
	HTREEITEM hItem = GetTreeCtrl().GetChildItem(hParent);
	while(hItem)
	{
		CString sName = GetTreeCtrl().GetItemText(hItem);
		if(LTStrIEquals(sName, pszName))
			return hItem;
		hItem = GetTreeCtrl().GetNextSiblingItem(hItem);
	}
	return NULL;
}

HTREEITEM CArchiveTreeView::AddChild(HTREEITEM hParent, LPCTSTR pszName)
{
	HTREEITEM hItem = GetTreeCtrl().GetChildItem(hParent);
	while(hItem)
	{
		CString sName = GetTreeCtrl().GetItemText(hItem);
		if(LTStrIEquals(sName, pszName))
			return hItem;
		hItem = GetTreeCtrl().GetNextSiblingItem(hItem);
	}

	hItem = GetTreeCtrl().InsertItem(pszName, IMAGE_FOLDER, IMAGE_FOLDER_OPEN, hParent);
	GetTreeCtrl().SetItemData(hItem, (DWORD_PTR)hItem);
	SortChildren(hParent);
	return hItem;
}

HTREEITEM CArchiveTreeView::AddFolder(LPCTSTR pszFolder)
{
	std::vector<std::wstring> Parts;
	TokenizeString(pszFolder, Parts, _T("\\/"));
	HTREEITEM hItem = m_hRoot;
	for(uint32 nPart = 1; nPart < Parts.size(); ++nPart)
	{
		if(!Parts[nPart].empty())
			hItem = AddChild(hItem, Parts[nPart].c_str());
	}
	return hItem;
}

HTREEITEM CArchiveTreeView::FindParentFolder(LPCTSTR pszPath)
{
	std::vector<std::wstring> Parts;
	TokenizeString(pszPath, Parts, _T("\\/"));
	HTREEITEM hItem = m_hRoot;
	for(uint32 nPart = 1; nPart < Parts.size() - 1; ++nPart)
	{
		if(!Parts[nPart].empty())
		{
			hItem = FindChild(hItem, Parts[nPart].c_str());
			if(!hItem)
				return NULL;
		}
	}
	return hItem;
}

HTREEITEM CArchiveTreeView::AddParentFolder(LPCTSTR pszPath)
{
	std::vector<std::wstring> Parts;
	TokenizeString(pszPath, Parts, _T("\\/"));
	HTREEITEM hItem = m_hRoot;
	for(uint32 nPart = 1; nPart < Parts.size() - 1; ++nPart)
	{
		if(!Parts[nPart].empty())
		{
			hItem = AddChild(hItem, Parts[nPart].c_str());
			if(!hItem)
				return NULL;
		}
	}
	return hItem;
}

void CArchiveTreeView::GetFolder(HTREEITEM hItem, CString& sFolder)
{
	CString sSeparator(_T("\\"));
	sFolder = _T("\\");
	while(hItem)
	{
		HTREEITEM hParent = GetTreeCtrl().GetParentItem(hItem);
		if(!hParent || hParent == TVI_ROOT)
			break;

		CString sName = GetTreeCtrl().GetItemText(hItem);
		sFolder = sSeparator + sName + sFolder;
		hItem = hParent;
	}
}

bool CArchiveTreeView::IsBelow(HTREEITEM hParent, HTREEITEM hItem)
{
	HTREEITEM hChild = GetTreeCtrl().GetChildItem(hParent);
	while(hChild)
	{
		if(hChild == hItem)
			return true;
		if(GetTreeCtrl().GetChildItem(hChild) && IsBelow(hChild, hItem))
			return true;
		hChild = GetTreeCtrl().GetNextSiblingItem(hChild);
	}
	return false;
}

HTREEITEM CArchiveTreeView::MoveBranch(HTREEITEM hParent, HTREEITEM hItem)
{
	CString sName = GetTreeCtrl().GetItemText(hItem);
	UINT nState = GetTreeCtrl().GetItemState(hItem, 0xFFFF);
	int nImage;
	int nSelectedImage;
	GetTreeCtrl().GetItemImage(hItem, nImage, nSelectedImage);
	DWORD_PTR dwData = GetTreeCtrl().GetItemData(hItem);
	GetTreeCtrl().SetItemData(hItem, 0);

	HTREEITEM hNew = GetTreeCtrl().InsertItem(sName, nImage, nSelectedImage, hParent);
	GetTreeCtrl().SetItemState(hNew, nState, 0xFFFF);
	GetTreeCtrl().SetItemData(hNew, dwData);

	HTREEITEM hChild = GetTreeCtrl().GetChildItem(hItem);
	while(hChild)
	{
		MoveBranch(hNew, hChild);
		hChild = GetTreeCtrl().GetNextSiblingItem(hChild);
	}
	GetTreeCtrl().DeleteItem(hItem);
	return hNew;
}

HTREEITEM CArchiveTreeView::MoveItem(HTREEITEM hParent, HTREEITEM hItem)
{
	CString sParent = GetTreeCtrl().GetItemText(hParent);
	CString sName = GetTreeCtrl().GetItemText(hItem);

	if(hParent == GetTreeCtrl().GetParentItem(hItem))
		return hItem;
	if(IsBelow(hItem, hParent))
		return NULL;
	return MoveBranch(hParent, hItem);
}

LRESULT CArchiveTreeView::OnArchiveAddFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;

	std::vector<std::wstring> Parts;
	TokenizeString(pszFolder, Parts, _T("\\/"));
	HTREEITEM hItem = m_hRoot;
	for(uint32 nPart = 1; nPart < Parts.size(); ++nPart)
	{
		if(!Parts[nPart].empty())
			hItem = AddChild(hItem, Parts[nPart].c_str());
	}
	Invalidate();
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveAddFile(WPARAM wParam, LPARAM lParam)
{
	SArchiveFileInfo* pFile = (SArchiveFileInfo*)wParam;
	if(!pFile)
		return 0;

	std::vector<std::wstring> Parts;
	TokenizeString(pFile->m_pszFile, Parts, _T("\\/"));
	HTREEITEM hItem = m_hRoot;
	for(int nPart = 1; nPart < (int)Parts.size() - 1; ++nPart)
	{
		if(!Parts[nPart].empty())
			hItem = AddChild(hItem, Parts[nPart].c_str());
	}
	Invalidate();
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveSetActiveFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;

	HTREEITEM hItem = AddFolder(pszFolder);
	if(hItem)
		GetTreeCtrl().SelectItem(hItem);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveDeleteFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;

	HTREEITEM hItem = AddFolder(pszFolder);
	if(hItem)
		GetTreeCtrl().DeleteItem(hItem);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveMoveFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolderOld = (LPCTSTR)wParam;
	LPCTSTR pszFolderNew = (LPCTSTR)lParam;
	if(!pszFolderOld)
		return 0;
	if(!pszFolderNew)
		return 0;

	HTREEITEM hItem = AddFolder(pszFolderOld);
	if(!hItem)
		return 0;
	CString sName = GetTreeCtrl().GetItemText(hItem);
	HTREEITEM hParent = FindParentFolder(pszFolderNew);
	if(!hParent)
		return 0;
	CString sParent = GetTreeCtrl().GetItemText(hParent);
	hItem = MoveItem(hParent, hItem);
	if(!hItem)
		return 0;
	std::vector<std::wstring> Parts;
	TokenizeString(pszFolderNew, Parts, _T("\\/"));
	GetTreeCtrl().SetItemText(hItem, Parts[Parts.size() - 1].c_str());
	SortChildren(hParent);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveMoveFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFileOld = (LPCTSTR)wParam;
	LPCTSTR pszFileNew = (LPCTSTR)lParam;
	if(!pszFileOld)
		return 0;
	if(!pszFileNew)
		return 0;

	AddParentFolder(pszFileNew);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveCopyFile(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFileOld = (LPCTSTR)wParam;
	LPCTSTR pszFileNew = (LPCTSTR)lParam;
	if(!pszFileOld)
		return 0;
	if(!pszFileNew)
		return 0;

	AddParentFolder(pszFileNew);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveSelectCutFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;

	HTREEITEM hItem = AddFolder(pszFolder);
	if(hItem)
		GetTreeCtrl().SetItemState(hItem, TVIS_CUT, TVIS_CUT);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveUnselectCutFolder(WPARAM wParam, LPARAM lParam)
{
	LPCTSTR pszFolder = (LPCTSTR)wParam;
	if(!pszFolder)
		return 0;

	HTREEITEM hItem = AddFolder(pszFolder);
	if(hItem)
		GetTreeCtrl().SetItemState(hItem, 0, TVIS_CUT);
	return 0;
}

LRESULT CArchiveTreeView::OnArchiveChanged(WPARAM wParam, LPARAM lParam)
{
	// the archive may have a new name
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(pDoc && m_hRoot)
	{
		TCHAR szName[256];
		LTStrCpy(szName, pDoc->GetTitle(), LTARRAYSIZE(szName));
		CResExtUtil::StripFileExtension(szName, LTARRAYSIZE(szName));
		GetTreeCtrl().SetItemText(m_hRoot, szName);
	}
	return 0;
}

void CArchiveTreeView::OnSelChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMTREEVIEW* pTreeView = (NMTREEVIEW*)pNMHDR;
	*pResult = 0;

	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(pDoc)
	{
		CString sFolder;
		GetFolder(pTreeView->itemNew.hItem, sFolder);
		pDoc->SetFolder(sFolder);
	}
}

void CArchiveTreeView::OnRClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	CPoint ptScreen;
	GetCursorPos(&ptScreen);
	CPoint ptClient(ptScreen);
	ScreenToClient(&ptClient);

	UINT nFlags = 0;
	m_hMenuItem = GetTreeCtrl().HitTest(ptClient, &nFlags);
	if(m_hMenuItem && !(nFlags & TVHT_NOWHERE))
	{
		CMenu* pMenu = m_Menu.GetSubMenu(0);
		if(pMenu)
		{
			// the first entry
			if(GetTreeCtrl().GetChildItem(m_hMenuItem) && (GetTreeCtrl().GetItemState(m_hMenuItem, TVIS_EXPANDED) & TVIS_EXPANDED))
			{
				MENUITEMINFO Info = { 0 };
				Info.cbSize = sizeof(Info);
				Info.fMask = MIIM_ID | MIIM_STRING;
				Info.wID = ID_TREE_COLLAPSE;
				Info.dwTypeData = _T("Coll&apse");
				pMenu->SetMenuItemInfo(0, &Info, TRUE);
			}
			else
			{
				MENUITEMINFO Info = { 0 };
				Info.cbSize = sizeof(Info);
				Info.fMask = MIIM_ID | MIIM_STRING;
				Info.wID = ID_TREE_EXPAND;
				Info.dwTypeData = _T("Exp&and");
				pMenu->SetMenuItemInfo(0, &Info, TRUE);
			}
			pMenu->SetDefaultItem(0, TRUE);
			pMenu->TrackPopupMenu(TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, GetParentFrame());
		}
	}
	PostMessage(WM_MENU_CLOSED);
}

LRESULT CArchiveTreeView::OnMenuClosed(WPARAM wParam, LPARAM lParam)
{
	m_hMenuItem = NULL;
	return 0;
}

void CArchiveTreeView::OnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMTVDISPINFO* pInfo = (NMTVDISPINFO*)pNMHDR;
	*pResult = 0;
	if(pInfo->item.hItem == m_hRoot)
		*pResult = TRUE;

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(pFrame)
		pFrame->m_bAccelerators = false;
}

void CArchiveTreeView::OnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMTVDISPINFO* pInfo = (NMTVDISPINFO*)pNMHDR;
	*pResult = 0;

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(pFrame)
		pFrame->m_bAccelerators = true;

	if(!pInfo)
		return;
	if(!pInfo->item.pszText)
		return;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	IArchiveTree* pArchiveTree = pDoc->GetArchiveTree();
	if(!pArchiveTree)
		return;

	CString sFolder;
	GetFolder(pInfo->item.hItem, sFolder);
	HTREEITEM hParent = GetTreeCtrl().GetParentItem(pInfo->item.hItem);
	CString sNewFolder;
	GetFolder(hParent, sNewFolder);
	sNewFolder += pInfo->item.pszText;
	sFolder.Delete(sFolder.GetLength() - 1);

	HRESULT hResult = pArchiveTree->FolderExists(CComBSTR(sNewFolder));
	if(SUCCEEDED(hResult))
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_RENAME_FOLDER_TITLE, IDS_RENAME_FOLDER, sNewFolder);
		PostMessage(TVM_EDITLABEL, 0, (LPARAM)pInfo->item.hItem);
	}
	else
	{
		LPCTSTR pszNewFolder = sNewFolder;
		LPCTSTR pszFolder = sFolder;
		*pResult = pDoc->MoveFolder(pszFolder, pszNewFolder);
	}
}

DROPEFFECT CArchiveTreeView::GetDropEffect(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	HTREEITEM hItem = GetTreeCtrl().HitTest(point);
	if(!hItem)
		return DROPEFFECT_NONE;

	if(pDataObject->IsDataAvailable(m_nInProcInfo))
	{
		HGLOBAL hInfo = pDataObject->GetGlobalData(m_nInProcInfo);
		if(hInfo)
		{
			SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hInfo);
			if(pInfo && pInfo->m_nProcessID == GetCurrentProcessId())
			{
				GlobalUnlock(hInfo);
				if(GetAsyncKeyState(VK_CONTROL) & 0x8000)
					return DROPEFFECT_COPY;
				return DROPEFFECT_MOVE;
			}
			GlobalUnlock(hInfo);
		}
	}
	return pDataObject->IsDataAvailable(CF_HDROP) ? DROPEFFECT_COPY : DROPEFFECT_NONE;
}

DROPEFFECT CArchiveTreeView::OnDragEnter(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	DROPEFFECT nEffect = GetDropEffect(pDataObject, dwKeyState, point);
	if(m_pDropTargetHelper)
	{
		POINT pt = point;
		m_pDropTargetHelper->DragEnter(GetSafeHwnd(), pDataObject->GetIDataObject(FALSE), &pt, nEffect);
	}
	return nEffect;
}

DROPEFFECT CArchiveTreeView::OnDragOver(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	DROPEFFECT nEffect = GetDropEffect(pDataObject, dwKeyState, point);
	if(m_pDropTargetHelper)
	{
		POINT pt = point;
		m_pDropTargetHelper->DragOver(&pt, nEffect);
	}
	AutoScroll();

	CPoint ptClient;
	GetCursorPos(&ptClient);
	ScreenToClient(&ptClient);
	HTREEITEM hItem = GetTreeCtrl().HitTest(ptClient);
	if(hItem)
		GetTreeCtrl().SelectDropTarget(hItem);
	return nEffect;
}

void CArchiveTreeView::OnDragLeave()
{
	if(m_pDropTargetHelper)
		m_pDropTargetHelper->DragLeave();
	GetTreeCtrl().SelectDropTarget(NULL);
}

BOOL CArchiveTreeView::OnDrop(COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point)
{
	if(m_pDropTargetHelper)
	{
		POINT pt = point;
		m_pDropTargetHelper->Drop(pDataObject->GetIDataObject(FALSE), &pt, dropEffect);
	}
	GetTreeCtrl().SelectDropTarget(NULL);

	HTREEITEM hItem = GetTreeCtrl().HitTest(point);
	if(!hItem)
		return FALSE;

	if(pDataObject->IsDataAvailable(m_nInProcInfo) && pDataObject->IsDataAvailable(m_nInProcData))
	{
		HGLOBAL hInfo = pDataObject->GetGlobalData(m_nInProcInfo);
		if(hInfo)
		{
			SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hInfo);
			if(pInfo && pInfo->m_nProcessID == GetCurrentProcessId())
			{
				HGLOBAL hData = pDataObject->GetGlobalData(m_nInProcData);
				if(hData)
				{
					LPCTSTR pszFolder = (LPCTSTR)(pInfo + 1);
					LPCTSTR pData = (LPCTSTR)GlobalLock(hData);
					if(pData)
					{
						if(OnEditPaste_ArchiveEditInProc(hItem, pInfo, pszFolder, pData, dropEffect))
						{
							GlobalUnlock(hData);
							GlobalUnlock(hInfo);
							return TRUE;
						}
					}
					GlobalUnlock(hData);
				}
			}
			GlobalUnlock(hInfo);
		}
	}

	if(pDataObject->IsDataAvailable(CF_HDROP))
	{
		CWaitCursor Wait;
		HDROP hDrop = (HDROP)pDataObject->GetGlobalData(CF_HDROP);
		if(!hDrop)
			return FALSE;
		return AddDroppedFiles(hItem, hDrop);
	}
	return CTreeView::OnDrop(pDataObject, dropEffect, point);
}

bool CArchiveTreeView::AddDroppedFiles(HTREEITEM hItem, HDROP hDrop)
{
	CWaitCursor Wait;
	UINT nFiles = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
	if(!nFiles)
		return false;

	m_DropConfig.Clear();

	TCHAR szFile[1024];
	DragQueryFile(hDrop, 0, szFile, LTARRAYSIZE(szFile));
	TCHAR szDrive[_MAX_DRIVE];
	TCHAR szDir[1024];
	_tsplitpath(szFile, szDrive, szDir, NULL, NULL);
	CString sFolder(szDrive);
	sFolder += szDir;
	m_DropConfig.m_sFolder = (LPCTSTR)sFolder;

	for(UINT nFile = 0; nFile < nFiles; ++nFile)
	{
		DragQueryFile(hDrop, nFile, szFile, LTARRAYSIZE(szFile));
		DWORD dwAttributes = GetFileAttributes(szFile);
		if(dwAttributes != INVALID_FILE_ATTRIBUTES && (dwAttributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			CString sSubFolder(szFile);
			sSubFolder += _T("\\");
			m_DropConfig.AddFolderInclude(sSubFolder, CArchiveConfig::INCLUDE_FILES | CArchiveConfig::INCLUDE_FOLDERS);
		}
		else
		{
			CString sFile(szFile);
			sFile.Delete(0, sFolder.GetLength());
			m_DropConfig.AddFileInclude(sFile, true);
		}
	}

	if(!GetArchiveDoc())
		return false;

	// the other program waits until the drop is done, so the files are added later
	LPCTSTR pszFolder = sFolder;
	m_sDropFolder = pszFolder;
	m_hDropItem = hItem;
	PostMessage(WM_ADD_DROPPED_FILES);
	return true;
}

LRESULT CArchiveTreeView::OnAddDroppedFiles(WPARAM wParam, LPARAM lParam)
{
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(pDoc)
	{
		CString sFolder;
		GetFolder(m_hDropItem, sFolder);
		LPCTSTR pszSource = m_sDropFolder.c_str();
		LPCTSTR pszFolder = sFolder;
		pDoc->AddFiles(pszFolder, pszSource, &m_DropConfig);
		m_DropConfig.Clear();
	}
	return 0;
}

bool CArchiveTreeView::CreateFileListFromSelection(std::vector<CString>& Files, std::wstring& sFolder, HTREEITEM hTree, std::vector<std::wstring>& Folders)
{
	if(!hTree)
		return false;
	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return false;

	CString sTree;
	GetFolder(hTree, sTree);
	Folders.push_back((LPCTSTR)sTree);

	// sFolder is the folder above
	sTree.Delete(sTree.GetLength() - 1);
	sFolder = sTree;
	std::wstring::size_type nEnd = sFolder.find_last_of(_T('\\'));
	if(nEnd != std::wstring::npos)
		sFolder.erase(nEnd + 1, sFolder.size() - nEnd - 1);
	sTree += _T("\\");

	LPCTSTR pszTree = sTree;
	pDoc->AddFilesWithinFolderToList(Files, pszTree, sFolder.c_str(), NULL);
	return true;
}

bool CArchiveTreeView::ComputeDragRectangle(RECT* pRect)
{
	if(!pRect)
		return false;

	CImageList* pImage = GetTreeCtrl().CreateDragImage(m_hDragItem);
	if(!pImage)
		return false;

	GetTreeCtrl().GetItemRect(m_hDragItem, pRect, TRUE);
	pRect->left -= 16;
	IMAGEINFO ImageInfo;
	pImage->GetImageInfo(0, &ImageInfo);
	pRect->right = pRect->left + (ImageInfo.rcImage.right - ImageInfo.rcImage.left);
	pRect->bottom = pRect->top + (ImageInfo.rcImage.bottom - ImageInfo.rcImage.top);
	delete pImage;
	return true;
}

bool CArchiveTreeView::GetDragOffset(CPoint point, POINT* pOffset)
{
	CRect Rect;
	ComputeDragRectangle(&Rect);
	pOffset->x = point.x - Rect.left;
	pOffset->y = point.y - Rect.top;
	return true;
}

bool CArchiveTreeView::CreateDragSourceHelperImage(SHDRAGIMAGE* pshdi)
{
	if(!pshdi)
		return false;

	CRect Rect;
	ComputeDragRectangle(&Rect);
	COLORREF Color = GetSysColor(COLOR_WINDOW);

	HDC hScreen = ::GetDC(GetSafeHwnd());
	HDC hDC = CreateCompatibleDC(hScreen);
	::ReleaseDC(GetSafeHwnd(), hScreen);

	void* pBits = NULL;
	BITMAPINFO Info;
	Info.bmiHeader.biSize = sizeof(Info.bmiHeader);
	Info.bmiHeader.biWidth = Rect.Width();
	Info.bmiHeader.biHeight = Rect.Height();
	Info.bmiHeader.biPlanes = 1;
	Info.bmiHeader.biBitCount = 24;
	Info.bmiHeader.biCompression = BI_RGB;
	Info.bmiHeader.biSizeImage = 0;
	Info.bmiHeader.biXPelsPerMeter = 0;
	Info.bmiHeader.biYPelsPerMeter = 0;
	Info.bmiHeader.biClrUsed = 0;
	Info.bmiHeader.biClrImportant = 0;
	HBITMAP hBitmap = CreateDIBSection(NULL, &Info, DIB_RGB_COLORS, &pBits, NULL, 0);
	HGDIOBJ hOldBitmap = SelectObject(hDC, hBitmap);

	CRect FillArea(0, 0, Rect.Width(), Rect.Height());
	CBrush Brush(Color);
	::FillRect(hDC, &FillArea, Brush);

	CImageList* pImage = GetTreeCtrl().CreateDragImage(m_hDragItem);
	pImage->SetBkColor(Color);
	IMAGEINFO ImageInfo;
	pImage->GetImageInfo(0, &ImageInfo);
	CRect ImageRect(ImageInfo.rcImage);
	::DrawIconEx(hDC, 0, 0, pImage->ExtractIcon(0), ImageRect.Width(), ImageRect.Height(), 0, NULL, DI_NORMAL);
	delete pImage;

	SelectObject(hDC, hOldBitmap);
	DeleteDC(hDC);

	pshdi->crColorKey = Color;
	pshdi->hbmpDragImage = hBitmap;
	pshdi->sizeDragImage = Rect.Size();
	return true;
}

LRESULT CArchiveTreeView::OnGetDragImage(WPARAM wParam, LPARAM lParam)
{
	SHDRAGIMAGE* pImage = (SHDRAGIMAGE*)lParam;
	if(pImage)
	{
		CreateDragSourceHelperImage(pImage);
		pImage->ptOffset = m_ptDragOffset;
	}
	return 0;
}

void CArchiveTreeView::OnBeginDrag(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMTREEVIEW* pTreeView = (NMTREEVIEW*)pNMHDR;
	*pResult = 0;

	CArchiveEditDoc* pDoc = GetArchiveDoc();
	if(!pDoc)
		return;
	HTREEITEM hItem = pTreeView->itemNew.hItem;
	if(!hItem)
		return;

	std::vector<CString> Files;
	std::wstring sFolder;
	std::vector<std::wstring> Folders;
	if(CreateFileListFromSelection(Files, sFolder, hItem, Folders))
	{
		m_hDragItem = pTreeView->itemNew.hItem;
		GetDragOffset(pTreeView->ptDrag, &m_ptDragOffset);
		CDataTransfer::Get().DoDragDrop(pDoc, Files, Folders, sFolder.c_str(), NULL, GetSafeHwnd(), &pTreeView->ptDrag);
	}
}

void CArchiveTreeView::AutoScroll()
{
	static DWORD s_dwLastScroll = 0;
	DWORD dwTime = GetTickCount();
	if(dwTime - s_dwLastScroll < 100)
		return;
	s_dwLastScroll = dwTime;

	CRect Rect;
	GetClientRect(&Rect);
	CPoint point;
	GetCursorPos(&point);
	ScreenToClient(&point);

	int nHeight = GetSystemMetrics(SM_CYHSCROLL);
	int nWidth = GetSystemMetrics(SM_CXVSCROLL);
	if(point.y > Rect.Height() - nHeight)
		SendMessage(WM_VSCROLL, SB_LINEDOWN, 1);
	else if(point.y < nHeight)
		SendMessage(WM_VSCROLL, SB_LINEUP, 1);
	if(point.x > Rect.Width() - nWidth)
		SendMessage(WM_HSCROLL, SB_LINERIGHT, 1);
	else if(point.x < nWidth)
		SendMessage(WM_HSCROLL, SB_LINELEFT, 1);
}
