#ifndef __GDBEDITTYPERANGEFINDDLG_H__
#define __GDBEDITTYPERANGEFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeRangeFindDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeRangeFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_208 };

	CGDBEditTypeRangeFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeRangeFindDlg();
	void EnableControls(bool bEnable);
	bool HasFindLow() const;
	bool HasFindHigh() const;
	void FocusFindLow() { m_FindLow.SetFocus(); }
	LTVector2 GetFindValue();
	LTVector2 GetReplaceValue();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnEditKillFocus(UINT nID);

private:
	bool GetText(CRichEditCtrl* pEdit, std::wstring& sText);

	CRichEditCtrl m_FindLow, m_FindHigh, m_ReplaceHigh, m_ReplaceLow;
};

#endif
