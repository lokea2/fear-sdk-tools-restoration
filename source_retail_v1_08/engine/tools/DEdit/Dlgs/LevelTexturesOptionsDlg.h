#ifndef __LEVELTEXTURESOPTIONSDLG_H__
#define __LEVELTEXTURESOPTIONSDLG_H__

class CLevelTexturesColumn
{
public:

	void	Init(const char* pszName, bool bOptional, uint32 nWidth)
	{
		m_sName				= pszName;
		m_bEnabled			= true;
		m_bOptional			= bOptional;
		m_nWidth			= nWidth;
		m_nColID			= 0xFFFFFFFF;
	}

	CString		m_sName;
	uint32		m_nColID;
	uint32		m_nWidth;
	bool		m_bOptional;	//the first column can't be disabled
	bool		m_bEnabled;
};


class CLevelTexturesOptionsDlg : public CDialog
{
public:

	CLevelTexturesOptionsDlg(CLevelTexturesColumn* pColumns, uint32 nCount, bool bIgnoreFrozen, bool bIgnoreHidden);
	~CLevelTexturesOptionsDlg();

	BOOL OnInitDialog();
	void OnOK();
	void OnCancel();

	afx_msg void	OnResetAll();

	//the options that are not about columns
	bool					m_bIgnoreFrozen;
	bool					m_bIgnoreHidden;

private:

	CLevelTexturesColumn*	m_pColumns;
	uint32					m_nNumColumns;

	//windows message map
	DECLARE_MESSAGE_MAP()
};

#endif