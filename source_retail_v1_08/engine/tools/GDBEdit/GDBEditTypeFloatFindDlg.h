#ifndef __GDBEDITTYPEFLOATFINDDLG_H__
#define __GDBEDITTYPEFLOATFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeFloatFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeFloatFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_204 };

	CGDBEditTypeFloatFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeFloatFindDlg();
	void EnableControls(bool bEnable);
	float GetFindValue();
	float GetReplaceValue();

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
