// MissingDependencyDlg.h : shows the libraries that could not be read
//

#ifndef __MISSINGDEPENDENCYDLG_H__
#define __MISSINGDEPENDENCYDLG_H__

class CMissingDependencyDlg : public CDialog
{
	DECLARE_DYNAMIC(CMissingDependencyDlg)

public:
	CMissingDependencyDlg(CWnd* pParent, const std::vector<CString>* pFileList);
	virtual ~CMissingDependencyDlg();

	enum { IDD = IDD_MISSINGDEPENDENCY };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	DECLARE_MESSAGE_MAP()

	const std::vector<CString>*	m_pFileList;
	CEdit						m_FileEdit;
};

#endif  // __MISSINGDEPENDENCYDLG_H__
