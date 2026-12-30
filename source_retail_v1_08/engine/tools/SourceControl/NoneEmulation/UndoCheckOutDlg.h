// UndoCheckOutDlg.h
// Shows the files that are about to be given back; the ones without a check mark are left out
#ifndef __UNDOCHECKOUTDLG_H__
#define __UNDOCHECKOUTDLG_H__

class CUndoCheckOutDlg : public CDialog
{
	DECLARE_DYNAMIC(CUndoCheckOutDlg)

public:

	CUndoCheckOutDlg(CWnd* pParent = NULL);
	virtual ~CUndoCheckOutDlg();

	enum { IDD = IDD_UNDO_CHECKOUT };

	virtual int	DoModal(LPCSTR pszFile);
	virtual int	DoModal(std::vector<std::string>* paFiles);

protected:

	// (a list of files is needed)
	virtual int		DoModal()	{ return IDABORT; }

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	afx_msg void	OnUndoCheckOut();
	afx_msg LRESULT	OnCheckStateChange(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnTvnKeydownFiles(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnNMClickFiles(NMHDR* pNMHDR, LRESULT* pResult);

	DECLARE_MESSAGE_MAP()

	LPCSTR						m_pszFile;
	std::vector<std::string>*	m_paFiles;

	CButton		m_UndoCheckOut;
	CTreeCtrl	m_Files;
	CButton		m_Cancel;
};

#endif  // __UNDOCHECKOUTDLG_H__
