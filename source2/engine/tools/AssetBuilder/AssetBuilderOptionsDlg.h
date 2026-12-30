// Asks what to build. (Class name is the authors' own, member names reconstructed.)
#ifndef __ASSETBUILDEROPTIONSDLG_H__
#define __ASSETBUILDEROPTIONSDLG_H__

#include "resource.h"
#include "MPListCtrl.h"

class CAssetBuilderOptionsDlg : public CDialog
{
	DECLARE_DYNAMIC(CAssetBuilderOptionsDlg)

public:
	CAssetBuilderOptionsDlg(CWnd* pParent = NULL);
	virtual ~CAssetBuilderOptionsDlg();

	enum { IDD = IDD_ASSETBUILDER_OPTIONS };

	CString		m_sProjectFile;
	CString		m_sLogFile;
	CString		m_sExtensions;
	CString		m_sPlatforms;
	bool		m_bFullRebuild;
	bool		m_bSourceControl;
	bool		m_bPauseWhenDone;

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	PreTranslateMessage(MSG* pMsg);
	virtual BOOL	OnInitDialog();
	virtual void	OnOK();
	virtual void	OnCancel();

	DECLARE_MESSAGE_MAP()

	afx_msg void	OnBrowseProject();
	afx_msg void	OnBrowseLog();
	afx_msg void	OnProjectChanged();
	afx_msg void	OnDestroy();

private:
	void		AddAssetTypes();
	CString		GetCheckedExtensions();
	CString		GetCheckedPlatforms();
	void		LoadSettings();
	void		SaveSettings();

	CComboBox		m_ctrlProject;
	CComboBox		m_ctrlLog;
	CToolTipCtrl	m_ToolTip;
	CButton			m_ctrlBrowseProject;
	CButton			m_ctrlBrowseLog;
	CMPListCtrl		m_ctrlAssetTypes;
	CMPListCtrl		m_ctrlPlatforms;
	CButton			m_ctrlFullRebuild;
	CButton			m_ctrlSourceControl;
	CButton			m_ctrlPauseWhenDone;
};

#endif
