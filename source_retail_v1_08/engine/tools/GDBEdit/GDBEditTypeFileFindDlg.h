#ifndef __GDBEDITTYPEFILEFINDDLG_H__
#define __GDBEDITTYPEFILEFINDDLG_H__

#include "GDBEditFind.h"

class CGDBEditTypeFileFindDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeFileFindDlg)
public:
	enum { IDD = 206 };
	CGDBEditTypeFileFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeFileFindDlg();
	bool GetFindText(std::wstring& sText);
	bool GetReplaceText(std::wstring& sText);
	void EnableValue(bool bEnable);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnBrowseFind();
	afx_msg void OnBrowseReplace();
	DECLARE_MESSAGE_MAP()

private:
	// Our names
	void ResizeEdit(CWnd* pControl, int cx, int cy);
	void MoveButton(CWnd* pControl, int cx, int cy);
	void RepositionControls(int cx, int cy)
	{
		ResizeEdit(&m_Find, cx, cy);
		ResizeEdit(&m_Replace, cx, cy);
		MoveButton(&m_BrowseFind, cx, cy);
		MoveButton(&m_BrowseReplace, cx, cy);
	}
	bool GetText(CRichEditCtrl* pEdit, std::wstring& sText);
	void MakeRelative(std::wstring& sPath);

	CRichEditCtrl m_Find;
	CRichEditCtrl m_Replace;
	CButton m_BrowseFind;
	CButton m_BrowseReplace;
};

#endif
