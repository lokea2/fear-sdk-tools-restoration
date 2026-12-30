// CReplaceDlg: asks whether an existing file may be replaced
#ifndef __REPLACEDLG_H__
#define __REPLACEDLG_H__

class CReplaceDlg : public CDialog
{
	DECLARE_DYNAMIC(CReplaceDlg)

public:
	CReplaceDlg(LPCTSTR pszFile, uint64 nExistingSize, uint64 nNewSize, CWnd* pParent = NULL);
	virtual ~CReplaceDlg();

	enum { IDD = IDD_REPLACE };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg void OnYes();
	afx_msg void OnYesToAll();
	afx_msg void OnNo();
	afx_msg void OnCancelAll();
	DECLARE_MESSAGE_MAP()

	CString		m_sFile;
	uint64		m_nExistingSize;
	uint64		m_nNewSize;
	HICON		m_hIcon;
	HICON		m_hFileIcon;
	CStatic		m_IconStatic;
	CStatic		m_PromptStatic;
	CStatic		m_ExistingTypeStatic;
	CStatic		m_ExistingSizeStatic;
	CStatic		m_NewTypeStatic;
	CStatic		m_NewSizeStatic;
	CStatic		m_ExistingIconStatic;
	CStatic		m_NewIconStatic;
};

#endif
