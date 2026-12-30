#ifndef __GDBEDITTYPEINTEGERFINDDLG_H__
#define __GDBEDITTYPEINTEGERFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeIntegerFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeIntegerFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_203 };

	CGDBEditTypeIntegerFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeIntegerFindDlg();
	void EnableControls(bool bEnable);
	int32 GetFindValue();
	int32 GetReplaceValue();

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnFindKillFocus();
	afx_msg void OnReplaceKillFocus();

private:
	bool GetText(CRichEditCtrl* pEdit, std::wstring& sText);

	CRichEditCtrl m_Find;
	CRichEditCtrl m_Replace;
};

#endif
