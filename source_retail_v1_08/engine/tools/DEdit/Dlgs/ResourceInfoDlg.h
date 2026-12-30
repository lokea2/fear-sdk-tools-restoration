#ifndef __RESOURCEINFODLG_H__
#define __RESOURCEINFODLG_H__

// Asks for the name, the picture and the description of a prefab, world or effect
class CResourceInfoDlg : public CDialog
{
public:
	CResourceInfoDlg(CWnd* pParent = NULL);

	enum { IDD = IDD_RESOURCE_INFO };

	CString	m_sName;
	CString	m_sPreview;
	CString	m_sDescription;
	bool	m_bEnableName;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void BrowsePreview();

	afx_msg void OnBrowsePreview();
	DECLARE_MESSAGE_MAP()
};

#endif // __RESOURCEINFODLG_H__
