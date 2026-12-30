// The dialog that edits a Boolean inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPEBOOLEANVALUEDLG_H__
#define __GDBEDITTYPEBOOLEANVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "resource.h"

class CGDBEditTypeBooleanValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeBooleanValueDlg)

public:
	enum { IDD = IDD_DIALOG_154 };

	CGDBEditTypeBooleanValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeBooleanValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, bool bValue, CWnd* pParent);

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
	bool			m_bValue;
	std::wstring	m_sText;
	CComboBox		m_Combo;
};

#endif
