// RegionDoc.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "regiondoc.h"
#include "worldstreamdlg.h"
#include "sectorvisbuilder.h"
#include "edithelpers.h"
#include "objectselfilterdlg.h"
#include "propertiesdlg.h"
#include "resource.h"
#include "projectbar.h"
#include "regionview.h"
#include "mainfrm.h"
#include "propertyhelpers.h"
#include "edit_actions.h"
#include "deditinternal.h"
#include "LoadLTADialog.h"
#include "LightMapDefs.h"
#include "ltamgr.h"
#include "geomroutines.h"
#include "edithelpers.h"
#include "optionsmisc.h"
#include "levelerrordlg.h"
#include "optionsrun.h"
#include "levelitemsdlg.h"
#include "objectsearchdlg.h"
#include "sectorvisgeometry.h"
#include "sourcecontrolmgr.h"
#include "worldfilelist.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CRegionDoc

IMPLEMENT_DYNCREATE(CRegionDoc, CDocument)

CRegionDoc::CRegionDoc() 
{
	m_pSectorList			= NULL;
	m_sSectorBuildTime		= "N/A";

	m_fSavedSplitCenterX	= 0.5f;
	m_fSavedSplitCenterY	= 0.5f;

	m_TaggedPolies.SetCacheSize(4096);

	m_RegionStringHolder.SetAllocSize( 1000 );

	m_Region.m_pStringHolder = &m_RegionStringHolder;
	m_bCanSynchronize		= false;
	m_bForceSynchronize		= false;

	// Grab maximum undo buffer size out of registry
	int nUndos = (uint32)GetApp()->GetOptions().GetMiscOptions()->GetNumUndos();

	m_UndoMgr.Init(this, nUndos);

	m_TaggedPolies.SetSize(1);

	m_TaggedVerts.SetCacheSize(256);
}


CRegionDoc::~CRegionDoc()
{
	delete m_pSectorList;
	m_pSectorList = NULL;

	//see if we need to delete the files on close -JohnO
	if(GetApp()->GetOptions().DeleteOnClose())
	{
		DeleteFile(m_BackupName);
	}

	//let anything that may hold onto references into this level know about changes
	::GetLevelErrorDlg()->NotifyDocumentClosed(this);
	::GetLevelItemsDlg()->NotifyDocumentClosed(this);
	::GetObjectSearchDlg()->NotifyDocumentClosed(this);
	::GetWorldStreamDlg()->NotifyDocumentClosed(this);

	GetProjectBar()->RemoveRegionDoc(this);
	GetPropertiesDlg()->Term();
}

bool CRegionDoc::s_bFilterObjects = false;

void CRegionDoc::SetSectorList(CPreSectorList* pSectorList)
{
	delete m_pSectorList;
	m_pSectorList = pSectorList;
}




// ---------------------------------------------------------- //
// Initializes the properties dialog based on the current selections.
// ---------------------------------------------------------- //

// Shows the properties of the selected nodes. If more than one node is selected
// the properties they have in common are only listed if bShowMultiple is set, it takes a while.
void CRegionDoc::SetupPropertiesDlg( bool bShow, bool bShowMultiple )
{
	char		typeName[256];
	CEditRegion	*pRegion = GetRegion();

	
	if(pRegion->m_Selections == 0)
	{
		GetPropertiesDlg()->Term();
	}
	else if(pRegion->m_Selections == 1)
	{
		LTStrCpy(typeName, pRegion->m_Selections[0]->GetClassName(), LTARRAYSIZE(typeName));

		CPropList *pList = CreateMainPropertyList(this);
		GetPropertiesDlg()->Init(pList, this, typeName);
	}
	else
	{
		LTStrCpy(typeName, "Multiple Selections", LTARRAYSIZE(typeName));

		if(bShowMultiple)
		{
			CPropList *pList = CreateMainPropertyList(this);
			GetPropertiesDlg()->Init(pList, this, typeName);
		}
		else
		{
			CPropList EmptyList;
			GetPropertiesDlg()->Init(&EmptyList, this, typeName);
		}
	}
}



void CRegionDoc::NotifyPropertiesChange( bool bUpdateView )
{
	// Setup undos.
	SetupUndoForSelections();
	
	ReadPropertiesIntoSelections(this);
	if( bUpdateView )
		RedrawAllViews( );
}


void CRegionDoc::NotifyPropertyChange( CBaseProp *pProp, bool bUpdateView )
{
	// Setup undos.
	SetupUndoForSelections();
	
	ReadPropertyIntoSelections( this, pProp );
	if( bUpdateView )
		RedrawAllViews( );
}


BOOL CRegionDoc::SaveModified()
{
	int			status;
	CString		prompt;

	if( IsModified() )
	{	
		AfxFormatString1( prompt, AFX_IDP_ASK_TO_SAVE, (LPCTSTR)m_WorldName );
		status = AfxMessageBox( prompt, MB_YESNOCANCEL, AFX_IDP_ASK_TO_SAVE );

		if( status == IDYES )
		{
			//! if( !SaveRegion(TRUE))
			if( !SaveLTA(TRUE))
				return FALSE;

			SetModifiedFlag( FALSE );
			SetTitle(false);
		}
		else if( status == IDCANCEL )
		{
			return FALSE;
		}
	}

	return TRUE;
}


bool CRegionDoc::SaveLTA(bool bFullSave)
{
	CString sFileName = bFullSave ? m_FileName : m_BackupName;

	//make sure that we can write to all of the files of the world
	CSourceControlMgr::TFileList FileList;
	AddWorldFiles(sFileName, FileList);

	if(!CSourceControlMgr::GetSingleton().EditFiles(FileList, false))
	{
		CString error;
		error.FormatMessage( IDS_ERROR_SAVING_FILE, sFileName );
		AfxMessageBox( error, MB_ICONERROR );
		return false;
	}

	//we want to see if the file exists and is read only. If so, we should prompt the user
	//to see if they want to make it read only (thus to combat source safe...)
	CFileStatus Status;
	if(CFile::GetStatus(sFileName, Status))
	{
		if(Status.m_attribute & CFile::readOnly)
		{
			//we have a read only file, prompt the user
			CString sMsg;
			sMsg.Format(IDS_SAVETOREADONLYFILE, sFileName);
			if(MessageBox(GetApp()->GetMainWnd()->m_hWnd, sMsg, "Make file writable?", MB_ICONQUESTION | MB_YESNO) == IDNO)
			{
				//they didn't want to make the file writable, bail
				return false;
			}

			//ok, make the file writable
			Status.m_attribute &= ~CFile::readOnly;
			CFile::SetStatus(sFileName, Status);
		}
	}

	BeginWaitCursor();

	CLTAFile OutFile(sFileName, false, CLTAUtil::IsFileCompressed(m_FileName));

	BOOL bFileSaved = FALSE;
	if( OutFile.IsValid() )
	{
		//able to open up the file, so now save it
		m_Region.SaveLTA( &OutFile );
		if(OutFile.Close())
		{
			bFileSaved = TRUE;
		}
	}

	EndWaitCursor();

	if(!bFileSaved)
	{
		CString error;
		error.FormatMessage( IDS_ERROR_SAVING_FILE, sFileName );
		AfxMessageBox( error );
		return false;
	}
	else
	{
		//the other open worlds might use this one as a prefab
		CString sPrefabName = sFileName;
		dfm_GetRelativeFilename(GetFileMgr(), sPrefabName);

		for(uint32 nCurrDoc = 0; nCurrDoc < GetProjectBar()->m_RegionDocs.GetSize(); nCurrDoc++)
		{
			CRegionDoc* pDoc = GetProjectBar()->m_RegionDocs[nCurrDoc];
			if(pDoc != this)
			{
				pDoc->m_Region.GetPrefabMgr()->UpdatePrefab(sPrefabName, pDoc->m_Region.GetRootNode());
				pDoc->UpdateSelectionBox();
			}
		}
	}

	return true;
}

// -------------------------------------------------------------
//! this is where we will change the call to the processor
//  so that it will handle lta files 
void CRegionDoc::StartPreProcessor()
{
	CString sCommand;

	// Get parameters.
	try
	{
		//! change this call to save an LTA file -> SaveLTA(TRUE)
		//! SaveRegion(TRUE);
		//SaveLTA(TRUE);

		if(SaveModifiedLTA()) // Ask user if he/she wishes to save level, if changed
		{

			// Save and then set the working directory
			char szWorkingDirectory[MAX_PATH];
			GetCurrentDirectory(sizeof(szWorkingDirectory), (char *)&szWorkingDirectory);
			SetCurrentDirectory(GetApp()->m_ExeDirectory);

			sCommand.Format("\"%swinpacker\" -file \"%s\"", GetApp()->m_ExeDirectory, GetPathName());

			if( WinExec(sCommand, SW_SHOW) <= 31 )
				AppMessageBox( IDS_ERRORRUNNINGPREPROCESSOR, MB_OK );  

			// Reset the current working directory
			SetCurrentDirectory(szWorkingDirectory);
		}
	}
	catch( CMemoryException * )
	{
		AppMessageBox( IDS_OUTOFMEMORY_SAVING, MB_OK );
	}
}


CRegionView* CRegionDoc::CreateNewRegionView()
{
	CDocTemplate	*pDocTemp = GetApp()->m_pWorldTemplate;
	CFrameWnd		*pFrameWnd;
	
	pFrameWnd = pDocTemp->CreateNewFrame( this, NULL );
	pDocTemp->InitialUpdateFrame( pFrameWnd, this, TRUE );
	return (CRegionView*)pFrameWnd->GetActiveView();
}







































































































































































bool CRegionDoc::LoadLTAIntoRegion( const char* filename, bool bForceUpdateObjects, bool bAllowPropSync)
{
	// RegionLoadStatus		LoadLTA( char* filename, CEditProjectMgr* pProject=NULL );
	// SetModifiedFlag( FALSE );
	// NotifySelectionChange();

	CLoadLTADialog LoadDlg;
	LoadDlg.m_sFileName = filename;

	POSITION FirstPos = GetFirstViewPosition();
	CView* pView = GetNextView(FirstPos);

	LoadDlg.Create(MAKEINTRESOURCE(IDD_LTALOADING), (CWnd*)pView);
	LoadDlg.RedrawWindow();

	uint32 nFileVersion;
	if( m_Region.LoadLTA(filename, GetProject(), nFileVersion) != REGIONLOAD_OK )
		return false;

	m_Region.GetPrefabMgr()->SetRootPath(dfm_GetBaseDir(GetFileMgr()));
	m_Region.GetPrefabMgr()->BindAllRefs(m_Region.GetRootNode());

	bool bModified;
	m_Region.PostLoadUpdateVersion(nFileVersion, bModified);

	if(bModified)
		SetModifiedFlag(TRUE);


	ASSERT(!m_Region.CheckNodes());
	
	//if we are allowed to sync up properties, go ahead and do so
	if(bAllowPropSync)
		SynchronizePropertyLists(&m_Region, bForceUpdateObjects);

	//initialize all of our selection data
	NotifySelectionChange();

	LoadDlg.DestroyWindow();

	return true;
}


void CRegionDoc::Modify(CPreAction *pAction, bool bDeleteAction)
{
	if(!IsModified())
	{
		SetModifiedFlag( TRUE );
		SetTitle(true);
	}

	if(pAction)
	{
		m_UndoMgr.PreAction(pAction);

		if(bDeleteAction)
			delete pAction;
	}
}


void CRegionDoc::Modify(PreActionList *pActionList, bool bDeleteList)
{
	if(!pActionList || pActionList->size() == 0)
		return;

	if(!IsModified())
	{
		SetModifiedFlag( TRUE );
		SetTitle(true);
	}

	m_UndoMgr.PreActions(pActionList, bDeleteList);
}


void CRegionDoc::SetupUndoForSelections(bool bOnlyOfType, int type)
{
	PreActionList actionList;
	DWORD i;

	for(i=0; i < m_Region.m_Selections; i++)
	{
		if(bOnlyOfType && m_Region.m_Selections[i]->GetType() == type)
		{
			actionList.push_back(new CPreAction(ACTION_MODIFYNODE, m_Region.m_Selections[i]));
		}
		else
		{
			actionList.push_back(new CPreAction(ACTION_MODIFYNODE, m_Region.m_Selections[i]));
		}
	}

	Modify(&actionList, TRUE);
}


void CRegionDoc::RedrawAllViews( DWORD extraHint )
{
	if(extraHint)
	{
		UpdateAllViews( NULL, extraHint );
	}
	else
	{
		UpdateAllViews( NULL, REGIONVIEWUPDATE_REDRAW );
	}
}

//invalidates all perspective views of this document causing them to
//be redrawn. This should be done for texture operations, and other
//things which will not be reflected in wireframe modes
void CRegionDoc::RedrawPerspectiveViews(DWORD extraHint)
{
	POSITION Pos = GetFirstViewPosition();

	//run through all views of this document
	CView* pView;
	while(pView = GetNextView(Pos))
	{
		CRegionView* pRegionView = (CRegionView*)pView;

		//see if this is a perspective view
		if(pRegionView->GetViewMode() == VM_PERSPECTIVE)
		{
			//it is, so trigger the update
			pRegionView->OnUpdate(NULL, (extraHint) ? extraHint : REGIONVIEWUPDATE_REDRAW, NULL);
		}
	}
}


//gets the bounding box of a box with the specified dimensions after it is rotated
void GetRotatedBox(const LTMatrix& mTransform, const LTVector& vDims, LTVector& vMin, LTVector& vMax)
{
	LTVector vRight, vUp, vForward;
	mTransform.GetBasisVectors(&vRight, &vUp, &vForward);

	vRight		*= vDims.x;
	vUp			*= vDims.y;
	vForward	*= vDims.z;

	vMax.x = fabsf(vRight.x) + fabsf(vUp.x) + fabsf(vForward.x);
	vMax.y = fabsf(vRight.y) + fabsf(vUp.y) + fabsf(vForward.y);
	vMax.z = fabsf(vRight.z) + fabsf(vUp.z) + fabsf(vForward.z);

	vMin = -vMax;
}























//gets the bounding box of a node, and optionally of its children. Returns if there was something
//with a size
bool GetNodeBounds(CWorldNode* pNode, bool bRecurse, LTVector& vMin, LTVector& vMax)
{
	if(!pNode)
		return false;

	bool bValid = true;

	if(pNode->GetType() == Node_Brush)
	{
		CEditBrush* pBrush = pNode->AsBrush();

		if(pBrush->m_Points.GetSize() == 0)
		{
			bValid = false;
		}
		else
		{
			vMin = pBrush->m_Points[0];
			vMax = pBrush->m_Points[0];

			for(uint32 nCurrPt = 1; nCurrPt < pBrush->m_Points.GetSize(); nCurrPt++)
			{
				LTVector vPt = pBrush->m_Points[nCurrPt];
				vMin.Min(vPt);
				vMax.Max(vPt);
			}
		}
	}
	else if(pNode->GetType() == Node_Object)
	{
		CBaseEditObj* pObject = pNode->AsObject();

		//Sometimes the object can get here without having properly initialized dimensions
		//so if that is the case, it should update its dimensions
		if(pObject->ShouldSearchForDims())
			pObject->InitDims();

		if(pObject->GetNumDims() != 0)
		{
			LTVector vDims = *pObject->GetDim(0);

			for(uint32 nCurrDim = 1; nCurrDim < pObject->GetNumDims(); nCurrDim++)
			{
				LTVector* pDims = pObject->GetDim(nCurrDim);
				vDims.Max(LTVector(fabsf(pDims->x), fabsf(pDims->y), fabsf(pDims->z)));
			}

			LTVector vPos = pObject->GetPos();

			LTMatrix mRotation;
			gr_SetupMatrixEuler(pObject->GetOr(), mRotation.m);
			LTVector vBoxMin, vBoxMax;
			GetRotatedBox(mRotation, vDims, vBoxMin, vBoxMax);
			vMin = vBoxMin + vPos;
			vMax = vBoxMax + vPos;
		}
		else
		{
			LTVector vPos = pObject->GetPos();
			vMin = vPos;
			vMax = vPos;
		}
	}
	else if(pNode->GetType() == Node_PrefabRef)
	{
		CPrefabRef* pPrefab = (CPrefabRef*)pNode;
		LTMatrix mRotation;
		gr_SetupMatrixEuler(pPrefab->GetOr(), mRotation.m);
		LTVector vBoxMin, vBoxMax;
		GetRotatedBox(mRotation, pPrefab->GetPrefabDims(), vBoxMin, vBoxMax);
		LTVector vCenter = pPrefab->GetPos() + mRotation * pPrefab->GetPrefabCenter();
		vBoxMin += vCenter;
		vBoxMax += vCenter;
		vMin = vBoxMin;
		vMax = vBoxMax;
	}
	else
	{
		bValid = false;
	}
	if(bRecurse)
	{
		for(GPOS pos = pNode->m_Children; pos; )
		{
			CWorldNode* pChild = pNode->m_Children.GetNext(pos);
			LTVector vChildMin, vChildMax;
			if(GetNodeBounds(pChild, bRecurse, vChildMin, vChildMax))
			{
				if(bValid)
				{
					vMin.Min(vChildMin);
					vMax.Max(vChildMax);
				}
				else
				{
					vMin	= vChildMin;
					vMax	= vChildMax;
					bValid	= true;
				}
			}
		}
	}
	return bValid;
}
void CRegionDoc::UpdateSelectionBox( LPARAM extraHint )
{
	//used to count up the type of each item selected
	uint32 nNumSelObjects	= 0;
	uint32 nNumSelBrushes	= 0;
	uint32 nNumSelOther		= 0;
	uint32 nNumSelPrefabs	= 0;
	uint32 nNumSelVerts		= 0;
	uint32 nNumSelPolys		= 0;
	m_SelectionMin.Init( (CReal)MAX_CREAL, (CReal)MAX_CREAL, (CReal)MAX_CREAL );
	m_SelectionMax.Init( (CReal)-MAX_CREAL, (CReal)-MAX_CREAL, (CReal)-MAX_CREAL );
	for( uint32 i=0; i < m_Region.m_Selections; i++ )
	{
		CWorldNode *pNode = m_Region.m_Selections[i];
		LTVector vMin, vMax;
		if(GetNodeBounds(pNode, false, vMin, vMax))
		{
			m_SelectionMin.Min(vMin);
			m_SelectionMax.Max(vMax);
		}
		if(pNode->GetType() == Node_Brush)
		{
			nNumSelVerts += pNode->AsBrush()->m_Points.GetSize();
			nNumSelPolys += pNode->AsBrush()->m_Polies.GetSize();
			nNumSelBrushes++;
		}
		else if(pNode->GetType() == Node_Object)
		{
			nNumSelObjects++;
		}
		else if(pNode->GetType() == Node_PrefabRef)
		{
			nNumSelPrefabs++;
		}
		else
		{
			nNumSelOther++;
		}
	}
	// Create the string to be put on the status bar
	CString sBoundingText;
	if (m_Region.m_Selections.GetSize() != 0)
	{		
		sBoundingText.Format("(%1.0f, %1.0f, %1.0f)->(%1.0f, %1.0f, %1.0f) = (%1.0f, %1.0f, %1.0f)",
							 m_SelectionMin.x, m_SelectionMin.y, m_SelectionMin.z,
							 m_SelectionMax.x, m_SelectionMax.y, m_SelectionMax.z,
							 m_SelectionMax.x-m_SelectionMin.x,
							 m_SelectionMax.y-m_SelectionMin.y,
							 m_SelectionMax.z-m_SelectionMin.z);
	}
	// Update the status bar text
	CMainFrame *pFrame = (CMainFrame *)AfxGetMainWnd();
	pFrame->UpdateStatusText(ID_INDICATOR_BOUNDING_BOX, sBoundingText);
	//update the selected items pane if anything is selected -JohnO
	if(nNumSelObjects || nNumSelBrushes || nNumSelPrefabs || nNumSelOther)
	{
		//used for building up the string to be displayed
		CString sSelectionText;
		CString sFormatText;
		//start out with the indicator of the pane
		sSelectionText.Format("Sel: ");
		//add any selected objects to the display
		if(nNumSelObjects)
		{
			sFormatText.Format("Obj: %d ", nNumSelObjects);
			sSelectionText += sFormatText;
		}
		//add any brushes to the display
		if(nNumSelBrushes)
		{
			sFormatText.Format("Brsh: %d (V:%d P:%d)", nNumSelBrushes, nNumSelVerts, nNumSelPolys);
			sSelectionText += sFormatText;
		}
		//add any prefabs to the display
		if(nNumSelPrefabs)
		{
			sFormatText.Format("Pfb: %d ", nNumSelPrefabs);
			sSelectionText += sFormatText;
		}
		//containers are not shown, but may be needed later -JohnO
		//print the actual pane
		pFrame->UpdateStatusText(ID_INDICATOR_SELECTION, sSelectionText);
	}
	else
	{
		//no items were selected, so clear out all text from that pane
		pFrame->UpdateStatusText(ID_INDICATOR_SELECTION, "Sel: None");
	}
	RedrawAllViews( extraHint );
}
void CRegionDoc::NotifySelectionChange()
{
	SetupPropertiesDlg(FALSE);
	UpdateSelectionBox();
}
//------------------------------------------------------------------------------------------
// Recursively updates the flag of the objects that can't be selected with the current filter
void CRegionDoc::RecurseUpdateObjectFilter(CWorldNode* pNode)
{
	if(!pNode)
		return;
	switch(pNode->GetType())
	{
	case Node_Object:
	case Node_PrefabRef:
		{
			if(!s_bFilterObjects)
				pNode->ClearFlag(NODEFLAG_FILTERED);
			else
				pNode->SetFlag(NODEFLAG_FILTERED, !GetObjectSelFilterDlg()->CanSelectObject(pNode));
		}
		break;
	}
	GPOS pos = pNode->m_Children;
	while(pos)
	{
		RecurseUpdateObjectFilter(pNode->m_Children.GetNext(pos));
	}
}
// Updates the objects that can be selected with the current filter
void CRegionDoc::UpdateObjectFilter()
{
	CEditRegion* pRegion = GetRegion();
	if(!pRegion)
		return;
	CWaitCursor WaitCursor;
	RecurseUpdateObjectFilter(pRegion->GetRootNode());
}
// Updates the objects that can be selected in all of the open documents
void CRegionDoc::UpdateAllObjectFilters(bool bRedraw)
{
	CDocTemplate* pTemplate = GetApp()->m_pWorldTemplate;
	POSITION Pos = pTemplate->GetFirstDocPosition();
	while(Pos)
	{
		CRegionDoc* pDoc = (CRegionDoc*)pTemplate->GetNextDoc(Pos);
		if(pDoc)
		{
			pDoc->UpdateObjectFilter();
			if(bRedraw)
				pDoc->UpdateAllViews(NULL, REGIONVIEWUPDATE_REDRAW);
		}
	}
}
BEGIN_MESSAGE_MAP(CRegionDoc, CDocument)
	//{{AFX_MSG_MAP(CRegionDoc)
		ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
		ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
		ON_UPDATE_COMMAND_UI(ID_EDIT_CUT, OnUpdateEditCut)
		ON_COMMAND(ID_EDIT_CUT, OnEditCut)
		ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
		ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
		ON_UPDATE_COMMAND_UI(ID_EDIT_STAMP, OnUpdateEditStamp)
		ON_COMMAND(ID_EDIT_STAMP, OnEditStamp)
	ON_COMMAND(ID_EDIT_PASTE_ALTERNATE, OnEditPasteAlternate)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE_ALTERNATE, OnUpdateEditPasteAlternate)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
/////////////////////////////////////////////////////////////////////////////
// CRegionDoc diagnostics
#ifdef _DEBUG
void CRegionDoc::AssertValid() const
{
	CDocument::AssertValid();
}
void CRegionDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG
/////////////////////////////////////////////////////////////////////////////
// CRegionDoc serialization
void CRegionDoc::Serialize(CArchive& ar)
{
	if (ar.IsStoring())
	{
		// TODO: add storing code here
	}
	else
	{
		// TODO: add loading code here
	}
}
/////////////////////////////////////////////////////////////////////////////
// CRegionDoc commands
BOOL CRegionDoc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;
	return TRUE;
}
BOOL CRegionDoc::OnSaveDocument(LPCTSTR lpszPathName) 
{
	//we want to make sure that the focus is moved out from any of the controls
	//in the properties page so that they can be updated and appropriately saved
	bool bSetViewFocus = true;
	//run through all the views and see if any have the focus
	POSITION posView = GetFirstViewPosition();
	CRegionView *pFirst = (CRegionView*)GetNextView(posView);
	CRegionView *pView = pFirst;
	while(pView)
	{
		if(GetFocus() == pView->m_hWnd)
		{
			bSetViewFocus = false;
			break;
		}
		pView = (CRegionView*)GetNextView(posView);
	}
	//if there are any views, and none of the views had focus, we want to set the focus
	//to the first view
	if(bSetViewFocus && pFirst)
	{
		pFirst->SetFocus();
	}
	//! if( !SaveRegion(TRUE))
	if( !SaveLTA(TRUE))
		return FALSE;
	SetModifiedFlag( FALSE );
	SetTitle(false);
	return 1;
	// This was overwriting the file SaveRegion() saved!
	//return CDocument::OnSaveDocument(lpszPathName);
}
//this will setup the documents backup file name information as well as
//open up the specified LTA and load it into the region. This is essentially
//the internals to OnOpenDocument, but are broken out to allow forcing 
//synchronization without breaking the overriding of OnOpenDocument
//from CDocument
bool CRegionDoc::InitDocument(LPCTSTR lpszPathName, bool bForceSync, bool bAllowPropSync)
{
	char	pathName[_MAX_PATH], fileName[_MAX_PATH];
	char	worldName[_MAX_PATH], extension[_MAX_PATH];
	char	ext[_MAX_PATH];
	CHelpers::ExtractPathAndFileName( lpszPathName, pathName, fileName );
	CHelpers::ExtractFileNameAndExtension( fileName, worldName, extension );
	m_WorldName = worldName;
	m_FileName = lpszPathName;
	UpdateBackupName(lpszPathName);
	_splitpath( lpszPathName,NULL, NULL, NULL, ext );
	//set the modified flag to be false at first
	SetModifiedFlag( FALSE );
	// Set the new region doc so GetActiveRegion() won't return the old one..
	GetProjectBar()->m_pNewRegionDoc = this;
	if( !LoadLTAIntoRegion(lpszPathName, bForceSync, bAllowPropSync) )
	{
		CString str;
		str.FormatMessage( IDS_ERROR_OPENING_WORLD, worldName );
		AppMessageBox( str, MB_OK );
		GetProjectBar()->m_pNewRegionDoc = NULL;
		return false;
	}		
	// Update all the properties in the new LTA...
	CEditRegion	*pRegion = GetRegion();
	if( !pRegion ) return false;
	// First update only the variable declerations...
	pRegion->UpdateAllObjectProperties( "VVarDecsOnly; ClearVars;" );
	// Now update our commands to add any dynamic objects...
	pRegion->UpdateAllObjectProperties( "ClearDynaObjs; IMsgErs; IVarCmds;" );
	// Then update everything but the variable declerations...
	pRegion->UpdateAllObjectProperties( "IVarDecs; IAddDynaObj;" );
	GetProjectBar()->m_pNewRegionDoc = NULL;
	return true;
}
BOOL CRegionDoc::OnOpenDocument(LPCTSTR lpszPathName) 
{
	if(!InitDocument(lpszPathName, false, true))
	{
		return FALSE;
	}
	return TRUE;
}
void CRegionDoc::OnCloseDocument() 
{
	// Make sure the properties dialog isn't sitting on an invalid object.
	for( DWORD i=0; i < m_Region.m_Objects; i++ )
		GetPropertiesDlg()->TermIf( &m_Region.m_Objects[i]->m_PropList );
	if( this == GetNodeView( )->GetDoc( ))
		GetNodeView( )->Term( );
	CDocument::OnCloseDocument();
}
void CRegionDoc::OnUpdateEditCopy( CCmdUI *pCmdUI )
{
	pCmdUI->Enable( m_Region.m_Selections.GetSize( ) != 0 );
}
void CRegionDoc::OnEditCopy()
{
	(( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->Copy( GetRegion() );
}
void CRegionDoc::OnUpdateEditCut( CCmdUI *pCmdUI )
{
	pCmdUI->Enable( m_Region.m_Selections.GetSize( ) != 0 );
}
void CRegionDoc::OnEditCut()
{
	// copy the brushes
	(( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->Copy( GetRegion() );
	// then delete them
	POSITION pos = GetFirstViewPosition();
	CRegionView* Ctest = (CRegionView*)GetNextView(pos);
	Ctest->OnDelete(NULL);
}
void CRegionDoc::OnUpdateEditPaste( CCmdUI *pCmdUI )
{
	pCmdUI->Enable((( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->IsFull( ));
}
void CRegionDoc::OnEditPaste()
{
	PreActionList actionList;
	(( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->Paste( GetRegion(), actionList, TRUE );
	// Setup the undo for the new nodes it added.
	Modify(&actionList, TRUE);
	NotifySelectionChange();
}
void CRegionDoc::OnUpdateEditStamp( CCmdUI *pCmdUI )
{
	pCmdUI->Enable( m_Region.m_Selections.GetSize( ) != 0 );
}
void CRegionDoc::OnEditStamp()
{
	PreActionList actionList;
	(( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->Copy( GetRegion() );
	(( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->Paste(GetRegion(), actionList, TRUE);
	Modify(&actionList, TRUE);
	NotifySelectionChange();
}
static bool RecurseAndSynchronize(CRegionDoc *pDoc, CEditRegion *pRegion, CWorldNode *pNode)
{
	for(GPOS pos=pNode->m_Children; pos; )
	{
		CWorldNode *pChild = pNode->m_Children.GetNext(pos);
		if(!RecurseAndSynchronize(pDoc, pRegion, pChild))
			return false;
	}
	// If the class exists, sync stuff up.
	ClassDef *pClass = GetProject()->FindClassDef(pNode->GetClassName());
	if(!pClass)
		return true;
	CMoArray<PropDef*> *pPropList = GetProject()->GetClassDefProps(pClass);
	if(!pPropList)
		return true;
	CPropList *pList = &pNode->m_PropList;
	// Bring the properties into the order of the class
	for(uint32 nCurrProp=0; nCurrProp < pPropList->GetSize(); nCurrProp++)
	{
		PropDef *pVar = pPropList->Get(nCurrProp);
		// Find the property, all before this one are already in place
		bool bFound = false;

		for(uint32 nFound=nCurrProp; nFound < pList->m_Props.GetSize(); nFound++)
		{
			CBaseProp *pProp = pList->m_Props[nFound];

			if((pProp->GetType() == pVar->m_PropType) && (stricmp(pProp->m_Name, pVar->m_PropName) == 0))
			{
				pList->m_Props[nFound]		= pList->m_Props[nCurrProp];
				pList->m_Props[nCurrProp]	= pProp;
				// Make sure the propflags jive...
				if(pProp->m_PropFlags != pVar->m_PropFlags)
				{
					AddDebugMessage("Unknown prop flags: %s", pProp->m_Name);
					// Make sure they want to synchronize things.
					if( !pDoc->m_bCanSynchronize && !pDoc->CheckSynchronize() )
						return false;
					pProp->m_PropFlags = pVar->m_PropFlags;
				}
				// If it's a static list, make sure the value matches something in the list
				if(!pDoc->m_bForceSynchronize && pVar->m_pDEditInternal && (pVar->m_PropType == LT_PT_STRING) && (pVar->m_PropFlags & PF_STATICLIST))
				{
					DEditInternal* pDEditInternal = pVar->m_pDEditInternal;
					const char* pszString = ((CStringProp*)pProp)->m_String;
					bool bMatch = false;
					for(uint32 nCurrString = 0; nCurrString < pDEditInternal->m_cStrings; nCurrString++)
					{
						if(stricmp(pszString, pDEditInternal->m_aszStrings[nCurrString]) == 0)
						{
							bMatch = true;
							break;
						}
					}
					if(!bMatch)
					{
						CString sMsg;
						sMsg += "WorldEdit has detected that an object has a string property that does not appear in the list of possible values. This";
						sMsg += " can be caused by out of date resources, or by resources that have been removed. Please check that you have the latest resources";
						sMsg += " and if the problem does not go away, run the level error detector to find the objects with out of date strings";
						AppMessageBox(sMsg, MB_ICONEXCLAMATION);
						// Only tell them once
						pDoc->m_bForceSynchronize = true;
					}
				}

				bFound = true;
				break;
			}
		}
		if(!bFound)
		{
			// Make sure they want to synchronize things.
			if( !pDoc->m_bCanSynchronize && !pDoc->CheckSynchronize() )
				return false;
			CBaseProp *pNewProp = CreatePropFromCode(pVar->m_PropType, pVar->m_PropName);
			if(!pNewProp)
				return false;
			SetupNewProp(pNewProp, pVar);
			// Convert the value if the type of the property changed
			if(pNewProp->m_Type == LT_PT_COMMAND)
			{
				CBaseProp *pOldProp = pList->GetProp(pNewProp->m_Name, FALSE);
				if(pOldProp && (pOldProp->m_Type == LT_PT_STRING))
					((CCommandProp*)pNewProp)->SetString(((CStringProp*)pOldProp)->m_String);
			}
			else if(pNewProp->m_Type == LT_PT_STRINGID)
			{
				CBaseProp *pOldProp = pList->GetProp(pNewProp->m_Name, FALSE);
				if(pOldProp && (pOldProp->m_Type == LT_PT_LONGINT))
				{
					char szValue[32];
					itoa((int)((CRealProp*)pOldProp)->m_Value, szValue, 10);
					((CStringIDProp*)pNewProp)->SetString(szValue);
				}
			}
			pDoc->SetModifiedFlag();
			pList->m_Props.Insert(nCurrProp, pNewProp);
		}
	}
	// Remove variables that don't exist anymore.
	if(pList->m_Props.GetSize() > pPropList->GetSize())
	{
		// Make sure they want to synchronize things.
		if( !pDoc->m_bCanSynchronize && !pDoc->CheckSynchronize() )
			return false;
		for(uint32 nCurrProp = pPropList->GetSize(); nCurrProp < pList->m_Props.GetSize(); nCurrProp++)
		{
			CBaseProp *pProp = pList->m_Props[nCurrProp];
			AddDebugMessage("Unknown prop name: %s", pProp->m_Name);
			delete pProp;
			pList->m_Props[nCurrProp] = NULL;
		}
		pList->m_Props.NiceSetSize(pPropList->GetSize());
	}
	return true;
}
void CRegionDoc::SynchronizePropertyLists( CEditRegion *pRegion, bool bForceSync )
{
	//see if we need to force the updating of objects
	if(bForceSync)
	{
		//by setting this, it makes the synchronization essentially think that it has already
		//asked the user if they want to update objects and they said yes, which will in turn
		//force synchronization without user input
		m_bCanSynchronize	= true;
		m_bForceSynchronize	= true;
	}
	else
	{
		m_bForceSynchronize	= false;
	}
	RecurseAndSynchronize(this, pRegion, pRegion->GetRootNode());
	m_bForceSynchronize	= false;
	m_bCanSynchronize	= false;
}
bool CRegionDoc::CheckSynchronize()
{
	if( AppMessageBox(IDS_OUTOFDATEOBJECTS, MB_YESNO) == IDYES )
	{
		m_bCanSynchronize = TRUE;
		SetModifiedFlag(TRUE);
	}
	else
	{
		m_bCanSynchronize = FALSE;
	}
	return m_bCanSynchronize;
}
// Adds an object to the document
CBaseEditObj *CRegionDoc::AddObject(const char *pClassName, CVector vPos)
{
	CBaseEditObj *pObj = new CBaseEditObj;
	if(SetupWorldNode(pClassName, pObj, &m_Region))
	{
		// Get the region
		CEditRegion *pRegion=GetRegion();
		if (!pRegion)
		{
			return NULL;
		}
		// Add the object to the region
		pRegion->AddObject(pObj);
		pRegion->AddNodeToRoot( pObj->AsNode() );
		Modify(new CPreAction(ACTION_ADDEDNODE, pObj), TRUE);
		// Set the objects position
		pObj->SetPos(vPos);
		// Add the object to the node view		
		GetNodeView( )->AddNode( pObj->AsNode() );
		// Return the object
		return pObj;
	}
	else
	{
		delete pObj;
		return NULL;
	}
}
// Binds an object
void CRegionDoc::BindNode(CWorldNode *pChild, CWorldNode *pParent, PreActionList *pActionList)
{
	CEditRegion *pRegion = GetRegion();
	if (pActionList)
		pActionList->push_back(new CPreAction(ACTION_MODIFYNODE, pChild));
	else
		GetNodeView( )->GetDoc( )->Modify(new CPreAction(ACTION_MODIFYNODE, pChild), TRUE );
	pRegion->AttachNode( pChild, pParent );
}
// Binds an object to the selected nodes
// Selects a node and updates the views
void CRegionDoc::SelectNode(CWorldNode *pNode, bool bClearSelections)
{
	CEditRegion *pRegion = GetRegion();
	if (!pRegion)
	{
		return;
	}
	if (bClearSelections)
	{
		pRegion->ClearSelections( );
	}
	pRegion->SelectNode(pNode);
	NotifySelectionChange( );
	RedrawAllViews( );
}
/************************************************************************/
// Moves the selected nodes to the indicated parent node.
// This sets up the undo information as well.
void CRegionDoc::MoveSelectedNodes(CWorldNode *pParentNode)
{	
	// Get the region
	CEditRegion *pRegion=GetRegion();
	if (!pRegion)
	{
		return;
	}	
	// Get the selected nodes
	CMoArray<CWorldNode*> selectedNodes;
	selectedNodes.CopyArray(pRegion->m_Selections);
	CWorldNode::FindParentNodes(selectedNodes);
	// Setup the undo information
	PreActionList actionList;	
	int i;
	for(i=0; i < selectedNodes.GetSize(); i++)
	{
		// Ignore a selected node if it is also the parent node or is a parent to the parent node
		if ((selectedNodes[i] == pParentNode) || (selectedNodes[i]->FindNodeInChildren(pParentNode)))
		{
			continue;
		}
		actionList.push_back(new CPreAction(ACTION_MODIFYNODE, selectedNodes[i]));
	}
	Modify(&actionList, TRUE);
	// Attach the topmost nodes to the parent, children will follow...
	for( i = 0; i < selectedNodes.GetSize( ); i++ )
	{
		// Ignore a selected node if it is also the parent node or is a parent to the parent node
		if ((selectedNodes[i] == pParentNode) || (selectedNodes[i]->FindNodeInChildren(pParentNode)))
		{
			if (selectedNodes[i]->FindNodeInChildren(pParentNode))  
			{
				AppMessageBox("Cannot move a parent node under its own child.\nPlease move the child node and try again.", MB_OK | MB_ICONEXCLAMATION );
			}
			continue;
		}
		CWorldNode *pNode = selectedNodes[i];
		GetRegion()->AttachNode( pNode, pParentNode);
	}
	ASSERT(GetRegion()->CheckNodes() == NULL);
}

/************************************************************************/
// Converts an object from one class to another.  A pointer to the object is then returned.
CBaseEditObj *CRegionDoc::ConvertObjectClass(CBaseEditObj *pOldObject, const char *lpszClassName)
{
	// Create the new object at the coordinates of the one being converted
	CBaseEditObj *pNewNode=AddObject(lpszClassName, pOldObject->GetPos());

	// Attach the node to the parent
	BindNode(pNewNode, pOldObject->GetParent());

	// Move the child attachments over to the new node
	GPOS gPos;
	for (gPos=pOldObject->m_Children; gPos; )
	{
		BindNode(pOldObject->m_Children.GetNext(gPos), pNewNode);
	}

	// Get the property lists for both the new and the old object
	CPropList *pNewPropList=pNewNode->GetPropertyList();
	CPropList *pOldPropList=pOldObject->GetPropertyList();

	ASSERT(pNewPropList);
	ASSERT(pOldPropList);

	// Copy the property values from the old list to the new list
	pNewPropList->CopyMatchingValues(pOldPropList);

	// Copy the flags
	pNewNode->SetFlags(pOldObject->GetFlags());

	// Clear the selection flag if it is set
	if (pNewNode->IsFlagSet(NODEFLAG_SELECTED))
	{
		GetRegion()->UnselectNode(pNewNode);
	}

	// Clear the frozen flag if it is set
	if( pNewNode->IsFlagSet( NODEFLAG_FROZEN ) )
	{
		pNewNode->ClearFlag( NODEFLAG_FROZEN );
	}
		
	// Update the label in the node view
	GetNodeView()->UpdateTreeItemLabel(pNewNode);

	return pNewNode;
}

void CRegionDoc::OnEditPasteAlternate() 
{
	PreActionList actionList;

	(( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->Paste( GetRegion(), actionList, FALSE);

	// Setup the undo for the new nodes it added.
	Modify(&actionList, TRUE);
	NotifySelectionChange();		
}

void CRegionDoc::OnUpdateEditPasteAlternate(CCmdUI* pCmdUI) 
{
	pCmdUI->Enable((( CMainFrame * )AfxGetMainWnd( ))->GetClipboard( )->IsFull( ));
}

// Clone the selected objects and select the new version
void CRegionDoc::Clone()
{
	// Note : This is lame that it goes through the clipboard, but that was the easy way to implement it..
	OnEditCopy();
	OnEditPasteAlternate();
}

// Select the brushes which are using a given texture
void CRegionDoc::SelectBrushesByTexture(const char *pFilename)
{
	// Get our region
	CEditRegion *pRegion = GetRegion();
	if (!pRegion)
		return;

	// Get the geometry mode state
	POSITION firstPos = GetFirstViewPosition();
	CRegionView *pFirstView = (CRegionView*)GetNextView(firstPos);
	bool bInGeometryMode = (pFirstView && (pFirstView->GetEditMode() == GEOMETRY_EDITMODE));

	// This might take a sec..
	BeginWaitCursor();

	// For each brush..
	for(TEditBrushList::iterator it = pRegion->m_Brushes.begin(); it != pRegion->m_Brushes.end(); ++it)
	{
		CEditBrush *pBrush = *it;

		// For each polygon...
		for (uint32 nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
		{
			// Select this brush if it's got the right texture on it
			CEditPoly *pPoly = pBrush->m_Polies[nPolyLoop];
			if (pPoly->GetMaterial() && (stricmp(pPoly->GetMaterial(), pFilename) == 0))
			{
				// Select the brush
				pRegion->SelectNode(pBrush);

				// We don't need to look further if we aren't in geometry mode
				if (!bInGeometryMode)
					break;

				// Tag the poly if we're in geometry mode
				TagPoly(CPolyRef(pBrush, nPolyLoop));
			}
		}
	}

	// Redraw stuff..
	NotifySelectionChange( );
	RedrawAllViews( );

	EndWaitCursor();
}
 
//updates the backup name to reflect any changes in the filename or 
//to the autosave options
void CRegionDoc::UpdateBackupName(const char* pszFilename)
{
	char	pathName[_MAX_PATH], fileName[_MAX_PATH];
	char	worldName[_MAX_PATH], extension[_MAX_PATH], backupName[_MAX_PATH];


	CHelpers::ExtractPathAndFileName( pszFilename, pathName, fileName );
	CHelpers::ExtractFileNameAndExtension( fileName, worldName, extension );

	
	//see if autosaving is disabled, if so, set the path to the default temp one
	if(GetApp()->GetOptions().IsAutoSave() == FALSE)
	{
		//SCHLEGZ: get the temporary path
		GetTempPath(sizeof(pathName),pathName);

		//create the temporary filename
		fileName[3] = '\0';
		GetTempFileName(pathName, fileName,0, backupName);
		m_BackupName = backupName;
	}
	else
	{
		//get the path for the backup directory
		m_BackupName = GetApp()->GetOptions().GetAutoSavePath();

		//ensure that it ends with a trailing slash
		if(	(!m_BackupName.IsEmpty()) && 
			(m_BackupName[m_BackupName.GetLength() - 1] != '\\'))
		{
			m_BackupName += '\\';
		}

		m_BackupName += worldName;
		m_BackupName += "-Backup.";
		m_BackupName += extension;
	}

}
 

void CRegionDoc::SetTitle(bool bModified)
{
	//this has the filename passed in, so what we need to do is possibly add the
	//path beforehand if the user has that setting enabled, then pass it on down
	CString sTitle;

	COptionsMisc *pOptions = (GetApp()) ? GetApp()->GetOptions().GetMiscOptions() : NULL;

	if(pOptions && pOptions->IsShowFullPathTitle())
	{
		sTitle = m_FileName;
	}
	else
	{
		sTitle = m_WorldName;
	}

	//add the asterisk if needed
	if(bModified)
	{
		sTitle += " *";
	}

#ifdef _DEBUG
	//add an indicator that we are running a debug version
	sTitle += "- DEBUG";
#endif

	CDocument::SetTitle(sTitle);
}
		
void CRegionDoc::SetTitleKeepModified()
{
	//get the title of the document
	CString sTitle = CDocument::GetTitle();

	//see if it has the asterisk on the end
	bool bModified = !(sTitle.IsEmpty()) && (sTitle[sTitle.GetLength() - 1] == '*');

	SetTitle(bModified);
}

void CRegionDoc::TagPoly(const CPolyRef &cPoly)
{
	for (uint32 nCurPoly = 1; nCurPoly < m_TaggedPolies.GetSize(); ++nCurPoly)
	{
		if (m_TaggedPolies[nCurPoly] == cPoly)
			return;
	}

	m_TaggedPolies.Add(cPoly);
}

//called to have all the properties in objects checked in the proper order for reporting
//errors back to the debug window
void CRegionDoc::UpdateAllObjectProperties()
{
	CEditRegion* pRegion = GetRegion();

	if(!pRegion)
		return;

	// First update only the variable declerations...
	
	pRegion->UpdateAllObjectProperties( "VVarDecsOnly; ClearVars;" );

	// Now update our commands to add any dynamic objects...

	pRegion->UpdateAllObjectProperties( "ClearDynaObjs; IMsgErs; IVarCmds;" );

	// Then update everything but the variable declerations and dynamic objects...

	pRegion->UpdateAllObjectProperties( "IVarDecs; IAddDynaObj;" );
}

bool CRegionDoc::ToggleFilterObjects()
{
	s_bFilterObjects = !s_bFilterObjects;
	return s_bFilterObjects;
}
