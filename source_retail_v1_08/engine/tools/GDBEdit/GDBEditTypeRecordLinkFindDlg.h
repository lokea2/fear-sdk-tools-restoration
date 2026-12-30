#ifndef __GDBEDITTYPERECORDLINKFINDDLG_H__
#define __GDBEDITTYPERECORDLINKFINDDLG_H__

#include "GDBEditFind.h"

class CGDBEditRecord;

class CGDBEditTypeRecordLinkFindDlg : public CGDBEditFindControlDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeRecordLinkFindDlg)
public:
	enum { IDD = 197 };
	CGDBEditTypeRecordLinkFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeRecordLinkFindDlg();
	bool GetFindText(std::wstring& sText) { return GetText(m_Find, sText); }
	bool GetReplaceText(std::wstring& sText) { return GetText(m_Replace, sText); }
	void EnableValue(bool bEnable);
protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()
private:
	bool GetText(CComboBox& Combo, std::wstring& sText);
	static bool AddRecord(CGDBEditRecord* pRecord, void* pUser);
	CComboBox m_Find;
	CComboBox m_Replace;
};

#endif
