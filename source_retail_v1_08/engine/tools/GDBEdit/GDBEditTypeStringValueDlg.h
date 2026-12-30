// The dialog that edits a String inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPESTRINGVALUEDLG_H__
#define __GDBEDITTYPESTRINGVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

class CGDBEditTypeStringValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeStringValueDlg)

public:
	enum { IDD = IDD_DIALOG_131 };

	CGDBEditTypeStringValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeStringValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnKillFocus();
	afx_msg void	OnSize(UINT nType, int cx, int cy);

	DECLARE_MESSAGE_MAP()

public:
	std::wstring	m_sText;
	CGDBEListEdit	m_Edit;
};

#endif
