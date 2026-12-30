// The dialog that edits a String inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPEMEMOVALUEDLG_H__
#define __GDBEDITTYPEMEMOVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

class CGDBEditTypeMemoValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeMemoValueDlg)

public:
	enum { IDD = IDD_DIALOG_132 };

	CGDBEditTypeMemoValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeMemoValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }
	bool HasText() const { return !m_sText.empty(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnSize(UINT nType, int cx, int cy);

	DECLARE_MESSAGE_MAP()

public:
	std::wstring	m_sText;
	CGDBEListEdit	m_Edit;
};

#endif
