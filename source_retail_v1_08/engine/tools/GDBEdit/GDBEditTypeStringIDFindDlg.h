#ifndef __GDBEDITTYPESTRINGIDFINDDLG_H__
#define __GDBEDITTYPESTRINGIDFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeStringIDFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeStringIDFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_267 };

	CGDBEditTypeStringIDFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeStringIDFindDlg();
	void EnableControls(bool bEnable);
	bool GetFindValue(std::wstring& sValue);
	bool GetReplaceValue(std::wstring& sValue);
	bool MatchCase() const { return m_MatchCase.GetCheck() == BST_CHECKED; }
	bool WholeWord() const { return m_WholeWord.GetCheck() == BST_CHECKED; }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);

private:
	bool GetText(CRichEditCtrl* pEdit, std::wstring& sText);

	CRichEditCtrl m_Find;
	CRichEditCtrl m_Replace;
	CButton m_MatchCase;
	CButton m_WholeWord;
};

#endif
