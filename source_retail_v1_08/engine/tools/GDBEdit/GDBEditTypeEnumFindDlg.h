#ifndef __GDBEDITTYPEENUMFINDDLG_H__
#define __GDBEDITTYPEENUMFINDDLG_H__

#include "GDBEditFind.h"
#include "HeaderListBox.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeEnumFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeEnumFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_207 };

	CGDBEditTypeEnumFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeEnumFindDlg();
	void EnableControls(bool bEnable);
	bool GetFindValue(std::wstring& sValue);
	bool GetReplaceValue(std::wstring& sValue);
	void FocusFind() { m_Find.SetFocus(); }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);

private:
	void PopulateChoices();
	void RepositionControls(int nWidth, int nHeight)
	{
		ResizeControl(&m_Find, nWidth, nHeight);
		ResizeControl(&m_Replace, nWidth, nHeight);
	}

	CHeaderComboBox m_Find, m_Replace;
	CHeaderListBox m_FindList, m_ReplaceList;
};

#endif
