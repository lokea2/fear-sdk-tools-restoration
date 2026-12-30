#ifndef __GDBEDITTYPEBOOLEANFINDDLG_H__
#define __GDBEDITTYPEBOOLEANFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeBooleanFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeBooleanFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_202 };

	CGDBEditTypeBooleanFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeBooleanFindDlg();
	void EnableControls(bool bEnable);
	bool GetFindValue() const { return m_Find.GetCurSel() == 0; }
	bool GetReplaceValue() const { return m_Replace.GetCurSel() == 0; }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);

private:
	CComboBox m_Find;
	CComboBox m_Replace;
};

#endif
