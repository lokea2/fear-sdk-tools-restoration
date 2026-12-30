// The dialog that edits a Integer inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPEINTEGERVALUEDLG_H__
#define __GDBEDITTYPEINTEGERVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

class CGDBEditTypeIntegerValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeIntegerValueDlg)

public:
	enum { IDD = IDD_DIALOG_156 };

	CGDBEditTypeIntegerValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeIntegerValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, int32 nValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnSize(UINT nType, int cx, int cy);

	DECLARE_MESSAGE_MAP()

public:
	int32			m_nValue;
	std::wstring	m_sText;
	CGDBEListEdit	m_Edit;
};

#endif
