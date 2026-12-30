#ifndef __GDBEDITTYPECOLORFINDDLG_H__
#define __GDBEDITTYPECOLORFINDDLG_H__

#include "GDBEditFind.h"
#include "MPColorDialog.h"

class CGDBEditTypeColorFindDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeColorFindDlg)

public:
	enum { IDD = 201 };
	CGDBEditTypeColorFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeColorFindDlg();
	CMPColor GetFindColor() const { return m_FindColor; }
	CMPColor GetReplaceColor() const { return m_ReplaceColor; }
	bool IgnoresAlpha() const { return m_IgnoreAlpha.GetCheck() == BST_CHECKED; }
	void EnableValue(bool bEnable);
protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnFindColor();
	afx_msg void OnReplaceColor();
	DECLARE_MESSAGE_MAP()
private:
	static UINT_PTR CALLBACK ColorHook(HWND hDlg, UINT nMsg, WPARAM wParam, LPARAM lParam);
	CMPColor m_FindColor;
	CMPColor m_ReplaceColor;
	CMPColor m_PickColor;
	CButton m_Find;
	CButton m_Replace;
	CButton m_IgnoreAlpha;
};

#endif
