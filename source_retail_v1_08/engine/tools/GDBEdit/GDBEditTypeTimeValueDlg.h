// The dialog that edits a Integer inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPETIMEVALUEDLG_H__
#define __GDBEDITTYPETIMEVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

class CGDBEditTypeTimeValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeTimeValueDlg)

public:
	enum { IDD = IDD_DIALOG_166 };

	CGDBEditTypeTimeValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeTimeValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, int32 nValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void OnEditKillFocus(UINT nID);
	afx_msg void OnEditChange();

	DECLARE_MESSAGE_MAP()

public:
	int32			m_nValue;
	std::wstring	m_sText;
	CGDBEListEdit	m_Edit;
	CStatic			m_Preview;
};

#endif
