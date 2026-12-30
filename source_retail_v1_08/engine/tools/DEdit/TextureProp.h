#if !defined(AFX_TEXTUREPROP_H__FDB09C81_64C5_11D1_99E4_0060970987C3__INCLUDED_)
#define AFX_TEXTUREPROP_H__FDB09C81_64C5_11D1_99E4_0060970987C3__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000
// TextureProp.h : header file
//


#include "texturedata.h"
#include "texturepreviewwnd.h"


#define TPROP_DATAFORMAT			(1<<0)


/////////////////////////////////////////////////////////////////////////////
// CTextureProp dialog

class CTextureProp : public CDialog
{
// Construction
public:
	CTextureProp(CWnd* pParent = NULL);   // standard constructor
	virtual ~CTextureProp();

	// The format of the texture, and the format that the user selected
	CTexPixelFormat		m_Format;

	// These will be set in OnOk for whatever the user edited.
	DWORD				m_ChangeFlags;
	BOOL				m_bAllowChange;

	// The file to display
	CString				m_sFileName;

// Dialog Data
	//{{AFX_DATA(CTextureProp)
	enum { IDD = IDD_TEXTUREPROP };
	//}}AFX_DATA

private:

	// The texture, converted for the preview
	CTextureData		m_Texture;

	// What is displayed of the texture
	uint32				m_nMipMap;
	uint32				m_nSlice;
	uint32				m_nZoom;

	uint32				m_nNumMipMaps;
	uint32				m_nNumSlices;

	int					m_nChannel;
	CScrollBar			m_SizeGrip;
	CTexturePreviewWnd	m_Preview;
	CButton				m_OK;
	CButton				m_Cancel;

	void	SetCheckBox(UINT id, BOOL bCheck);
	void	SetChange(DWORD id, DWORD flag);

	// Update the controls of the format and the amount of memory
	void	SetupFormat();
	void	UpdateMemorySize();

	void	SetFormat(const CTexPixelFormat& Format);
	void	RepositionControls(int nWidth, int nHeight);

	// The position of the window
	void	Load();
	void	Save();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CTextureProp)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CTextureProp)
	virtual BOOL OnInitDialog();
	afx_msg void OnFormat32bit();
	afx_msg void OnFormatDxt1();
	afx_msg void OnFormatDxt3();
	afx_msg void OnFormatDxt5();
	afx_msg void OnChannelChange();
	afx_msg void OnDeltaposMipMap(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeltaposSlice(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeltaposZoom(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnSizing(UINT nSide, LPRECT lpRect);
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TEXTUREPROP_H__FDB09C81_64C5_11D1_99E4_0060970987C3__INCLUDED_)
