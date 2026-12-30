#ifndef __GDBEDITTYPEFILEVALUEDLG_H__
#define __GDBEDITTYPEFILEVALUEDLG_H__

#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "GDBEditTypeFile.h"
#include "GDBEditTypeView.h"

class CGDBEditTypeFileValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeFileValueDlg)
public:
	enum { IDD = 159 };
	CGDBEditTypeFileValueDlg(CWnd* pParent);
	virtual ~CGDBEditTypeFileValueDlg();
	virtual BOOL CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent);
	virtual void UpdateValue();
	virtual BOOL PreTranslateMessage(MSG* pMessage);
protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnBrowse();
	afx_msg void OnExecute();
	DECLARE_MESSAGE_MAP()
private:
	CGDBEditTypeFile* GetFileType() const { return (CGDBEditTypeFile*)m_pView->GetParentType(); }	// our name
	void GetText(std::wstring& sText);		// our name

public:
	std::wstring m_sText;

private:
	CGDBEListEdit m_Edit;
	CButton m_Browse;
	CButton m_Execute;
	CToolTipCtrl m_ToolTip;
};

#endif
