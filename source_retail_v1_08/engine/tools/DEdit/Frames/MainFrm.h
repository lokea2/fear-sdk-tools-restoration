//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#ifndef __MAINFRM_H__
#define __MAINFRM_H__

// MainFrm.h : interface of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

class CProjectBar;


#include "colorselectdlg.h"
#include "editprojectmgr.h"
#include "editclipboard.h"

#include "mrcext.h"	//schlegz for new project bar
#include "brushcontexttoolbar.h"
#include "navigatortoolbar.h"
#include "mpsplashwnd.h"
#include "dedockframewnd.h"

class CPropertiesDlg;
class CNodeView;
class CTextureDlg;
class CPhysicsDlg;
class CWorldsDlg;
class CSoundDlg;
class CSpriteDlg;
class COcclusionDlg;
class CMaterialInstanceDlg;
class CSpecialEffectDlg;
class CHtmlBar;
class CPrefabDlg;

class CProjectControlBarInfo;
class CMainFrame : public CMRCMDIFrameWndSizeDock	//SCHLEGZ changed to new frame for new project bar support
{
	DECLARE_DYNAMIC(CMainFrame)
public:
	CMainFrame();

	enum ProjectControl
	{
		CB_WORLDSVIEW = 0,
		CB_TEXTUREVIEW,
		CB_NODESVIEW,
		CB_PROPERTIESVIEW,
		CB_SOUNDVIEW,
		CB_SPRITEVIEW,
		CB_PREFABVIEW,
		CB_MATERIALVIEW,
		CB_FXVIEW,
		CB_OCCLUSIONVIEW,
		CB_LAST_CONTROL_INDEX
	};

// Attributes
public:

	//hides the splash screen after the specified number of milliseconds
	void			HideSplashScreen(UINT nDelay)	{ m_SplashWnd.HideSplashScreen(nDelay); }

	CStatusBar*		GetStatusBar()			{ return &m_wndStatusBar; }
	CDEditToolbar*	GetToolBar()			{ return &m_wndMainBar; }

	CDEditToolbar*	GetNodeViewToolbar()	{ return &m_NodeViewToolbar; }
	CDEditToolbar*	GetWorldEditToolbar()	{ return &m_WorldEditToolbar; }
	CDEditToolbar*	GetPanelToolbar()		{ return &m_PanelToolbar; }
	CDEditToolbar*	GetSourceControlToolbar()	{ return &m_SourceControlToolbar; }
	CProjectBar*	GetProjectBar()			{ return m_pProjectBar; }
	CHtmlBar*		GetHtmlBar()			{ return m_pHtmlBar; }

	CNodeView*		GetNodeView()			{ return m_pNodeView; }
	CPropertiesDlg*	GetPropertiesDlg()		{ return m_pPropertiesDlg; }		
	CTextureDlg*	GetTextureDlg()			{ return m_pTextureDlg; }
	CWorldsDlg*		GetWorldsDlg()			{ return m_pWorldsDlg; }
	CSoundDlg*		GetSoundDlg()			{ return m_pSoundDlg; }
	COcclusionDlg*	GetOcclusionDlg()		{ return m_pOcclusionDlg; }
	CSpriteDlg*		GetSpriteDlg()			{ return m_pSpriteDlg; }
	CPrefabDlg*		GetPrefabDlg()			{ return m_pPrefabDlg; }
	CMaterialInstanceDlg*	GetMaterialDlg()		{ return m_pMaterialDlg; }
	CSpecialEffectDlg*	GetSpecialEffectDlg()	{ return m_pSpecialEffectDlg; }

	CEditModeToolbar&	GetBrushContextToolbar()	{ return m_BrushContextToolbar; }
	int				GetWorldEditMode()		{ return m_WorldEditMode; }

	int				GetNodeSelectionMode()	{ return m_NodeSelectionMode; }

	// Returns how many levels are open
	int				GetNumOpenRegionDocs();

	// Moves a view so that a point is in its center
	void			CenterViewOnPoint(CView* pView, LTVector vCenter);

	// Moves a view so that it shows all of a box around the specified center
	void			CenterViewOnBox(CView* pView, LTVector vMin, LTVector vMax, LTVector vCenter);

	// The list with the positions of the navigator
	CNavToolbar&	GetNavigatorToolbar()		{ return m_NavigatorToolbar; }
	void			SetToolTips( );
	BOOL			IsClosing( )			{ return m_bClosing; }

	CEditClipboard *GetClipboard( )			{ return &m_Clipboard; }

	void			EnableAccelerators()	{ m_bDisableAccelerators = FALSE; }
	void			DisableAccelerators()	{ m_bDisableAccelerators = TRUE; }
	BOOL			ShouldIgnoreMsgsInPrefabs() { return m_bIgnoreMsgsInPrefabs; }


// Operations
public:
	void			UpdateStatusText(int nIndex, const char* szText);

	void			InitProjectBar();

	int				GetNumRegionDocs();
	void			UpdateAllRegions( LPARAM hint );
	
	// Updates the menu bar with the mode menus.  This basically adds
	// the correct menu and removes the incorrect menu.
	void			UpdateModeMenus();

	// Returns a pointer to the mode menu
	CMenu			*GetModeMenu()			{ return &m_modeMenu; }

	// Centers the views at the specific coordinate.
	// Pass in TRUE if you wish to center perspective views as well.		
	void			CenterViewsAtVector(CVector vCenter, BOOL bCenterPerspective=TRUE);
	
	// Call this to add a project control info structure based on the
	// control type.
	// Returns: pointer to the allocated control info structure.
	CProjectControlBarInfo	*AddProjectControlInfo(CMoArray<CProjectControlBarInfo *> &controlArray,
												   CMainFrame::ProjectControl controlType);

	// This creates a project bar window (from the control type) and returns
	// a pointer to the created window.  Note that it doesn't allocate a new
	// CMRCSizeDialogBar, it is just returning a pointer to the window that
	// is assocated with the control type.
	CMRCSizeDialogBar		*CreateProjectControlBar(CMainFrame::ProjectControl controlType);

	// This destroys a project bar window and returns a pointer to the
	// destroyed window.
	CMRCSizeDialogBar		*DestroyProjectControlBar(CMainFrame::ProjectControl controlType);

	//Given a world name, this will use the options and launch a process to run the 
	//specified world name
	bool					RunWorld(const char* pszWorldName);

	//runs the external viewer of the project on the specified world
	bool			ViewWorld(const char* pszWorldName);

private:

	void			DockControlBarRightOf(CToolBar* Bar,CToolBar* LeftOf);
	// Creates a toolbar and loads its buttons
	bool			CreateToolbar(CToolBar* pToolbar, UINT nID, UINT nResourceID);

	// Places the main window where it was. pShowCmd takes the way to show it.
	bool			RestoreWindowPlacement(int* pShowCmd);

	void			RestoreRegistryInfo( );
	void			SaveRegistryInfo( );


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMainFrame)
public:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	virtual void ActivateFrame(int nCmdShow = -1);
protected:
	virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);
//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CMainFrame();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:  // control bar embedded members

	int					m_WorldEditMode;
	int					m_NodeSelectionMode;

	BOOL				m_bShown;

	CMPSplashWnd		m_SplashWnd;

	CStatusBar			m_wndStatusBar;

	CDEditToolbar		m_wndMainBar;
	CDEditToolbar		m_NodeViewToolbar;
	CDEditToolbar		m_WorldEditToolbar;
	CDEditToolbar		m_PanelToolbar;
	CDEditToolbar		m_SourceControlToolbar;
	CEditModeToolbar	m_BrushContextToolbar;
	CNavToolbar	m_NavigatorToolbar;

	// The help pages
	CHtmlBar			*m_pHtmlBar;

	// The project bar
	CProjectBar			*m_pProjectBar;
	
	CNodeView			*m_pNodeView;		// The node view
	CPropertiesDlg		*m_pPropertiesDlg;	// The properties dialog		
	CTextureDlg			*m_pTextureDlg;		// The texture dialog
	CWorldsDlg			*m_pWorldsDlg;		// The world dialog
	CSoundDlg			*m_pSoundDlg;		// The sound dialog
	COcclusionDlg		*m_pOcclusionDlg;	// The occlusion dialog
	CSpriteDlg			*m_pSpriteDlg;		// The sprite dialog
	CPrefabDlg			*m_pPrefabDlg;		// The prefab dialog
	CMaterialInstanceDlg		*m_pMaterialDlg;	// The material dialog
	CSpecialEffectDlg	*m_pSpecialEffectDlg;	// The special effect dialog

	// These are the project control bars that the MainFrame owns.
	// The rest of the control bars should be owned by the project bar.
	CMoArray<CProjectControlBarInfo *>	m_projectControls;

	BOOL				m_bToolTips;
	BOOL				m_bClosing;

	CEditClipboard		m_Clipboard;

	CMenu				m_modeMenu;			// The mode menu which is added dynamically
	
	BOOL				m_bIgnoreMsgsInPrefabs;

	BOOL				m_bDisableAccelerators;	// Set while the keys are needed by something else

// Generated message map functions
public:
	//{{AFX_MSG(CMainFrame)
	afx_msg void OnSelectTab(UINT id);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnRunWorld();
	afx_msg void OnUpdateRunWorld(CCmdUI *pCmdUI);
	afx_msg void OnViewWorld();
	afx_msg void OnUpdateViewWorld(CCmdUI *pCmdUI);
	afx_msg void OnShowWorldClasses();
	afx_msg void OnUpdateViewDebugWindow(CCmdUI *pCmdUI);
	afx_msg void OnViewDebugWindow();
	afx_msg void OnUpdateViewTexturePalette(CCmdUI *pCmdUI);
	afx_msg void OnViewTexturePalette();
	afx_msg void OnUpdateSingleNodeSelection( CCmdUI *pCmdUI );
	afx_msg void OnUpdateMultiNodeSelection( CCmdUI *pCmdUI );
	afx_msg void OnSingleNodeSelection();
	afx_msg void OnMultiNodeSelection();
	afx_msg void OnReloadPalettes();
	afx_msg void OnClose();
	afx_msg void OnUpdateProjectOpen( CCmdUI *pCmdUI );
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnViewProjectWindow();
	afx_msg void OnUpdateViewProjectWindow(CCmdUI* pCmdUI);
	afx_msg void OnPrefabTracker();
	afx_msg void OnUpdatePrefabTracker(CCmdUI* pCmdUI);
	afx_msg void OnObjectTracker();
	afx_msg void OnUpdateObjectTracker(CCmdUI* pCmdUI);
	afx_msg void OnViewColorSelection();
	afx_msg void OnUpdateViewColorSelection(CCmdUI* pCmdUI);
	afx_msg void OnViewLevelTextures();
	afx_msg void OnUpdateViewLevelTextures(CCmdUI* pCmdUI);
	afx_msg void OnViewObjectSearch();
	afx_msg void OnUpdateViewObjectSearch(CCmdUI* pCmdUI);
	afx_msg void OnObjectSelFilter();
	afx_msg void OnUpdateObjectSelFilter(CCmdUI* pCmdUI);
	afx_msg void OnViewLevelError();
	afx_msg void OnUpdateViewLevelError(CCmdUI* pCmdUI);
	afx_msg void OnViewLevelItems();
	afx_msg void OnUpdateViewLevelItems(CCmdUI* pCmdUI);
	afx_msg void OnDestroy();
	afx_msg void OnGeometryEditMode();
	afx_msg void OnUpdateGeometryEditMode(CCmdUI* pCmdUI);
	afx_msg void OnObjectEditMode();
	afx_msg void OnUpdateObjectEditMode(CCmdUI* pCmdUI);
	afx_msg void OnBrushEditMode();
	afx_msg void OnUpdateBrushEditMode(CCmdUI* pCmdUI);
	afx_msg void OnCenterOnSelection();
	afx_msg void OnUpdateCenterOnSelection( CCmdUI *pCmdUI );
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnViewTooltips();
	afx_msg void OnUpdateViewTooltips(CCmdUI* pCmdUI);
	afx_msg void OnOptions();
	afx_msg void OnPaletteEdit();
	afx_msg void OnUpdateMDINext( CCmdUI* pCmdUI);
	afx_msg void OnToggleEditMode();
	afx_msg void OnCenterOnMarker();
	afx_msg void OnUpdateCenterOnMarker(CCmdUI* pCmdUI);
	afx_msg void OnViewToggleFloatingToolbars();
	afx_msg LRESULT OnModelLoaded(WPARAM, LPARAM);
	afx_msg void OnRenameResources();
	afx_msg void OnUpdateRenameResources( CCmdUI* pCmdUI);
	afx_msg void OnUpdateWorldObjects();
	afx_msg void OnUpdateUpdateWorldObjects( CCmdUI* pCmdUI);
	afx_msg void OnIgnoreMsgsInPrefabs();
	afx_msg void OnUpdateIgnoreMsgsInPrefabs( CCmdUI* pCmdUI );
	afx_msg void OnViewHelpWindow();
	afx_msg void OnUpdateViewHelpWindow(CCmdUI* pCmdUI);
	afx_msg void OnRenderBrushContexts();
	afx_msg void OnUpdateRenderBrushContexts(CCmdUI* pCmdUI);
	afx_msg void OnFilterObjects();
	afx_msg void OnUpdateFilterObjects(CCmdUI* pCmdUI);
	afx_msg void OnHelpObjectReference();
	afx_msg void OnUpdateHelpObjectReference(CCmdUI* pCmdUI);
	afx_msg void OnRefreshProjectWindows();
	afx_msg void OnUpdateRefreshProjectWindows(CCmdUI* pCmdUI);
	afx_msg void OnViewVisibilityCompiler();
	afx_msg void OnUpdateViewVisibilityCompiler(CCmdUI* pCmdUI);
	afx_msg void OnViewWorldStream();
	afx_msg void OnUpdateViewWorldStream(CCmdUI* pCmdUI);
	afx_msg void OnViewFitTextureRepeats();
	afx_msg void OnUpdateViewFitTextureRepeats(CCmdUI* pCmdUI);
	afx_msg void OnViewBrushFilter();
	afx_msg void OnUpdateViewBrushFilter(CCmdUI* pCmdUI);
	afx_msg void OnGenerateMaterialDependencies();
	afx_msg void OnUpdateGenerateMaterialDependencies(CCmdUI* pCmdUI);
	afx_msg void OnGenerateTexAnimDependencies();
	afx_msg void OnUpdateGenerateTexAnimDependencies(CCmdUI* pCmdUI);
	afx_msg void OnTextureLayer1();
	afx_msg void OnUpdateTextureLayer1(CCmdUI* pCmdUI);
	afx_msg void OnTextureLayer2();
	afx_msg void OnUpdateTextureLayer2(CCmdUI* pCmdUI);
	afx_msg void OnTextureLayer3();
	afx_msg void OnUpdateTextureLayer3(CCmdUI* pCmdUI);
	afx_msg void OnTextureLayer4();
	afx_msg void OnUpdateTextureLayer4(CCmdUI* pCmdUI);
	afx_msg void OnTextureMapping1();
	afx_msg void OnUpdateTextureMapping1(CCmdUI* pCmdUI);
	afx_msg void OnTextureMapping2();
	afx_msg void OnUpdateTextureMapping2(CCmdUI* pCmdUI);
	afx_msg void OnTextureMapping3();
	afx_msg void OnUpdateTextureMapping3(CCmdUI* pCmdUI);
	afx_msg void OnTextureMapping4();
	afx_msg void OnUpdateTextureMapping4(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlSubmitAll();
	afx_msg void OnUpdateSourceControlSubmitAll(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlRevertAll();
	afx_msg void OnSourceControlRefresh();
	afx_msg void OnUpdateSourceControlRefresh(CCmdUI* pCmdUI);
	afx_msg void OnUpdateSourceControl(CCmdUI* pCmdUI);
	afx_msg void OnMaterialTracker();
	afx_msg void OnUpdateMaterialTracker(CCmdUI* pCmdUI);
	afx_msg void OnShaderTracker();
	afx_msg void OnUpdateShaderTracker(CCmdUI* pCmdUI);
	afx_msg void OnMaterialTextureTracker();
	afx_msg void OnUpdateMaterialTextureTracker(CCmdUI* pCmdUI);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

class CProjectControlBarInfo
{
public:
	CProjectControlBarInfo() {}
	
	CProjectControlBarInfo(CMRCSizeDialogBar *pWnd, DWORD title, DWORD dlg, DWORD selectID, CMainFrame::ProjectControl controlType)
	{
		m_pWnd = pWnd;					
		m_TitleStringID = title;
		m_DialogID = dlg;
		m_SelectID = selectID;
		m_ControlType=controlType;
	}

	CMRCSizeDialogBar			*m_pWnd;
	DWORD						m_TitleStringID;
	DWORD						m_DialogID;	
	DWORD						m_SelectID;
	CMainFrame::ProjectControl	m_ControlType;
};

typedef CMoArray<CProjectControlBarInfo *> CProjectControlBarInfoArray;

/////////////////////////////////////////////////////////////////////////////


#endif  // __MAINFRM_H__



