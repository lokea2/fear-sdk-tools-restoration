#ifndef __TEXTUREDLG_H__
#define __TEXTUREDLG_H__

#include "resourcemgr.h"
#include "baserezdlg.h"
#include "baseimgdlg.h"


/////////////////////////////////////////////////////////////////////////////
// CTextureDlg dialog

class CTextureDlg : public CBaseImgDlg
{
// Construction
public:
	CTextureDlg();			// standard constructor
	virtual ~CTextureDlg();	// destructor

// Dialog Data
	//{{AFX_DATA(CTextureDlg)
	enum { IDD = IDD_TEXTURE_TABDLG };
	//}}AFX_DATA

	void	SetListItemText(int nItem, CString &relativeFilename);

	CTreeCtrl	m_TextureTree;
	CListCtrl	m_TextureList;

	CPreviewCtrl	m_TexturePreview;

	CImageList	*m_pIconList;
	CImageList	*m_pIconList2;

	HFONT		m_hFont;

	HTREEITEM	m_hCurrentTextureDir;
	int			m_nCurrentTextureIndex;
	void		ChangeSelection(int nIndex, BOOL bClearSelect = TRUE);
	BOOL		DoImportOperation(DWORD flags );
	bool		DoImportCubeMapOperation( );
		bool		DoImportNormalMapOperation( );
	BOOL		DoExportPcxOperation( );
	void		DoRenameTexture( );
	BOOL		DoMakeTextureWritable( );
	BOOL		DoTextureProperties( );
	BOOL		DoTextureProperties( CMoArray<DFileIdent*>& selections );

	// Create a texture from another file
	bool		CopyImageToTexture( const char *pImageFilename, const char *pTextureFilename );
	bool		CopyDTXToTexture( const char *pDTXFilename, const char *pTextureFilename );

	// Finds a specified texture in the list
	BOOL		FindTexture(DFileIdent *pTexture, BOOL bRecurse = FALSE, HTREEITEM hBaseTree = 0);
	// Tries to find a specified texture based on the filename instead of searching recursively
	BOOL		FastFindTexture(DFileIdent *pTexture);

	//this must be overridden by a derived class to render the icon for the appropriate
	//list item
	virtual bool	RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem); 

	virtual void	SaveLayout();
	virtual void	LoadLayout();

	//shows the selected texture
	void			UpdatePreview();


// Overrides
	//{{AFX_VIRTUAL(CTextureDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	BOOL OnInitDialogBar();

	// This is called to reposition the controls
	virtual void	RepositionControls();

	// Generated message map functions
	//{{AFX_MSG(CTextureDlg)	
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnSelTexture( NMHDR * pNMHDR, LRESULT * pResult );
	afx_msg void OnOpenTexture( NMHDR * pNMHDR, LRESULT * pResult );
	afx_msg void OnKeySelTexture(NMHDR * pnkd, LRESULT * pResult );
	afx_msg void OnSelchangedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDestroy();
	afx_msg void OnItemexpandingBaserezTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnItemexpandedDirectory(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}


#endif 
