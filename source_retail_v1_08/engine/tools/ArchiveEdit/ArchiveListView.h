// CArchiveListView: the files and folders of the current folder.
// The class name is from the exe. Function names that are also in the assertions of the build of 2007 are from there, the others are ours
#ifndef __ARCHIVELISTVIEW_H__
#define __ARCHIVELISTVIEW_H__

#include "ArchiveConfig.h"
#include "ArchiveListViewDropSource.h"
#include "engine/GDISurface.h"
#include <afxole.h>
#include <shlobj.h>
#include <atlbase.h>
#include <string>

class CArchiveEditDoc;
struct SArchiveFileInfo;
struct SInProcInfo;

// the item data of a row
struct SListItem
{
	enum EType
	{
		TYPE_FOLDER,
		TYPE_FILE
	};

	SListItem(EType eType, LPCTSTR pszName, LPCTSTR pszType, uint64 nSize, uint64 nPackedSize, int nCompression, int nRatio) :
		m_eType(eType), m_sName(pszName), m_sType(pszType), m_nSize(nSize), m_nPackedSize(nPackedSize), m_nCompression(nCompression), m_nRatio(nRatio) {}

	EType	m_eType;
	CString	m_sName;
	CString	m_sType;		// what the shell calls it
	uint64	m_nSize;
	uint64	m_nPackedSize;
	int		m_nCompression;
	int		m_nRatio;		// percent that is saved
};

class CArchiveListView : public CListView
{
	DECLARE_DYNCREATE(CArchiveListView)

protected:
	CArchiveListView();

public:
	virtual ~CArchiveListView();

	enum
	{
		COLUMN_NAME,
		COLUMN_TYPE,
		COLUMN_UNCOMPRESSED,
		COLUMN_COMPRESSED,
		COLUMN_RATIO,
		COLUMN_LEVEL,
		NUM_COLUMNS
	};

	struct SSort
	{
		int		m_nColumn;		// -1 for none
		bool	m_bAscending;
	};

	// one of LV_VIEW_...
	int GetViewMode()
	{
		if(m_bComCtl6)
			return SendMessage(LVM_GETVIEW);

		return GetStyle() & LVS_TYPEMASK;
	}

	void SetViewMode(int nMode)
	{
		if(m_bComCtl6)
			SendMessage(LVM_SETVIEW, nMode);
		else
			ModifyStyle(LVS_TYPEMASK, nMode == LV_VIEW_TILE ? LV_VIEW_ICON : nMode);
	}

	// view mode and columns in the registry
	void LoadViewMode();
	void SaveViewMode();

	virtual BOOL		PreCreateWindow(CREATESTRUCT& cs);
	virtual void		OnInitialUpdate();
	virtual void		OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);

	virtual DROPEFFECT	OnDragEnter(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual DROPEFFECT	OnDragOver(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual void		OnDragLeave();
	virtual BOOL		OnDrop(COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point);

	afx_msg void OnArrangeName();
	afx_msg void OnUpdateArrangeName(CCmdUI* pCmdUI);
	afx_msg void OnArrangeType();
	afx_msg void OnUpdateArrangeType(CCmdUI* pCmdUI);
	afx_msg void OnArrangeCompressed();
	afx_msg void OnUpdateArrangeCompressed(CCmdUI* pCmdUI);
	afx_msg void OnArrangeUncompressed();
	afx_msg void OnUpdateArrangeUncompressed(CCmdUI* pCmdUI);
	afx_msg void OnArrangeRatio();
	afx_msg void OnUpdateArrangeRatio(CCmdUI* pCmdUI);

protected:
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	// callbacks of the document
	static void AddFileCallback(const char* pszName, uint64 nPackedSize, uint64 nSize, int nCompression, bool bCut, void* pUser);
	static void AddFolderCallback(const char* pszName, bool bCut, void* pUser);

	// reads the current folder
	void FillList(bool bKeepSort);
	void AddFile(LPCTSTR pszFile);
	void AddFolder(LPCTSTR pszName);
	int FindFile(LPCTSTR pszFile);
	int FindFolder(LPCTSTR pszFolder);
	void SetTileColumns(int nItem);

	void ClearSortArrow();

	void SetWatermark();
	void UpdateStatusBar();
	bool ShowContextMenu();
	void AutoScroll();

	DROPEFFECT GetDropEffect(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	bool GetDropFolder(CPoint point, std::wstring& sFolder);
	bool AddDroppedFiles(HDROP hDrop);

	void CreateFileListFromSelection(std::vector<CString>& Files, std::vector<std::wstring>& Folders);
	bool ComputeDragRectangle(RECT* pRect);
	bool GetDragOffset(CPoint point, POINT* pOffset);
	bool CreateDragSourceHelperImage(SHDRAGIMAGE* pshdi);

	// the files are copied into the folder of the row nItem, -1 for the current one
	bool OnEditPaste_ArchiveEditInProc(int nItem, const SInProcInfo* pArchiveEditInProc, LPCTSTR pszRelativeFolder, LPCTSTR pDataBuffer, DROPEFFECT nEffect);

	afx_msg void OnStyleChanged(int nStyleType, LPSTYLESTRUCT lpStyleStruct);
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnDestroy();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg LRESULT OnAppCommand(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnGetDragImage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnAddDroppedFiles(WPARAM wParam, LPARAM lParam);

	afx_msg LRESULT OnArchiveAddFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveAddFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveSetActiveFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveSetCompression(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveMoveFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveCopyFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveMoveFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveCopyFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveDeleteFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveDeleteFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveChanged(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveSelectCutFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveSelectCutFolder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveUnselectCutFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnArchiveUnselectCutFolder(WPARAM wParam, LPARAM lParam);

	afx_msg void OnItemActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnColumnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBeginDrag(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBeginRDrag(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemChanging(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult);

	afx_msg void OnItemExtract();
	afx_msg void OnUpdateItemExtract(CCmdUI* pCmdUI);
	afx_msg void OnItemProperties();
	afx_msg void OnUpdateItemProperties(CCmdUI* pCmdUI);
	afx_msg void OnViewRefresh();
	afx_msg void OnItemNewFolder();
	afx_msg void OnItemOpen();
	afx_msg void OnUpdateItemOpen(CCmdUI* pCmdUI);
	afx_msg void OnItemSelectAll();
	afx_msg void OnUpdateItemSelectAll(CCmdUI* pCmdUI);
	afx_msg void OnItemRename();
	afx_msg void OnUpdateItemRename(CCmdUI* pCmdUI);
	afx_msg void OnItemDelete();
	afx_msg void OnUpdateItemDelete(CCmdUI* pCmdUI);
	afx_msg void OnEditCopy();
	afx_msg void OnUpdateEditCopy(CCmdUI* pCmdUI);
	afx_msg void OnEditCut();
	afx_msg void OnUpdateEditCut(CCmdUI* pCmdUI);
	afx_msg void OnEditPaste();
	afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);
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
	// tiles are there since version 6 of the common controls
public:
	bool			m_bComCtl6;
protected:
	SSort			m_Sort;
	CGDISurface		m_Watermark;

	CArchiveConfig	m_DropConfig;		// files that were dropped by another program
	std::wstring	m_sDropFolder;		// where they are

	CMenu			m_ItemMenu;
	CMenu			m_ListMenu;
	bool			m_bContextMenu;		// it is open
	bool			m_bRightDrag;
	bool			m_bFilling;

	// the panes of the status bar
	CString			m_sItems;
	CString			m_sSize;
	CString			m_sPackedSize;
	DWORD			m_Unused[2];

	CArchiveListViewDropSource	m_DropSource;
	CPoint			m_ptDragScreen;
	CPoint			m_ptDrag;
	CComPtr<IDropTargetHelper>	m_pDropTargetHelper;
	CPoint			m_ptDragOffset;		// of the mouse in the picture that is dragged
};

#endif
