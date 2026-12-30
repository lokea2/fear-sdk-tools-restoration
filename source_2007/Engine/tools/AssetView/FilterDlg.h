// FilterDlg.h : interface of the CFilterDlg class
// The window for the filter of the resources. The first tab has a tree with conditions that are made into a script,
// on the second tab the script can be written by hand.
// (CFilterDlg, FindValue and FilterScriptAddCategory are the names of the authors, the others are ours)

#ifndef __FILTERDLG_H__
#define __FILTERDLG_H__

#include "MPFrameDialog.h"
#include "ScriptEdit.h"
#include "FilterTreeCtrl.h"

class CAssetViewDoc;

class CFilterDlg : public CMPFrameDialog
{
	DECLARE_DYNAMIC(CFilterDlg)

public:

	//one setting of a condition
	struct SValue
	{
		SValue(LPCTSTR szName, LPCTSTR szValue) : m_sName(szName), m_sValue(szValue), m_sDefault(szValue)	{}

		CString					m_sName;
		CString					m_sValue;
		CString					m_sDefault;
		std::vector<CString>	m_aChoices;			//empty if any text is possible
	};
	typedef std::vector<SValue*> TValueList;

	//a condition, sorted by the name
	struct SCategory
	{
		SCategory(LPCTSTR szName) : m_sName(szName), m_hItem(NULL)	{}
		~SCategory();

		CString					m_sName;
		HTREEITEM				m_hItem;
		TValueList				m_aValues;
	};
	typedef std::vector<SCategory*> TCategoryList;

	CFilterDlg(CWnd* pParent);
	virtual ~CFilterDlg();

	CAssetViewDoc*	m_pDocument;

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	//CMPFrameDialog
	virtual bool	CreateLayout();
	virtual void	SaveLayout();

	bool			CreateImages();

	//fills the tree
	bool			CreateCategories();
	bool			AddCategory(LPCTSTR szName, SCategory** ppCategory);
	bool			AddValue(LPCTSTR szCategory, LPCTSTR szName, LPCTSTR szValue);
	bool			AddValue(LPCTSTR szCategory, LPCTSTR szName, LPCTSTR szChoices, int nDefault);

	bool			FindValue(SCategory* pCategory, LPCTSTR szName, SValue** ppValue);

	//takes the text of the old value from its control and shows the new one
	void			SelectValue(SValue* pValue);

	//the script from the tree
	void			FilterScriptAddCategory(CString& sScript, SCategory* pCategory);
	void			GetOperator(LPCTSTR szText, CString& sOperator);
	void			GetSearchExpression(LPCTSTR szText, bool bWholeWord, bool bCaseSensitive, CString& sExpression);

	void			LoadScript(LPCTSTR szFile);
	void			SaveScript(LPCTSTR szFile);

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnSelchangedTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnReset();
	afx_msg void	OnFilter();
	afx_msg void	OnCreateScript();
	afx_msg void	OnRunScript();
	afx_msg void	OnLoadScript();
	afx_msg void	OnSaveScript();

	CFont			m_Font;
	CTabCtrl*		m_pTabCtrl;
	CImageList		m_ImageList;
	TCategoryList	m_aCategories;
	SValue*			m_pValue;			//the one that is shown

	CScriptEdit		m_ScriptEdit;
	CFilterTreeCtrl	m_Tree;
	CButton			m_FilterButton;
	CButton			m_RunButton;
	CButton			m_LoadButton;
	CComboBox		m_LanguageCombo;
	CComboBox		m_ValueCombo;
	CEdit			m_ValueEdit;
	CButton			m_ResetButton;
	CButton			m_CreateButton;
	CButton			m_SaveButton;
};

#endif  // __FILTERDLG_H__
