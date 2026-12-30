//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#ifndef __REGIONDOC_H__
#define __REGIONDOC_H__


// RegionDoc.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CRegionDoc document


#include "editpoly.h"
#include "editregion.h"
#include "editbrush.h"
#include "refs.h"
#include "editprojectmgr.h"
#include "propertiesdlg.h"
#include "editclipboard.h"
#include "undo_mgr.h"

class CEditRegion;

class CPreSectorList;


class CRegionDoc : public CDocument, public CNotifier
{
	friend class CProjectBar;

protected:
	CRegionDoc();           // protected constructor used by dynamic creation
	DECLARE_DYNCREATE(CRegionDoc)




// Attributes
public:

	void				NotifyPropertyChange( CBaseProp *pProp, bool bUpdateView );
	void				NotifyPropertiesChange( bool bUpdateView );


	void				InitUndoBuffers();
	void				TermUndoBuffers();

	//called to have all the properties in objects checked in the proper order for reporting
	//errors back to the debug window
	void				UpdateAllObjectProperties();

	//sets the title for this document for how it shows up in the display
	void				SetTitle(bool bModified);
	void				SetTitleKeepModified();
	
	bool				SaveLTA(bool bFullSave);

	void				StartPreProcessor();
	BOOL				SaveModifiedLTA() { return SaveModified(); }

	CRegionView*		CreateNewRegionView();
 
	bool				LoadLTAIntoRegion( const char* filename, bool bForceSyncObjects, bool bAllowPropSync);

	CEditRegion*		GetRegion()		{ return &m_Region; }

	// Sets the modified flag and (possibly) adds an undo to the buffer.
	void				Modify(CPreAction *pAction=NULL, bool bDeleteAction=false);
	
	// Modify with an action list.  If you pass in NULL or a list with 0 actions, it
	// won't modify the document.
	void				Modify(PreActionList *pActionList, bool bDeleteList=FALSE);

	// Automatically sets up an (ACTION_MODIFYNODE) undo list for all the current selections.
	void				SetupUndoForSelections(bool bOnlyOfType=FALSE, int type=0);

	//invalidates all views of this document causing them to be redrawn
	void				RedrawAllViews( DWORD extraHint=0 );

	//invalidates all perspective views of this document causing them to
	//be redrawn. This should be done for texture operations, and other
	//things which will not be reflected in wireframe modes
	void				RedrawPerspectiveViews(DWORD extraHint=0 );

	void				UpdateSelectionBox( LPARAM extraHint=0 );
	void				NotifySelectionChange();

	// Updates the objects that can be selected with the current filter
	void					UpdateObjectFilter();

	// Updates the objects that can be selected in all of the open documents
	static void				UpdateAllObjectFilters(bool bRedraw);
	static bool				ToggleFilterObjects();
	static bool				IsFilterObjects()					{ return s_bFilterObjects; }

	// True if the objects that don't pass the filter should be filtered out
	static bool				s_bFilterObjects;

	// Recursively updates the flag of the objects that can't be selected with the current filter
	void					RecurseUpdateObjectFilter(CWorldNode* pNode);
	void				SetupPropertiesDlg(bool bShow, bool bShowMultiple = false);

	void				SynchronizePropertyLists( CEditRegion *pRegion, bool bForceSync );
	bool				CheckSynchronize();
	
	// Adds an object to the document
	CBaseEditObj		*AddObject(const char *pClassName, CVector vPos);

	// Binds an object
	void				BindNode(CWorldNode *pChild, CWorldNode *pParent, PreActionList *pActionList = NULL);

	// Selects a node
	void				SelectNode(CWorldNode *pNode, bool bClearSelections=TRUE);
	
	// Moves the selected nodes to the indicated parent node.
	// This sets up the undo information as well.
	void				MoveSelectedNodes(CWorldNode *pParentNode);

	// Converts an object from one class to another.  A pointer to the object is then returned.
	CBaseEditObj		*ConvertObjectClass(CBaseEditObj *pOldObject, const char *lpszClassName);

	// resize texture mapping coordinates based on a new texture size

	// Clone the selected nodes (Note : This uses the clipboard to make the clone)
	void				Clone();
 
	//updates the backup name to reflect any changes in the filename or 
	//to the autosave options
	void				UpdateBackupName(const char* pszFilename);

	// Select the brushes which are using a given texture
	void				SelectBrushesByTexture(const char *pFilename);

	// Tag the indicated polygon.  Note that this handles filtering out polys that
	// are already tagged.
	void				TagPoly(const CPolyRef &cPoly);

	//this will setup the documents backup file name information as well as
	//open up the specified LTA and load it into the region. This is essentially
	//the internals to OnOpenDocument, but are broken out to allow forcing 
	//synchronization without breaking the overriding of OnOpenDocument
	//from CDocument
	bool				InitDocument(LPCTSTR lpszPathname, bool bForceSync, bool bAllowPropSync);



public:	

	//the ratio of the XY coordinate of the center of the splitter view. These
	//ranges from 0 to 1 and are used when switching to full screen views, and then
	//switching back
	float				m_fSavedSplitCenterX;
	float				m_fSavedSplitCenterY;

	// Used while attempting to synchronize property lists.
	bool				m_bCanSynchronize;

	// Set while the property lists are brought up to date without asking the user.
	bool				m_bForceSynchronize;

	// World name (like 'World1')
	CString				m_WorldName;
	
	// The full filename for the world (like 'c:\proj\blah\World1.lta').
	CString				m_FileName;
	CString				m_BackupName;

	// Current selection boundaries.
	CVector				m_SelectionMin, m_SelectionMax;


	// All the selection stuff.
	CVertRef					m_ImmediateVertexTag;
	CEdgeRef					m_ImmediateEdgeTag;
	CBrushRef					m_ImmediateBrushTag;
	
	CEditBrush					m_DrawingBrush;
	
	CVertRefArray				m_TaggedVerts;

	CBrushRefArray				m_TaggedBrushes;
	
	// Note: there is ALWAYS one entry in here.  It is the immediate poly.
	CPolyRefArray				m_TaggedPolies;


public:

	// The sectors and their visibility, and when they were built. NULL if they were not built.
	CPreSectorList				*m_pSectorList;
	CString						m_sSectorBuildTime;

	// Takes over the list, and frees the previous one
	void						SetSectorList(CPreSectorList* pSectorList);

	CEditRegion					m_Region;
	CStringHolder				m_RegionStringHolder;


	// Backups for the undo buffer.
	CUndoMgr					m_UndoMgr;
			
// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CRegionDoc)
	public:
	virtual void Serialize(CArchive& ar);   // overridden for document i/o
	virtual BOOL OnSaveDocument(LPCTSTR lpszPathName);
	virtual BOOL OnOpenDocument(LPCTSTR lpszPathName);
	virtual void OnCloseDocument();
	protected:
	virtual BOOL OnNewDocument();
	virtual BOOL SaveModified();
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CRegionDoc();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

	// Generated message map functions
protected:
	//{{AFX_MSG(CRegionDoc)
	afx_msg void	OnUpdateEditCopy( CCmdUI *pCmdUI );
	afx_msg void	OnEditCopy();
	afx_msg void	OnUpdateEditCut( CCmdUI *pCmdUI );
	afx_msg void	OnEditCut();
	afx_msg void	OnUpdateEditPaste( CCmdUI *pCmdUI );
	afx_msg void	OnEditPaste();
	afx_msg void	OnUpdateEditStamp( CCmdUI *pCmdUI );
	afx_msg void	OnEditStamp();
afx_msg void OnEditPasteAlternate();
afx_msg void OnUpdateEditPasteAlternate(CCmdUI* pCmdUI);
//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


//gets the bounding box of a node, and optionally of its children. Returns if there was something
//with a size
bool GetNodeBounds(CWorldNode* pNode, bool bRecurse, LTVector& vMin, LTVector& vMax);

#endif  // __REGIONDOC_H__


