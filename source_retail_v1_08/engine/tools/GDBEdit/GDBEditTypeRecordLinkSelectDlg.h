#ifndef __GDBEDITTYPERECORDLINKSELECTDLG_H__
#define __GDBEDITTYPERECORDLINKSELECTDLG_H__

class CGDBEditTypeRecordLinkView;

class CGDBEditTypeRecordLinkSelectDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeRecordLinkSelectDlg)
public:
	enum { IDD = 168 };
	CGDBEditTypeRecordLinkSelectDlg(CWnd* pParent);
	virtual ~CGDBEditTypeRecordLinkSelectDlg();
	virtual BOOL Create(CGDBEditTypeRecordLinkView* pView, CWnd* pParent);
	virtual BOOL PreTranslateMessage(MSG* pMessage);
	void EnableOpen();
	afx_msg void OnBrowse();
protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnOpen();
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	DECLARE_MESSAGE_MAP()
private:
	CGDBEditTypeRecordLinkView* m_pView;
	CButton m_Open;
	CButton m_Browse;
	CToolTipCtrl m_ToolTip;
};

#endif
