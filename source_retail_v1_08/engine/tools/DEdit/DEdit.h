//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#ifndef __DEDIT_H__
#define __DEDIT_H__


// DEdit.h : main header file for the DEDIT application
//

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols
#include "deditoptions.h"
#include "oldtypes.h"
#include "modelmgr.h"
#include "recentmenumgr.h"

class CMainFrame;
class CDEditOptions;
class CHotKeyDB;
class CDEditCommandLineInfo;


/////////////////////////////////////////////////////////////////////////////
// CDEditApp:
// See DEdit.cpp for the implementation of this class
//
class CDEditApp : public CWinApp
{
	
// Member functions...

public:

	CDEditApp();
	~CDEditApp();
	
	void					LoadRegistryStuff();
	void					SaveRegistryStuff();

	// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDEditApp)
public:
		virtual BOOL InitInstance();
		virtual BOOL PreTranslateMessage(MSG* pMsg);
		virtual BOOL OnIdle(LONG lCount);
		virtual BOOL SaveAllModified();
		virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
//}}AFX_VIRTUAL


// Member data...
	
public:

	char		m_WorkingDir[MAX_PATH];		// The working directory
	char		m_ExeDirectory[MAX_PATH];	// The directory which the DEdit.exe file was run resides	

	// Global preferences.
	BOOL		m_bFullUpdate;
	int			m_TextureDisplaySize;

	//gets the model manager for the application
	CModelMgr&	GetModelMgr()						{ return m_ModelMgr; }


	//sets up the hot key database to reflect a specified database
	void		SetHotKeyDB(const CHotKeyDB& NewDB);

	// Document templates.
	CMultiDocTemplate		*m_pWorldTemplate;

	// Access to member variables
	CDEditOptions			&GetOptions()			{ return m_DEditOptions; }

	//opens a project or a world, depending on the type of the file
	bool					OpenFile(const char* pszFilename);

	//adds a file to the recently used projects or worlds
	CRecentMenuMgr&			GetRecentMenuMgr()							{ return m_RecentMenuMgr; }

	// Implementation
	//{{AFX_MSG(CDEditApp)
		afx_msg void OnAppAbout();
		afx_msg void OnFileNewProject();
		afx_msg void OnFileSave();
		afx_msg void OnUpdateFileSave(CCmdUI *pCmdUI);
		afx_msg void OnFileCloseProject();
		afx_msg void OnUpdateFileCloseProject(CCmdUI *pCmdUI);
		afx_msg void OnFileOpen();
		afx_msg void OnFileNewWorld();
		afx_msg void OnUpdateFileNewWorld(CCmdUI *pCmdUI);
		afx_msg void OnFileReloadWorld();
		afx_msg void OnUpdateFileReloadWorld(CCmdUI* pCmdUI);
		afx_msg void OnUpdateFileCloseWorld(CCmdUI *pCmdUI);
		afx_msg void OnFileCloseWorld();
		afx_msg void OnFileSaveWorldAs();
		afx_msg void OnUpdateFileSaveWorldAs(CCmdUI *pCmdUI);
		afx_msg void OnFileOpenWorld();
		afx_msg void OnEditKeyConfiguration();
		afx_msg BOOL OnOpenRecentFile(UINT nID);
		afx_msg void OnDEHomePage();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

protected:


	CGenRegMgr			m_genRegMgr;
	CDEditOptions		m_DEditOptions;

	CModelMgr			m_ModelMgr;

	//the recently used projects and worlds
	CRecentMenuMgr		m_RecentMenuMgr;

	//opens a world, and the project that it belongs to
	bool				OpenWorldFile(const char* pszFilename);

	//registers the file types of the editor with the shell
	void				RegisterFileTypes();

	//executes what was specified on the command line. Returns if a file was opened
	bool				ProcessCommandLine(const CDEditCommandLineInfo& cmdInfo, bool& bExit);

	//the parts of the idle processing, they return if there is more to do
	bool				OnIdleViews(LONG lCount);
	bool				OnIdleAutoSave(LONG lCount);
};

extern CDEditApp theApp;


#include "edithelpers.h"

//#ifdef _DEBUG
//#define new DEBUG_NEW
//#endif

/////////////////////////////////////////////////////////////////////////////


#endif  // __DEDIT_H__


