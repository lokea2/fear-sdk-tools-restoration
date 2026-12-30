//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditHelpers.h
//
//	PURPOSE	  : Defines lots of little helper functions and classes.
//
//	CREATED	  : December 14 1996
//
//
//------------------------------------------------------------------

#ifndef __EDITHELPERS_H__
	#define __EDITHELPERS_H__

	
	// Includes....
	#include "debugdlg.h"
	#include "propertiesdlg.h"
	#include "colorselectdlg.h"
	#include "dedit.h"


	
	class CProjectBar;
	class CEditProjectMgr;
	class CNodeView;
	class CRegionDoc;
	class CTextureDlg;
	class CWorldsDlg;
	class CSoundDlg;
	class CSpriteDlg;
	class CPrefabDlg;
	class CLevelErrorDlg;
	class CLevelTexturesDlg;
	class CObjectSearchDlg;
	class CRenameResourceDlg;
	class CLevelItemsDlg;
	class CObjectSelFilterDlg;
	class CBrushContextFilterDlg;
	class COcclusionDlg;
	class CMaterialInstanceDlg;
	class CSpecialEffectDlg;
	class CVisCompilerDlg;
	class CFitTextureRepeatsDlg;

	CDEditApp*			GetApp();

	
	// Management for the properties dlg.
	void				AddDebugMessage(char *pMsg, ...);
	
	CDebugDlg*			GetDebugDlg();
	CPropertiesDlg*		GetPropertiesDlg();
	CTextureDlg*		GetTextureDlg();
	CWorldsDlg*			GetWorldsDlg();
	CSoundDlg*			GetSoundDlg();
	COcclusionDlg*		GetOcclusionDlg();
	CSpriteDlg*			GetSpriteDlg();
	CPrefabDlg*			GetPrefabDlg();
	CMaterialInstanceDlg*		GetMaterialDlg();
	CSpecialEffectDlg*	GetSpecialEffectDlg();
	CVisCompilerDlg*	GetVisCompilerDlg();
	CFitTextureRepeatsDlg*	GetFitTextureRepeatsDlg();

	CColorSelectDlg*	GetColorSelectDlg();
	CLevelErrorDlg*		GetLevelErrorDlg();
	CLevelItemsDlg*		GetLevelItemsDlg();
	CLevelTexturesDlg*	GetLevelTexturesDlg();
	CObjectSearchDlg*	GetObjectSearchDlg();
	CRenameResourceDlg* GetRenameResourceDlg();
	CNodeView *			GetNodeView( );
	CObjectSelFilterDlg*GetObjectSelFilterDlg();
	CBrushContextFilterDlg*	GetBrushContextFilterDlg();

	CMainFrame*			GetMainFrame();	
	CProjectBar*		GetProjectBar();
	CEditProjectMgr*	GetProject();
	class CProjectDirInfo&	GetProjectDirInfo();
	struct DFileMgr_t*	GetFileMgr();
	
	// Get the active region doc (current doc in the foreground).
	CRegionDoc*			GetActiveRegionDoc();

	// Redraws all of the documents
	void				RedrawAllDocuments();

	//Gets which texture layer is currently being manipulated
	uint32				GetCurrTexture();
	void				SetCurrTexture(uint32 nCurrTex);

	//Gets and sets which texture mapping is currently being manipulated
	uint32				GetCurrMapping();
	void				SetCurrMapping(uint32 nCurrMapping);

	// Displays a message box with the app's name in it.
	int					AppMessageBox( UINT idString, UINT nType );
	int					AppMessageBox( const char *pStr, UINT nType );

	// Displays a message box with strings of the resources, the text is formatted with the
	// parameters that follow. If there is no parent the main window is used.
	int					ShowMessageBox( CWnd *pParent, UINT nType, UINT idCaption, UINT idText, ... );

	inline BOOL IsKeyDown( int key )
	{
		return GetAsyncKeyState(key) & 0x8000;
	}

	class CHelperFileDlg : public CFileDialog
	{
		public:

							CHelperFileDlg(	
									BOOL bOpenFileDialog, LPCTSTR lpszDefExt = NULL, LPCTSTR lpszFileName = NULL, 
									DWORD dwFlags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, LPCTSTR lpszFilter = NULL, 
									CWnd* pParentWnd = NULL  );

			int				DoModal();
			
	
		private:

			char			m_szFileName[50000];

	};




#endif  // __EDITHELPERS_H__

