// The dialog that edits an effect inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITTYPEEFFECTVALUEDLG_H__
#define __GDBEDITTYPEEFFECTVALUEDLG_H__

#include <string>
#include "GDBEditListTypeDlg.h"
#include "resource.h"

class CGDBEditTypeEffectValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeEffectValueDlg)

public:
	enum { IDD = IDD_DIALOG_169 };

	CGDBEditTypeEffectValueDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeEffectValueDlg();

	virtual void	UpdateValue();
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent);

	const wchar_t*	GetText() const { return m_sText.c_str(); }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();
	bool			PopulateEffects();

	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnDropDown();
	afx_msg void	OnCloseUp();

	DECLARE_MESSAGE_MAP()

public:
	std::wstring	m_sText;
	CComboBox		m_Combo;
};

#endif
