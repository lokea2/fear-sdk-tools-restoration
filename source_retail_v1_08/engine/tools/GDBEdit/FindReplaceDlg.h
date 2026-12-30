// Finds and replaces values of a type in all records. (The class name and FindReplaceDlg.cpp are the authors'; the members are
// reconstructed.)
#ifndef __FINDREPLACEDLG_H__
#define __FINDREPLACEDLG_H__

#include "GDBEditFind.h"

class CGDBEditRecord;

class CFindReplaceDlg : public CDialog
{
	DECLARE_DYNAMIC(CFindReplaceDlg)
	DECLARE_MESSAGE_MAP()
public:
	// What the results are sorted by
	enum
	{
		SORT_NONE,
		SORT_RECORD,
		SORT_RECORD_DESCENDING,
		SORT_TYPE,
		SORT_TYPE_DESCENDING,
		SORT_NAME,
		SORT_NAME_DESCENDING,
		SORT_INDEX,
		SORT_INDEX_DESCENDING,
		SORT_VALUE,
		SORT_VALUE_DESCENDING
	};

	// A found value
	class CResult
	{
	public:
		CResult(CGDBEditAttrib* pAttrib, int nValue) : m_pAttrib(pAttrib), m_nValue(nValue) { m_pAttrib->AddRef(); }
		virtual ~CResult() { if (m_pAttrib) { m_pAttrib->Release(); m_pAttrib = NULL; } }

		CGDBEditAttrib* GetAttrib() const { return m_pAttrib; }
		int GetValue() const { return m_nValue; }

		CGDBEditAttrib*	m_pAttrib;
		int				m_nValue;	// its index
	};

	CFindReplaceDlg(CWnd* pParent = NULL);
	virtual ~CFindReplaceDlg();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	void MoveLine(CWnd* pControl, int nWidth, int nHeight);
	void MoveButton(CWnd* pControl, int nWidth, int nHeight);
	void ResizeCombo(CWnd* pControl, int nWidth, int nHeight);
	void RepositionControls(int cx, int cy);
	void SaveWindowPosition();
	void RestoreWindowPosition();
	void ClearSort();
	bool AddResult(CGDBEditAttrib* pAttrib, int nValue);
	bool PopulateTypes();
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static bool OnFound(CGDBEditAttrib* pAttrib, int nValue, void* pUser);
	static bool FindInRecord(CGDBEditRecord* pRecord, void* pUser);
	static bool FindAllInRecord(CGDBEditRecord* pRecord, void* pUser);

	afx_msg LRESULT OnSelect(WPARAM wParam, LPARAM lParam);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg LRESULT OnExitSizeMove(WPARAM wParam, LPARAM lParam);
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnListActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTypeChange();
	afx_msg void OnFind();
	afx_msg void OnReplace();
	afx_msg void OnFindAll();
	afx_msg void OnDestroy();
	afx_msg void OnListClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListKey(NMHDR* pNMHDR, LRESULT* pResult);

	CSize				m_MinSize;	// the smallest size
	int				m_nSort;
	CRect			m_rcView;	// the place for the fields of the type
	IGDBEditFind*	m_pFind;
	CWnd*			m_pView;
	CComboBox		m_Types;
	CButton			m_FindAll;
	CButton			m_Find;
	CButton			m_Close;
	CButton			m_Replace;
	CListCtrl		m_Results;
	CScrollBar		m_Grip;
	CStatic			m_ResultsLine;
	CStatic			m_SearchLine;
	CStatic			m_ObjectLine;
};

#endif
