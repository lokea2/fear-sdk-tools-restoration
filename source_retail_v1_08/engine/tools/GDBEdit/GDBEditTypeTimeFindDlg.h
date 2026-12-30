#ifndef __GDBEDITTYPETIMEFINDDLG_H__
#define __GDBEDITTYPETIMEFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeTimeFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeTimeFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_209 };

	CGDBEditTypeTimeFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeTimeFindDlg();
	void EnableControls(bool bEnable);
	int32 GetFindValue();
	int32 GetReplaceValue();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnFindKillFocus();
	afx_msg void OnReplaceKillFocus();

private:
	bool GetText(CRichEditCtrl* pEdit, std::wstring& sText);

	CRichEditCtrl m_Find;
	CRichEditCtrl m_Replace;
};

#endif
