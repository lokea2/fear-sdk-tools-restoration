// The dialog that edits a Enum inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPEENUMVALUEDLG_H__
#define __GDBEDITTYPEENUMVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "resource.h"

class CGDBEditTypeEnumValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeEnumValueDlg)

public:
	enum { IDD = IDD_DIALOG_164 };

	CGDBEditTypeEnumValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeEnumValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnSelChange();
	afx_msg void	OnDropDown();
	afx_msg void	OnCloseUp();

	DECLARE_MESSAGE_MAP()

public:
	std::wstring	m_sText;
	CComboBox		m_Combo;
};

#endif
