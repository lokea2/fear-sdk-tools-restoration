// Lists the attributes that change with a build. (The class name is the authors'; the members are reconstructed.)
#ifndef __DEFERREDMODIFIEDDLG_H__
#define __DEFERREDMODIFIEDDLG_H__

#include "GDBEditAttrib.h"

class CDeferredModifiedDlg : public CDialog
{
	DECLARE_DYNAMIC(CDeferredModifiedDlg)
	DECLARE_MESSAGE_MAP()
public:
	// Holds an attribute
	class CAttribRef
	{
	public:
		CAttribRef(CGDBEditAttrib* pAttrib) : m_pAttrib(pAttrib) { if (m_pAttrib) m_pAttrib->AddRef(); }
		CAttribRef(const CAttribRef& Other) : m_pAttrib(NULL)
		{
			m_pAttrib = Other.m_pAttrib;
			if (m_pAttrib)
				m_pAttrib->AddRef();
		}
		virtual ~CAttribRef() { if (m_pAttrib) { m_pAttrib->Release(); m_pAttrib = NULL; } }

		CAttribRef& operator=(const CAttribRef& Other)
		{
			if (m_pAttrib)
			{
				m_pAttrib->Release();
				m_pAttrib = NULL;
			}
			m_pAttrib = Other.m_pAttrib;
			if (m_pAttrib)
				m_pAttrib->AddRef();
			return *this;
		}

		CGDBEditAttrib*	m_pAttrib;
	};

	// What the list is sorted by
	enum
	{
		SORT_NONE,
		SORT_RECORD,
		SORT_RECORD_DESCENDING,
		SORT_TYPE,
		SORT_TYPE_DESCENDING,
		SORT_BUILD,
		SORT_BUILD_DESCENDING,
		SORT_NAME,
		SORT_NAME_DESCENDING,
		SORT_MODIFIED,
		SORT_MODIFIED_DESCENDING
	};

	CDeferredModifiedDlg(CWnd* pParent = NULL);
	virtual ~CDeferredModifiedDlg();

	bool Collect(uint32 nBuild, bool bAllModified);
	const std::vector<CAttribRef>& GetAttributes() const { return m_aAttributes; }

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual void OnOK();

	bool AddAttribute(CGDBEditAttrib* pAttrib);
	void RepositionControls(int cx, int cy);
	void RestoreWindowPosition();
	void SaveWindowPosition();
	void ClearSortArrow(CListCtrl& List, int& nSort);
	void Apply();
	static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static bool CollectAttribute(CGDBEditAttrib* pAttrib, void* pUser);

	afx_msg LRESULT OnSelect(WPARAM wParam, LPARAM lParam);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg void OnDestroy();
	afx_msg void OnHeaderBeginTrack(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnListKey(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnApply();

	std::vector<CAttribRef>	m_aAttributes;
	CSize			m_MinSize;	// the smallest size
	int			m_nSort;
	uint32		m_nBuild;
	bool		m_bAllModified;
	CStatic		m_Text;
	CListCtrl	m_List;
	CButton		m_OK;
	CButton		m_Cancel;
	CScrollBar	m_Grip;
	CButton		m_Apply;
};

#endif
