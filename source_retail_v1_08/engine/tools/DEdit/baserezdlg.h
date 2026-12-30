//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

// This module defines the CBaseRezDlg class, which all the resource 
// dialogs derive from.  

#ifndef __BASEREZDLG_H__
#define __BASEREZDLG_H__


	#include "resourcemgr.h"
	#include "d_filemgr.h"
	#include "mrcext.h"
	#include "projecttabcontrolbar.h"
	#include "sourcecontrolmgr.h"

	class CBaseRezDlg : public CProjectTabControlBar
	{
		public:

						DECLARE_DYNAMIC(CBaseRezDlg);

						CBaseRezDlg();
			virtual		~CBaseRezDlg();
			
			void		InitBaseRezDlg(CString ext, CTreeCtrl *pTree, CListCtrl *pList, resource_type resType);
			CString		GetCurDirPath() {return m_csCurrentDir;}
			void		ClearAll();
			BOOL		IsDirectorySelected()	{return !!m_hCurrentItem;}

			DDirIdent*	GetFirstDirectory();
			DDirIdent*	GetSelectedDirectory();


		// Overrides.
		public:

			virtual void UpdateDirectories();	// Call when the directories change.
			virtual void PopulateList();		// Call to repopulate the list.
			
			// Called every time it adds a file to the file list.  The default sets
			// tab 1 to the file size and tab 2 to the last modified date.
			// The item data will have been set to the DFileIdent* already.
			virtual void SetListItemText(int nItem, CString &relativeFilename);

			// Fetches the text of an item of the list again
			virtual void UpdateListItemText(int nItem);

			// Lists the files that source control has to handle together with the named one
			virtual void GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files);

			// Adds a directory, and those above it, to the tree
			virtual void AddDirectory(DDirIdent* pIdent);

			// Gets the index of the state image that shows the source control status
			virtual int	GetSourceControlImage(int nStatus);

			// Appends the source control commands for the file to the popup menu
			virtual bool AppendSourceControlMenu(CMenu* pPopup, DFileIdent* pFileIdent);

			// Gets the ID of the menu with the source control commands for the file
			virtual uint32 SourceControlMenuForFile(DFileIdent* pFileIdent);

			// Shows the current source control status of one or all files
			virtual void UpdateSourceControlForFile(const char* szFile);
			virtual void UpdateSourceControl();

			virtual int	OnToolHitTest(CPoint point, TOOLINFO* pTI) const;

			// Scans the directories of the project and hands them to the dialogs that show their type
			static void	AnalyzeDirectoryStructure();

			void		OnOK( ) {}

		
		protected:
			
			// Adds a file to the list.  Must use a relative filename.
			int			AddFileToList(CString relativeFilename);
			int			FindFileInList(DFileIdent *pFileIdent );
			BOOL		SelectFileInList(DFileIdent *pFileIdent, BOOL bSelect = TRUE );
			
			// Returns TRUE if it ended up adding any directories.
			BOOL		RecurseAndAddDirs(HTREEITEM hParent);

			// Recurses through all directories and adds them to the dialogs
			static BOOL	RecurseAndAddDirsAll(DDirIdent* pParentIdent);

			virtual BOOL OnInitDialogBar();

			// This is called when the window is docked
			virtual void	OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {}
			virtual void	OnSizedOrDocked(int cx, int cy, BOOL bFloating, int flags);

			// This is called to reposition the controls
			virtual void	RepositionControls();

		// Members.
		public:
			
			// The item whose tool tip is kept, and its text
			mutable int		m_nToolTipItem;
			mutable CString	m_sToolTip;

			CString			m_Extension; // File extension of resource.
			CTreeCtrl		*m_pTree;
			CListCtrl		*m_pList;
			resource_type	m_ResourceType;

			CString		m_csCurrentDir;	// Current directory (relative pathname);
			HTREEITEM	m_hCurrentItem;
	
		protected:

			afx_msg void OnExploreDirectory();
			afx_msg void OnUpdateExploreDirectory(CCmdUI* pCmdUI);
			afx_msg void OnExploreFile();
			afx_msg void OnUpdateExploreFile(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlAdd();
			afx_msg void OnUpdateSourceControlAdd(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlDelete();
			afx_msg void OnUpdateSourceControlDelete(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlEdit();
			afx_msg void OnUpdateSourceControlEdit(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlGetLatest();
			afx_msg void OnUpdateSourceControlGetLatest(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlHistory();
			afx_msg void OnUpdateSourceControlHistory(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlSubmit();
			afx_msg void OnUpdateSourceControlSubmit(CCmdUI* pCmdUI);
			afx_msg void OnSourceControlRevert();
			afx_msg void OnUpdateSourceControlRevert(CCmdUI* pCmdUI);
			DECLARE_MESSAGE_MAP()
	};


#endif  // __BASEREZDLG_H__

