// The dialog that edits Flags inside the list. (Class and OnBnClickedTypeFlagsActivate are the authors' names; the members are ours.)
#ifndef __GDBEDITTYPEFLAGSVALUEDLG_H__
#define __GDBEDITTYPEFLAGSVALUEDLG_H__

#include "GDBEditListTypeDlg.h"
#include "resource.h"

class CGDBEditTypeFlagsValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeFlagsValueDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_219 };

	CGDBEditTypeFlagsValueDlg(CWnd* pParent);
	virtual ~CGDBEditTypeFlagsValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, int32 nFlags, CWnd* pParent);
	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	PreTranslateMessage(MSG* pMsg);
	virtual BOOL	OnInitDialog();
	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnBnClickedTypeFlagsActivate();

	int32			m_nFlags;
	std::wstring	m_sText;
	CRichEditCtrl	m_Edit;
	CButton			m_Activate;
	CToolTipCtrl	m_ToolTip;
};

#endif
