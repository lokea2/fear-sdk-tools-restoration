// Find and replace of Flags. (The class name is the authors'; the members are ours.)
#ifndef __GDBEDITTYPEFLAGSFINDDLG_H__
#define __GDBEDITTYPEFLAGSFINDDLG_H__

#include "GDBEditFind.h"
#include "GDBEditTypeFlagsFindComboBox.h"
#include "HeaderListBox.h"
#include "resource.h"

class CGDBEditTypeFlagsFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeFlagsFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_220 };

	CGDBEditTypeFlagsFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeFlagsFindDlg();

	uint32							GetFindValue();
	uint32							GetReplaceValue();
	CGDBEditSchemaAttribDataFlags*	GetAttribData();
	bool							IsAnyValue();
	void							EnableControls(bool bEnable);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	void MoveButton(CWnd* pControl, int nWidth, int nHeight);
	void ResizeEdit(CWnd* pControl, int nWidth, int nHeight);
	bool RepositionControls(int nWidth, int nHeight);
	void PopulateAttributes();

	afx_msg void OnFindActivate();
	afx_msg void OnReplaceActivate();
	afx_msg void OnAnyValue();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnEditKillFocus(UINT nID);

	CGDBEditTypeFlagsFindComboBox	m_Attribute;
	CHeaderListBox					m_AttributeList;
	CEdit							m_Find;
	CEdit							m_Replace;
	CButton							m_AnyValue;
	CButton							m_FindActivate;
	CButton							m_ReplaceActivate;
};

#endif
