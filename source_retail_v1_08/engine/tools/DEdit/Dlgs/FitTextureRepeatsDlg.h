// FitTextureRepeatsDlg.h : how often a texture is repeated when it is fit to a polygon
// (File, class and member names reconstructed.)

#ifndef __FITTEXTUREREPEATSDLG_H__
#define __FITTEXTUREREPEATSDLG_H__

#include "resource.h"

class CFitTextureRepeatsDlg : public CDialog
{
public:

	CFitTextureRepeatsDlg(CWnd* pParent = NULL);

	enum { IDD = IDD_FIT_TEXTURE_REPEATS };

	float		GetRepeatsU() const		{ return m_fRepeatsU; }
	float		GetRepeatsV() const		{ return m_fRepeatsV; }

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);

	virtual BOOL	OnInitDialog();
	virtual void	OnOK();
	virtual void	OnCancel();

	afx_msg void	OnReset();
	afx_msg void	OnChangeRepeats();

	DECLARE_MESSAGE_MAP()

private:

	// Reads the edit controls, without the messages of the data exchange when a number is not valid
	void		UpdateRepeats();

	float		m_fRepeatsU;
	float		m_fRepeatsV;

	// Set as soon as the controls exist
	bool		m_bInitialized;
};

#endif
