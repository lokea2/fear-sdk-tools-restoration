// The base of the small dialogs that edit one value inside the list. (Class name from the exe; the members are ours.)
#ifndef __GDBEDITLISTTYPEDLG_H__
#define __GDBEDITLISTTYPEDLG_H__

class IGDBEditTypeView;

class CGDBEditListTypeDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditListTypeDlg)

public:
	CGDBEditListTypeDlg(UINT nIDTemplate, CWnd* pParent = NULL);
	virtual ~CGDBEditListTypeDlg();

	virtual void	UpdateValue() = 0;	// takes the value out of the controls
	virtual BOOL	CreateValueDlg(IGDBEditTypeView* pView, UINT nIDTemplate, CWnd* pParent);

	bool			IsCancelled() const { return m_bCancelled; }

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL	OnInitDialog();
	virtual void	OnOK();
	virtual void	OnCancel();

	afx_msg BOOL	OnEraseBkgnd(CDC* pDC);
	afx_msg void	OnDestroy();
	afx_msg HBRUSH	OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

	DECLARE_MESSAGE_MAP()

public:
	IGDBEditTypeView*	m_pView;
	bool				m_bCancelled;
};

#endif
