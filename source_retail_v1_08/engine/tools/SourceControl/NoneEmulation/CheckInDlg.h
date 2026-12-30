// CheckInDlg.h
// Shows the files that are about to be checked in; the ones without a check mark are left out
#ifndef __CHECKINDLG_H__
#define __CHECKINDLG_H__

class CCheckInDlg : public CDialog
{
	DECLARE_DYNAMIC(CCheckInDlg)

public:

	CCheckInDlg(CWnd* pParent = NULL);
	virtual ~CCheckInDlg();

	enum { IDD = IDD_CHECKIN };

	virtual int	DoModal(LPCSTR pszFile);
	virtual int	DoModal(std::vector<std::string>* paFiles);

protected:

	// (a list of files is needed)
	virtual int		DoModal()	{ return IDABORT; }

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnCheckIn();
	afx_msg LRESULT	OnCheckStateChange(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnTvnKeydownFiles(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnNMClickFiles(NMHDR* pNMHDR, LRESULT* pResult);

	DECLARE_MESSAGE_MAP()

	LPCSTR						m_pszFile;
	std::vector<std::string>*	m_paFiles;

	CTreeCtrl	m_Files;
	CButton		m_CheckIn;
	CButton		m_Cancel;
};

#endif  // __CHECKINDLG_H__
