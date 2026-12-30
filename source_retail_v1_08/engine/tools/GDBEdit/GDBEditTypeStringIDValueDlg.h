#ifndef __GDBEDITTYPESTRINGIDVALUEDLG_H__
#define __GDBEDITTYPESTRINGIDVALUEDLG_H__

#include "GDBEditListTypeDlg.h"
#include "GDBEditTypeStringIDValueDropListDlg.h"
#include "GDBEditTypeStringIDValueEdit.h"

class CGDBEditTypeStringIDValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeStringIDValueDlg)
public:
	enum { IDD = 266 };
	CGDBEditTypeStringIDValueDlg(CWnd* pParent);
	virtual ~CGDBEditTypeStringIDValueDlg();
	virtual BOOL CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent);
	virtual BOOL PreTranslateMessage(MSG* pMessage);
	virtual void UpdateValue();
	const wchar_t* GetText() const { return m_sText.c_str(); }
	bool IsEmpty() const { return m_sText.empty(); }
protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnKillFocus();
	afx_msg void OnChange();
	afx_msg void OnDestroy();
	afx_msg LRESULT OnAccept(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnKey(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnWheel(WPARAM wParam, LPARAM lParam);
	DECLARE_MESSAGE_MAP()
private:
	void ReadEditText(std::wstring& sText);
	CGDBEditTypeStringIDValueDropListDlg m_DropList;
	std::wstring m_sText;
	CGDBEditTypeStringIDValueEdit m_Edit;
};

#endif
