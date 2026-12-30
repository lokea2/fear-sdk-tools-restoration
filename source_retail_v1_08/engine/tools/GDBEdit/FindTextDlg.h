// Searches the whole database for a text. (The class name is the authors'; the members are reconstructed.)
#ifndef __FINDTEXTDLG_H__
#define __FINDTEXTDLG_H__

#include "GDBEditFindItem.h"

class CFindTextDlg : public CDialog
{
	DECLARE_DYNAMIC(CFindTextDlg)
	DECLARE_MESSAGE_MAP()
public:
	// What the results are sorted by
	enum
	{
		SORT_NONE,
		SORT_OBJECT,
		SORT_OBJECT_DESCENDING,
		SORT_SECTION,
		SORT_SECTION_DESCENDING,
		SORT_LOCATION,
		SORT_LOCATION_DESCENDING,
		SORT_DATA,
		SORT_DATA_DESCENDING
	};

	CFindTextDlg(CWnd* pParent = NULL);
	virtual ~CFindTextDlg();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	bool CreateImages();
	void MoveLine(CWnd* pControl, int nWidth, int nHeight);
	void MoveButton(CWnd* pControl, int nWidth, int nHeight);
	void ResizeCombo(CWnd* pControl, int nWidth, int nHeight);
	void SaveSettings();
	void RestoreSettings();
	void ClearSort();
	void GetLocation(const CGDBEditFindItem& Item, std::wstring& sLocation);
	void GetData(const CGDBEditFindItem& Item, std::wstring& sData);
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static bool OnFound(CGDBEditFindItem Item, void* pUser);

	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnFind();
	afx_msg void OnListActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteItem(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDestroy();

	CSize			m_MinSize;	// the smallest size
	int			m_nSort;
	CComboBox	m_Text;
	CButton		m_Find;
	CButton		m_Close;
	CButton		m_Case;
	CButton		m_Word;
	CButton		m_Categories;
	CButton		m_Attributes;
	CButton		m_Comments;
	CButton		m_Records;
	CButton		m_Values;
	CButton		m_Help;
	CListCtrl	m_Results;
	CScrollBar	m_Grip;
	CStatic		m_SearchLine;
	CStatic		m_OptionsLine;
	CStatic		m_ResultsLine;
	CImageList	m_Images;
};

#endif
