// Find and replace of effects. (The class name is the authors'; the members are ours.)
#ifndef __GDBEDITTYPEEFFECTFINDDLG_H__
#define __GDBEDITTYPEEFFECTFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

class CGDBEditTypeEffectFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeEffectFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_210 };

	CGDBEditTypeEffectFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeEffectFindDlg();

	void	GetFindValue(std::wstring& sValue);
	void	GetReplaceValue(std::wstring& sValue);
	void	EnableControls(bool bEnable);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);

	bool	PopulateEffects();
	void	RepositionControls(int nWidth, int nHeight)
	{
		ResizeControl(&m_Find, nWidth, nHeight);
		ResizeControl(&m_Replace, nWidth, nHeight);
	}

	CComboBox	m_Find;
	CComboBox	m_Replace;
};

#endif
