#ifndef __STRINGEDITVIEW_H__
#define __STRINGEDITVIEW_H__

#include <afxcview.h>
#include <string>
#include <vector>
#include "StringEditViewEdit.h"
#include "StringEditDoc.h"


// Names without runtime or assertion strings are reconstructed.
class CStringEditView : public CListView
{
	DECLARE_DYNCREATE(CStringEditView)

public:
	CStringEditView();
	virtual ~CStringEditView();

	CStringEditDoc* GetDocument() const { return static_cast<CStringEditDoc*>(m_pDocument); }
	void PlayVoice();

protected:
	virtual void OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactivateView);
	virtual void OnDraw(CDC* pDC);
	virtual void OnInitialUpdate();
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);
	virtual BOOL OnScroll(UINT nScrollCode, UINT nPos, BOOL bDoScroll = TRUE);
	virtual BOOL OnChildNotify(UINT nMessage, WPARAM wParam, LPARAM lParam, LRESULT* pResult);
	virtual int OnToolHitTest(CPoint Point, TOOLINFO* pToolInfo) const;
	virtual void DrawItem(LPDRAWITEMSTRUCT pDrawItem);
	virtual void MeasureItem(LPMEASUREITEMSTRUCT pMeasureItem);

	afx_msg int OnCreate(LPCREATESTRUCT pCreateStruct);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnCustomDraw(NMHDR* pHeader, LRESULT* pResult);
	afx_msg void OnKeyDownList(NMHDR* pHeader, LRESULT* pResult);
	afx_msg void OnVScroll(UINT nCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnColumnClick(NMHDR* pHeader, LRESULT* pResult);
	afx_msg void OnItemChanged(NMHDR* pHeader, LRESULT* pResult);
	afx_msg void OnHeaderChanged(NMHDR* pHeader, LRESULT* pResult);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint Point);
	afx_msg void OnRButtonDblClk(UINT nFlags, CPoint Point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint Point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint Point);

	afx_msg void OnEditCut();
	afx_msg void OnEditCopy();
	afx_msg void OnEditPaste();
	afx_msg void OnDeleteCell();
	afx_msg void OnDeleteRow();
	afx_msg void OnInsertRow();
	afx_msg void OnUpdateEditCut(CCmdUI* pCmdUI);
	afx_msg void OnUpdateEditCopy(CCmdUI* pCmdUI);
	afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);
	afx_msg void OnUpdateDeleteCell(CCmdUI* pCmdUI);
	afx_msg void OnUpdateRowCommand(CCmdUI* pCmdUI);
	afx_msg void OnUpdatePlayVoice(CCmdUI* pCmdUI);

	afx_msg void OnResetChanges();
	afx_msg void OnPreviousChange();
	afx_msg void OnNextChange();
	afx_msg void OnMarkRowAllNormal();
	afx_msg void OnMarkRowNormal();
	afx_msg void OnMarkRowNew();
	afx_msg void OnMarkRowDeleted();
	afx_msg void OnMarkCellNormal();
	afx_msg void OnMarkCellDeleted();
	afx_msg void OnMarkCellChanged();
	afx_msg void OnUpdateDifference(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkRowAllNormal(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkRowNormal(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkRowNew(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkRowDeleted(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkCellNormal(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkCellDeleted(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMarkCellChanged(CCmdUI* pCmdUI);

	afx_msg void OnEditFind();
	afx_msg void OnEditFindNext();
	afx_msg void OnEditReplace();
	afx_msg void OnUpdateFind(CCmdUI* pCmdUI);
	afx_msg LRESULT OnFindReplace(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()

	bool ShowContextMenu();
	void HitTestCell(CPoint Point);
	bool GetMonitorInfoFromPoint(MONITORINFO* pMonitorInfo, POINT Point) const;
	void InvalidateCell();
	void GetSelectionRect(CRect& Rect);
	void BeginEdit();
	IStringEditViewEdit* GetEditor(int nSubItem);
	static bool EditChangeCallback(const wchar_t* wszText, ILTRefCount* pContext);
	void MarkItemModified(const SStringItem* pItem);
	void DrawSelection();
	void DrawEditorBackground();
	void UpdateDifferenceStatus();
	bool GetListExtent(CPoint& Extent);
	void UpdateToolbars();
	int FindInText(const wchar_t* wszText) const;
	LRESULT FindForward(bool bReplaceAll);
	LRESULT FindBackward(bool bReplaceAll);
	LRESULT Search(const wchar_t* wszText, bool bWholeWord, bool bMatchCase, bool bDown, bool bReplaceAll);
	LRESULT ReplaceCell(const wchar_t* wszReplacement);
	void RebuildList();
	void SaveColumns();
	void ClearList();
	bool AddColumns();
	bool AddItems();
	bool AddNewItem();
	// the column of the document that a column of the list shows, -1 for the string ID
	int GetColumnIndex(int nSubItem) const
	{
		if(!nSubItem)
			return -1;
		for(uint32 nColumn = 0; nColumn < m_ColumnIndices.size(); ++nColumn)
		{
			if(m_ColumnIndices[nColumn] == nSubItem)
				return nColumn;
		}
		return -1;
	}
	void ClearSortIndicator();
	static int CALLBACK CompareFunc(LPARAM lLeft, LPARAM lRight, LPARAM lView);

	int m_nItem;
	int m_nSubItem;
	// Name of a column of the list. The type is proven: the exe has a second set of the vector functions for an
	// element of the size of one std::wstring. The names of the structure and of its member are ours.
	struct SColumnName
	{
		SColumnName(const wchar_t* wszName) : m_sName(wszName)	{}

		std::wstring m_sName;
	};

	std::vector<SColumnName> m_ColumnNames;
	std::vector<int> m_ColumnIndices;
	bool m_bDrawSelection;
	bool m_bDifference;
	int m_nSortColumn;
	bool m_bSortAscending;
	CRect m_SelectionRect;
	CMenu m_ContextMenu;
	bool m_bContextMenu;
	IStringEditViewEdit* m_pEditor;
	SStringItem* m_pNewItem;
	CStringEditViewEdit_MultiDlg m_MultiEditor;
	CStringEditViewEdit_FileDlg m_FileEditor;
	CStringEditViewEdit_TextDlg m_TextEditor;
	CStringEditViewEdit_EnumDlg m_EnumEditor;
	CFindReplaceDialog* m_pFindDialog;
	std::wstring m_sFindText;
	bool m_bMatchCase;
	bool m_bWholeWord;
	bool m_bSearchDown;
	bool m_bFound;
};

#endif
