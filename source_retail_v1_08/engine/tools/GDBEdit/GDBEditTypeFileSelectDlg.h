#ifndef __GDBEDITTYPEFILESELECTDLG_H__
#define __GDBEDITTYPEFILESELECTDLG_H__

class CGDBEditTypeFileView;

class CGDBEditTypeFileSelectDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeFileSelectDlg)
public:
	enum { IDD = 163 };
	CGDBEditTypeFileSelectDlg(CWnd* pParent);
	virtual ~CGDBEditTypeFileSelectDlg();
	virtual BOOL Create(CGDBEditTypeFileView* pView, CWnd* pParent);
	virtual BOOL PreTranslateMessage(MSG* pMessage);
protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnExecute();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	DECLARE_MESSAGE_MAP()
private:
	CGDBEditTypeFileView* m_pView;
	CButton m_Execute;
	CToolTipCtrl m_ToolTip;
};

#endif
