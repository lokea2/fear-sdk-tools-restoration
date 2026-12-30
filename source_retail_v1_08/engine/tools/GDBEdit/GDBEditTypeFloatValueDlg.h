// The dialog that edits a Float inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPEFLOATVALUEDLG_H__
#define __GDBEDITTYPEFLOATVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

class CGDBEditTypeFloatValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeFloatValueDlg)

public:
	enum { IDD = IDD_DIALOG_157 };

	CGDBEditTypeFloatValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeFloatValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, float fValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnSize(UINT nType, int cx, int cy);

	DECLARE_MESSAGE_MAP()

public:
	float			m_fValue;
	std::wstring	m_sText;
	CGDBEListEdit	m_Edit;
};

#endif
