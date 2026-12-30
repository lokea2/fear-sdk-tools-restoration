// CheckOutDlg.h
// Shows the files that are about to be checked out; the ones without a check mark are left out
#ifndef __CHECKOUTDLG_H__
#define __CHECKOUTDLG_H__

class CCheckOutDlg : public CDialog
{
	DECLARE_DYNAMIC(CCheckOutDlg)

public:

	CCheckOutDlg(CWnd* pParent = NULL);
	virtual ~CCheckOutDlg();

	enum { IDD = IDD_CHECKOUT };

	virtual int	DoModal(LPCSTR pszFile);
	virtual int	DoModal(std::vector<std::string>* paFiles);

protected:

	// (a list of files is needed)
	virtual int		DoModal()	{ return IDABORT; }

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnCheckOut();
	afx_msg LRESULT	OnCheckStateChange(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnTvnKeydownFiles(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnNMClickFiles(NMHDR* pNMHDR, LRESULT* pResult);

	DECLARE_MESSAGE_MAP()

	LPCSTR						m_pszFile;
	std::vector<std::string>*	m_paFiles;

	CTreeCtrl	m_Files;
	CButton		m_CheckOut;
	CButton		m_Cancel;
};

#endif  // __CHECKOUTDLG_H__
