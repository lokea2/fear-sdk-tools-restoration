// ModelPropertiesDlg.h: the properties of the model that the packer uses
//
//////////////////////////////////////////////////////////////////////

#ifndef __MODELPROPERTIESDLG_H__
#define __MODELPROPERTIESDLG_H__

class CModelPropertiesDlg : public CDialog
{
public:
	CModelPropertiesDlg(CWnd* pParent = NULL);

	enum { IDD = IDD_MODELPROPERTIES };

	// Filled out before DoModal, and read again after it
	uint32		m_nCompressionType;
	bool		m_bExcludeGeom;
	float		m_fMinBoneWeight;
	float		m_fAdditiveVisibleRadius;

protected:
	virtual BOOL OnInitDialog();

	afx_msg void OnChange();
	DECLARE_MESSAGE_MAP()

	bool		m_bInitialized;
};

#endif  // __MODELPROPERTIESDLG_H__
