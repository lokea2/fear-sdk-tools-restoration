// CArchiveTreeView: the folders of the archive.
// The class name is from the exe. Function names that are also in the assertions of the build of 2007 are from there, the others are ours
#ifndef __ARCHIVETREEVIEW_H__
#define __ARCHIVETREEVIEW_H__

#include "ArchiveConfig.h"
#include <afxole.h>
#include <shlobj.h>
#include <atlbase.h>
#include <string>

class CArchiveEditDoc;
struct SInProcInfo;

class CArchiveTreeView : public CTreeView
{
	DECLARE_DYNCREATE(CArchiveTreeView)

protected:
	CArchiveTreeView();

public:
	virtual ~CArchiveTreeView();

	virtual BOOL		PreCreateWindow(CREATESTRUCT& cs);
	virtual void		OnInitialUpdate();
	virtual void		OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);

	virtual DROPEFFECT	OnDragEnter(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual DROPEFFECT	OnDragOver(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual void		OnDragLeave();
	virtual BOOL		OnDrop(COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point);

protected:
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	// callback of the document
	static void AddFolderCallback(const char* pszName, bool bCut, void* pUser);

	// reads all folders
	void FillTree();

	// the item below hParent with this name, NULL if there is none
	HTREEITEM FindChild(HTREEITEM hParent, LPCTSTR pszName);
	// the same, but makes it
	HTREEITEM AddChild(HTREEITEM hParent, LPCTSTR pszName);
	void SortChildren(HTREEITEM hParent);

	// the item of a folder, it is made if it does not exist
	HTREEITEM AddFolder(LPCTSTR pszFolder);
	// the item of the folder that pszPath is in
	HTREEITEM FindParentFolder(LPCTSTR pszPath);
	HTREEITEM AddParentFolder(LPCTSTR pszPath);
	// the folder of an item, with a backslash at the end
	void GetFolder(HTREEITEM hItem, CString& sFolder);

	// hItem goes below hParent with all that is below it. They return the new item
	HTREEITEM MoveItem(HTREEITEM hParent, HTREEITEM hItem);
	HTREEITEM MoveBranch(HTREEITEM hParent, HTREEITEM hItem);
	bool IsBelow(HTREEITEM hParent, HTREEITEM hItem);

	// the item of the context menu or the selected one
	HTREEITEM GetCommandItem()
	{
		HTREEITEM hItem = m_hMenuItem;
		if(!hItem)
			hItem = GetTreeCtrl().GetSelectedItem();
		return hItem;
	}

	void AutoScroll();

	DROPEFFECT GetDropEffect(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	bool AddDroppedFiles(HTREEITEM hItem, HDROP hDrop);

	bool CreateFileListFromSelection(std::vector<CString>& Files, std::wstring& sFolder, HTREEITEM hTree, std::vector<std::wstring>& Folders);
	bool ComputeDragRectangle(RECT* pRect);
	bool GetDragOffset(CPoint point, POINT* pOffset);
	bool CreateDragSourceHelperImage(SHDRAGIMAGE* pshdi);

	// the files are copied into the folder hItem
	bool OnEditPaste_ArchiveEditInProc(HTREEITEM hItem, const SInProcInfo* pArchiveEditInProc, LPCTSTR pszRelativeFolder, LPCTSTR pDataBuffer, DROPEFFECT nEffect);

	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg LRESULT OnAppCommand(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnGetDragImage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnAddDroppedFiles(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnMenuClosed(WPARAM wParam, LPARAM lParam);

	afx_msg LRESULT OnArchiveAddFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveAddFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveSetActiveFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveMoveFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveCopyFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveMoveFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveDeleteFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveChanged(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveSelectCutFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveUnselectCutFolder(WPARAM wParam, LPARAM lParam);

	afx_msg void OnSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnRClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBeginDrag(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult);

	afx_msg void OnItemExtract();
	afx_msg void OnUpdateItemExtract(CCmdUI* pCmdUI);
	afx_msg void OnItemOpen();
	afx_msg void OnUpdateItemOpen(CCmdUI* pCmdUI);
	afx_msg void OnItemProperties();
	afx_msg void OnUpdateItemProperties(CCmdUI* pCmdUI);
	afx_msg void OnItemNewFolder();
	afx_msg void OnUpdateItemNewFolder(CCmdUI* pCmdUI);
	afx_msg void OnItemRename();
	afx_msg void OnUpdateItemRename(CCmdUI* pCmdUI);
	afx_msg void OnItemDelete();
	afx_msg void OnUpdateItemDelete(CCmdUI* pCmdUI);
	afx_msg void OnTreeCollapse();
	afx_msg void OnUpdateTreeCollapse(CCmdUI* pCmdUI);
	afx_msg void OnTreeExpand();
	afx_msg void OnUpdateTreeExpand(CCmdUI* pCmdUI);
	afx_msg void OnEditCopy();
	afx_msg void OnUpdateEditCopy(CCmdUI* pCmdUI);
	afx_msg void OnEditCut();
	afx_msg void OnUpdateEditCut(CCmdUI* pCmdUI);
	afx_msg void OnEditPaste();
	afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);
	afx_msg void OnViewRefresh();
	afx_msg void OnViewUp();
	afx_msg void OnUpdateViewUp(CCmdUI* pCmdUI);
	afx_msg void OnViewBack();
	afx_msg void OnUpdateViewBack(CCmdUI* pCmdUI);
	afx_msg void OnViewForward();
	afx_msg void OnUpdateViewForward(CCmdUI* pCmdUI);
	DECLARE_MESSAGE_MAP()

	CArchiveEditDoc* GetArchiveDoc() { return (CArchiveEditDoc*)m_pDocument; }

	COleDropTarget	m_DropTarget;
	UINT			m_nInProcInfo;
	UINT			m_nInProcData;
	CImageList		m_Images;
	HTREEITEM		m_hRoot;
	CMenu			m_Menu;
	CComPtr<IDropTargetHelper>	m_pDropTargetHelper;
	CPoint			m_ptDragOffset;		// of the mouse in the picture that is dragged
	HTREEITEM		m_hDragItem;
	HTREEITEM		m_hMenuItem;		// NULL without a context menu
	HTREEITEM		m_hDropItem;		// where the files of m_DropConfig go to
	CArchiveConfig	m_DropConfig;		// files that were dropped by another program
	std::wstring	m_sDropFolder;		// where they are
};

#endif
