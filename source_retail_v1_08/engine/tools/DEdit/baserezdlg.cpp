//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
#include "bdefs.h"
#include "baserezdlg.h"
#include "d_filemgr.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "ltstrutils.h"
#include <vector>
IMPLEMENT_DYNAMIC(CBaseRezDlg, CMRCSizeDialogBar);
// The dialogs that show each type of resource
typedef std::vector<CBaseRezDlg*> TBaseRezDlgList;
static TBaseRezDlgList g_WorldDlgs;
static TBaseRezDlgList g_TexAnimDlgs;
static TBaseRezDlgList g_TextureDlgs;
static TBaseRezDlgList g_SoundDlgs;
static TBaseRezDlgList g_ModelDlgs;
static TBaseRezDlgList g_PrefabDlgs;
static TBaseRezDlgList g_MaterialDlgs;
static TBaseRezDlgList g_SpecialEffectDlgs;
BEGIN_MESSAGE_MAP(CBaseRezDlg, CProjectTabControlBar)
	ON_COMMAND(ID_EXPLORE_DIRECTORY, OnExploreDirectory)
	ON_UPDATE_COMMAND_UI(ID_EXPLORE_DIRECTORY, OnUpdateExploreDirectory)
	ON_COMMAND(ID_EXPLORE_FILE, OnExploreFile)
	ON_UPDATE_COMMAND_UI(ID_EXPLORE_FILE, OnUpdateExploreFile)
	ON_COMMAND(ID_SOURCECONTROL_ADD, OnSourceControlAdd)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_ADD, OnUpdateSourceControlAdd)
	ON_COMMAND(ID_SOURCECONTROL_DELETE, OnSourceControlDelete)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_DELETE, OnUpdateSourceControlDelete)
	ON_COMMAND(ID_SOURCECONTROL_EDIT, OnSourceControlEdit)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_EDIT, OnUpdateSourceControlEdit)
	ON_COMMAND(ID_SOURCECONTROL_GETLATEST, OnSourceControlGetLatest)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_GETLATEST, OnUpdateSourceControlGetLatest)
	ON_COMMAND(ID_SOURCECONTROL_HISTORY, OnSourceControlHistory)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_HISTORY, OnUpdateSourceControlHistory)
	ON_COMMAND(ID_SOURCECONTROL_SUBMIT, OnSourceControlSubmit)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_SUBMIT, OnUpdateSourceControlSubmit)
	ON_COMMAND(ID_SOURCECONTROL_REVERT, OnSourceControlRevert)
	ON_UPDATE_COMMAND_UI(ID_SOURCECONTROL_REVERT, OnUpdateSourceControlRevert)
END_MESSAGE_MAP()
// Keeps the source control icons up to date
static void SourceControlCallback(uint32 nEvent, const char* pszFile, void* pUser)
{
	CBaseRezDlg* pDlg = (CBaseRezDlg*)pUser;
	if(!pDlg)
		return;
	switch(nEvent)
	{
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
		if(pszFile)
			pDlg->UpdateSourceControlForFile(pszFile);
		break;
	case CSourceControlMgr::EVENT_REFRESH:
		pDlg->UpdateSourceControl();
		break;
	}
}
CBaseRezDlg::CBaseRezDlg()	
{
	m_pTree = NULL;
	m_pList = NULL;
	m_hCurrentItem = NULL;
	m_ResourceType = RESTYPE_PROJECT;
	m_nToolTipItem = -1;
	CSourceControlMgr::GetSingleton().AddCallback(SourceControlCallback, this);
}
CBaseRezDlg::~CBaseRezDlg()
{
	CSourceControlMgr::GetSingleton().RemoveCallback(SourceControlCallback, this);
}
BOOL CBaseRezDlg::OnInitDialogBar()
{
	CProjectTabControlBar::OnInitDialogBar();
	EnableToolTips(TRUE);
	return TRUE;
}
void CBaseRezDlg::InitBaseRezDlg(CString ext, CTreeCtrl *pTree, CListCtrl *pList, resource_type resType)
{
	m_Extension = ext;
	m_pTree = pTree;
	m_pList = pList;
	m_ResourceType = resType;
	if(!m_pTree)
		return;
	switch(m_ResourceType)
	{
	case RESTYPE_WORLD:
		g_WorldDlgs.push_back(this);
		break;
	case RESTYPE_TEXANIM:
		g_TexAnimDlgs.push_back(this);
		break;
	case RESTYPE_TEXTURE:
		g_TextureDlgs.push_back(this);
		break;
	case RESTYPE_SOUND:
		g_SoundDlgs.push_back(this);
		break;
	case RESTYPE_MODEL:
		g_ModelDlgs.push_back(this);
		break;
	case RESTYPE_PREFAB:
		g_PrefabDlgs.push_back(this);
		break;
	case RESTYPE_MATERIAL:
		g_MaterialDlgs.push_back(this);
		break;
	case RESTYPE_SPECIALEFFECT:
		g_SpecialEffectDlgs.push_back(this);
		break;
	default:
		LTERROR("Invalid Resource Type!!");
		break;
	}
}










/************************************************************************/
// Recurses through all directories and adds them to the dialogs
BOOL CBaseRezDlg::RecurseAndAddDirsAll(DDirIdent* pParentIdent)
{
	DFILEMGR pFileMgr=GetFileMgr();
	if (!pFileMgr)
		return FALSE;

	if(!pParentIdent)
		dfm_GetDirIdentifier(pFileMgr, "", &pParentIdent);

	ASSERT(pParentIdent);
	if(!pParentIdent)
		return FALSE;
	CString searchSpec = dfm_BuildName(pParentIdent->m_Filename, "*.*");
	CString dirName;
	CFileIterator iterator;
	while(iterator.Next(searchSpec, TRUE))
	{
		if(iterator.GetAttributes() & FILE_ATTRIBUTE_DIRECTORY)
		{
			dirName = dfm_BuildName(pParentIdent->m_Filename, iterator.GetFilename());
			// Skip everything below directories that are marked to be ignored
			if(CResourceMgr::IsDirType(dirName, RESTYPE_IGNORE))
				continue;
			DDirIdent *pIdent;
			dfm_GetDirIdentifier(GetFileMgr(), dirName, &pIdent);
			if(!pIdent)
				continue;
			uint32 nCurrDlg;
			if(!g_WorldDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_WORLD))
			{
				for(nCurrDlg = 0; nCurrDlg < g_WorldDlgs.size(); nCurrDlg++)
					g_WorldDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_TexAnimDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_TEXANIM))
			{
				for(nCurrDlg = 0; nCurrDlg < g_TexAnimDlgs.size(); nCurrDlg++)
					g_TexAnimDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_TextureDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_TEXTURE))
			{
				for(nCurrDlg = 0; nCurrDlg < g_TextureDlgs.size(); nCurrDlg++)
					g_TextureDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_SoundDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_SOUND))
			{
				for(nCurrDlg = 0; nCurrDlg < g_SoundDlgs.size(); nCurrDlg++)
					g_SoundDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_ModelDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_MODEL))
			{
				for(nCurrDlg = 0; nCurrDlg < g_ModelDlgs.size(); nCurrDlg++)
					g_ModelDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_PrefabDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_PREFAB))
			{
				for(nCurrDlg = 0; nCurrDlg < g_PrefabDlgs.size(); nCurrDlg++)
					g_PrefabDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_MaterialDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_MATERIAL))
			{
				for(nCurrDlg = 0; nCurrDlg < g_MaterialDlgs.size(); nCurrDlg++)
					g_MaterialDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			if(!g_SpecialEffectDlgs.empty() && CResourceMgr::IsDirType(dirName, RESTYPE_SPECIALEFFECT))
			{
				for(nCurrDlg = 0; nCurrDlg < g_SpecialEffectDlgs.size(); nCurrDlg++)
					g_SpecialEffectDlgs[nCurrDlg]->AddDirectory(pIdent);
			}
			RecurseAndAddDirsAll(pIdent);
		}
	}
	return TRUE;
}
/************************************************************************/
// Scans the directories of the project and hands them to the dialogs that show their type
void CBaseRezDlg::AnalyzeDirectoryStructure()
{
	CWaitCursor WaitCursor;
	uint32 nCurrDlg;
	for(nCurrDlg = 0; nCurrDlg < g_WorldDlgs.size(); nCurrDlg++)
		g_WorldDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_TexAnimDlgs.size(); nCurrDlg++)
		g_TexAnimDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_TextureDlgs.size(); nCurrDlg++)
		g_TextureDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_SoundDlgs.size(); nCurrDlg++)
		g_SoundDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_ModelDlgs.size(); nCurrDlg++)
		g_ModelDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_PrefabDlgs.size(); nCurrDlg++)
		g_PrefabDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_MaterialDlgs.size(); nCurrDlg++)
		g_MaterialDlgs[nCurrDlg]->ClearAll();
	for(nCurrDlg = 0; nCurrDlg < g_SpecialEffectDlgs.size(); nCurrDlg++)
		g_SpecialEffectDlgs[nCurrDlg]->ClearAll();
	GetMainFrame()->GetStatusBar()->SetPaneText(0, "Analyzing directory structure...");
	RecurseAndAddDirsAll(NULL);
}
/************************************************************************/
// Adds a directory, and those above it, to the tree
void CBaseRezDlg::AddDirectory(DDirIdent* pIdent)
{
#line 220
	LTASSERT(pIdent, __FUNCTION__);
	if(!pIdent || !m_pTree)
		return;
	DFILEMGR pFileMgr=GetFileMgr();
	if (!pFileMgr)
		return;
	CString sPath(pIdent->m_Filename);
	HTREEITEM hParent = TVI_ROOT;
	CString sCurrPath;
	int nPos = 0;
	CString sToken = sPath.Tokenize("\\/", nPos);
	while(sToken != "")
	{
		if(!sCurrPath.IsEmpty())
			sCurrPath += "\\";
		sCurrPath += sToken;
		// See if this part of the path is in the tree already
		HTREEITEM hItem = m_pTree->GetChildItem(hParent);
		while(hItem)
		{
			CString sItem = m_pTree->GetItemText(hItem);
			if(LTStrIEquals(sItem, sToken))
			{
				hParent = hItem;
				break;
			}
			hItem = m_pTree->GetNextSiblingItem(hItem);
		}
		if(!hItem)
		{
			hParent = m_pTree->InsertItem(sToken, 0, 0, hParent, TVI_SORT);
			if(!hParent)
			{
#line 261
				LTERROR("Unexpected!");
				break;
			}

			DDirIdent* pDirIdent = NULL;
			dfm_GetDirIdentifier(pFileMgr, sCurrPath, &pDirIdent);
			m_pTree->SetItemData(hParent, (DWORD)pDirIdent);
		}

		sToken = sPath.Tokenize("\\/", nPos);
	}
}
#line 281
























BOOL CBaseRezDlg::RecurseAndAddDirs(HTREEITEM hParent)
{
	DDirIdent *pIdent, *pParentIdent;
	CString searchSpec, dirName;
	HTREEITEM hItem;
	CFileIterator iterator;
	BOOL bRet, bIsType, bChildrenIsType;

	DFILEMGR pFileMgr=GetFileMgr();
	if (!pFileMgr)
	{
		return FALSE;
	}

	if(hParent)
	{
		pParentIdent = (DDirIdent*)m_pTree->GetItemData(hParent);
	}
	else
	{
		dfm_GetDirIdentifier(pFileMgr, "", &pParentIdent);
	}

	ASSERT(pParentIdent);
	if(!pParentIdent)
		return FALSE;

	// Add and recurse into all directories that match our resource type.
	bRet = FALSE;
	searchSpec = dfm_BuildName(pParentIdent->m_Filename, "*.*");
	while(iterator.Next(searchSpec, TRUE))
	{
		if(iterator.GetAttributes() & FILE_ATTRIBUTE_DIRECTORY)
		{
			dirName = dfm_BuildName(pParentIdent->m_Filename, iterator.GetFilename());
			
			//if(CResourceMgr::GetDirType(dirName) == m_ResourceType)
			bIsType = CResourceMgr::IsDirType(dirName, m_ResourceType);
			bRet |= bIsType;

			dfm_GetDirIdentifier(GetFileMgr(), dirName, &pIdent);
			if(pIdent)
			{
				hItem = m_pTree->InsertItem(iterator.GetFilename(), 0, 0, hParent, TVI_SORT);
				if(hItem)
				{
					m_pTree->SetItemData(hItem, (DWORD)pIdent);
					bChildrenIsType = RecurseAndAddDirs(hItem);
					bRet |= bChildrenIsType;

					if(!bIsType && !bChildrenIsType)
					{
						m_pTree->DeleteItem(hItem);
					}
				}
			}
		}
	}

	return bRet;
}


void CBaseRezDlg::UpdateDirectories()
{
	DDirIdent *pIdent;

	if(!m_pTree || !m_pList)
		return;

	BeginWaitCursor( );
	ClearAll();

	RecurseAndAddDirs(NULL);

	EndWaitCursor();
}


void CBaseRezDlg::SetListItemText(int nItem, CString &relativeFilename)
{
	CString fullFilename;
	WIN32_FIND_DATA findData;
	HANDLE handle;
	char szTemp[MAX_PATH];
	SYSTEMTIME systime;
	DWORD dwSize;


	fullFilename = dfm_GetFullFilename(GetFileMgr(), relativeFilename);


	// Get the FindData info.
	handle = FindFirstFile(fullFilename, &findData);
	if(handle == INVALID_HANDLE_VALUE)
		return;

	// insert the file size
	dwSize = (findData.nFileSizeHigh * MAXDWORD) + findData.nFileSizeLow;
	if(dwSize < 1024)
	{
		m_pList->SetItemText(nItem, 1, "1KB");
	}
	else
	{
		LTSNPrintF(szTemp, LTARRAYSIZE(szTemp), "%dKB",dwSize/1024);
		m_pList->SetItemText(nItem, 1, szTemp);
	}

	//insert the last modified date
	FileTimeToSystemTime(&findData.ftLastWriteTime, &systime);
	LTSNPrintF(szTemp, LTARRAYSIZE(szTemp), "%d/%d/%d", systime.wMonth, systime.wDay, systime.wYear);
	m_pList->SetItemText(nItem, 2, szTemp);

	FindClose(handle);
}


void CBaseRezDlg::UpdateListItemText(int nItem)
{
	CString sFilename;
	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(pFileIdent)
	{
		sFilename = pFileIdent->m_Filename;
		SetListItemText(nItem, sFilename);
	}
}


int CBaseRezDlg::AddFileToList(CString relativeFilename)
{
	DFileIdent *pFileIdent;
	int nIndex;
	char fileTitle[MAX_PATH];


	CHelpers::ExtractNames(relativeFilename, NULL, NULL, fileTitle, NULL);
	
	dfm_GetFileIdentifier(GetFileMgr(), relativeFilename, &pFileIdent);
	if(!pFileIdent)
	{
		return -1;
	}

	// insert the file name
	nIndex = m_pList->InsertItem(0, fileTitle, 0);
	if(nIndex == -1)
	{
		return -1;
	}

	m_pList->SetItemData(nIndex, (DWORD)pFileIdent);
	SetListItemText(nIndex, relativeFilename);

	// Show the source control status
	CString sFullName = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
	int nStatus = CSourceControlMgr::GetSingleton().GetFileStatus(sFullName);
	m_pList->SetItemState(nIndex, INDEXTOSTATEIMAGEMASK(GetSourceControlImage(nStatus)), LVIS_STATEIMAGEMASK);

	CRect rcIcon;
	m_pList->GetItemRect(nIndex, &rcIcon, LVIR_ICON);
	rcIcon.right = rcIcon.left;
	rcIcon.left -= 10;

	return nIndex;
}

int CBaseRezDlg::FindFileInList( DFileIdent *pFileIdent )
{
	DFileIdent *pIterator;
	int nIndex;

	if(!pFileIdent)
	{
		return -1;
	}

	nIndex = -1;
	while(( nIndex = m_pList->GetNextItem( nIndex, LVNI_ALL )) != -1 )
	{
		pIterator = ( DFileIdent * )m_pList->GetItemData( nIndex );
		if( pIterator == pFileIdent )
			break;
	}

	return nIndex;
}

BOOL CBaseRezDlg::SelectFileInList( DFileIdent *pFileIdent, BOOL bSelect )
{
	int item;

	item = FindFileInList( pFileIdent );
	if( item != -1 )
	{
		LV_ITEM lvItem;
		lvItem.mask = LVIF_STATE;
		lvItem.iItem = item;

		m_pList->GetItem( &lvItem );
		if( bSelect )
			lvItem.state |= LVIF_STATE;
		else
			lvItem.state &= ~LVIF_STATE;
		m_pList->SetItem( item, 0, LVIF_STATE, NULL, 0, lvItem.state, 0, 0 );

		return TRUE;
	}

	return FALSE;
}

#define MAX_EXTENSIONS			16
#define EXTENSION_SEPARATOR		';'

void CBaseRezDlg::PopulateList()
{
	CFileIterator iterator;
	CString searchSpec, relativeFilename;
	HANDLE hFile;
	char fileName[MAX_PATH];
	char ext[32];

	ListView_SetExtendedListViewStyle(m_pList->m_hWnd, LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP | LVS_EX_LABELTIP);

	//build up the list of possible extensions
	CString sExtensions[MAX_EXTENSIONS];
	uint32 nNumExtensions = 0;

	//preserve the original
	CString sOrigExt = m_Extension;
	//split the string apart based upon the separator
	while(!sOrigExt.IsEmpty())
	{
		int32 nSeparatorPos = sOrigExt.Find(EXTENSION_SEPARATOR);
		//sanity check, so if we ever go past the limit, we will know to change the
		//code to reflect it
		if(nNumExtensions >= MAX_EXTENSIONS)
		{
			//too many extensions, increase MAX_EXTENSIONS
			ASSERT(false);
		}

		if(nSeparatorPos >= 0)
		{
			//we hav a separator, break that chunk off
			sExtensions[nNumExtensions] = sOrigExt.Left(nSeparatorPos);
			nNumExtensions++;			
			sOrigExt = sOrigExt.Mid(nSeparatorPos + 1);
		}
		else
		{
			//no more separators, the rest of the string is the extension
			sExtensions[nNumExtensions] = sOrigExt;
			nNumExtensions++;
			sOrigExt = "";
		}
	}

	
	if(!m_pTree || !m_pList)
		return;

	BeginWaitCursor();
	m_pList->DeleteAllItems();
	m_pList->LockWindowUpdate();
	
	searchSpec = dfm_BuildName(m_csCurrentDir, "*.*");
	while(iterator.Next(searchSpec, TRUE))
	{
		if(!(iterator.m_Data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			CHelpers::ExtractFileNameAndExtension(iterator.GetFilename(), fileName, ext);

			//now run through all the possible file extensions
			for(uint32 nCurrExt = 0; nCurrExt < nNumExtensions; nCurrExt++)
			{
				if(stricmp(ext, (LPCTSTR)sExtensions[nCurrExt]) == 0)
				{
					//found a matching extension, add it to the tree
					relativeFilename = dfm_BuildName(m_csCurrentDir, iterator.GetFilename());
					AddFileToList(relativeFilename);
					break;
				}
			}
		}
	}

	RepositionControls(); // Make sure columns in the list view align properly

	m_pList->UnlockWindowUpdate();
	EndWaitCursor();
}
DDirIdent* CBaseRezDlg::GetFirstDirectory()
{
	HTREEITEM hChild;

	if(m_pTree)
	{
		hChild = m_pTree->GetChildItem(NULL);
		if(hChild)
		{
			return (DDirIdent*)m_pTree->GetItemData(hChild);
		}
	}

	return NULL;
}


DDirIdent* CBaseRezDlg::GetSelectedDirectory()
{
	if(m_hCurrentItem && m_pTree)
	{
		return (DDirIdent*)m_pTree->GetItemData(m_hCurrentItem);
	}
	else
	{
		return NULL;
	}
}


void RecurseAndNullItems(CTreeCtrl *pTree, HTREEITEM hRoot)
{
	HTREEITEM hCur;

	if(!hRoot)
		return;

	// Recurse into the children of all the siblings.
	hCur = hRoot;
	do
	{
		pTree->SetItemData(hCur, 0);
		RecurseAndNullItems(pTree, pTree->GetChildItem(hCur));
	} while(hCur = pTree->GetNextSiblingItem(hCur));
}


void CBaseRezDlg::ClearAll()
{
	if(m_pTree && m_pTree->GetSafeHwnd())
	{
		// It nulls out all the item data for each item in the tree here
		// so when they get TVN_SELCHANGED messages, they don't repopulate the lists.
		RecurseAndNullItems(m_pTree, m_pTree->GetRootItem());
		m_pTree->DeleteAllItems();
	}

	if(m_pList)
	{
		m_pList->DeleteAllItems();
	}

	m_hCurrentItem = NULL;
	m_csCurrentDir = "";
}


/************************************************************************/
// This is called when the window is docked
void CBaseRezDlg::OnSizedOrDocked(int cx, int cy, BOOL bFloating, int flags)
{
	CMRCSizeDialogBar::OnSizedOrDocked(cx, cy, bFloating, flags);

	// Reposition the controls
	RepositionControls();
}




/************************************************************************/
// This is called to reposition the controls
void CBaseRezDlg::RepositionControls()
{
	if( ::IsWindow(m_hWnd))
	{
		CRect rect;
		GetClientRect( &rect );

		// Move the tree
		CWnd *pTree=GetDlgItem(IDC_BASEREZ_TREE);
		if (pTree)
		{
			pTree->MoveWindow( 0, 0, rect.Width(), rect.Height()/2 );
		}

		// Move the list
		CWnd *pList=GetDlgItem(IDC_BASEREZ_LIST);
		if (pList)
		{
			pList->MoveWindow( 0, rect.Height()/2, rect.Width(), rect.Height() / 2);
		}	
		
		// Adjust columns in list control
		if (m_pList && m_pList->m_hWnd)
		{
			m_pList->GetClientRect( &rect );
			CHeaderCtrl* pHeader = m_pList->GetHeaderCtrl();
			uint32 tabCount = pHeader->GetItemCount();
			ASSERT(tabCount >= 1);

			for (uint32 i=0; i < tabCount; i++)
				m_pList->SetColumnWidth(i, rect.Width()/tabCount);
		}
	}		
}

/************************************************************************/
// Gets the index of the state image that shows the source control status
int CBaseRezDlg::GetSourceControlImage(int nStatus)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected())
		return 0;
	if(nStatus == CSourceControlMgr::SCSTATUS_UNKNOWN)
		return 3;
	int nImage = 0;
	if(!(nStatus & eStatusFlags_NotManaged))
	{
		if(nStatus & eStatusFlags_Moved)
		{
			if(nStatus & eStatusFlags_CheckedOut)
				nImage = 9;
			else if(nStatus & eStatusFlags_InChangeSet)
				nImage = 10;
		}
		if(!nImage && (nStatus & eStatusFlags_Imported))
		{
			if(nStatus & eStatusFlags_CheckedOut)
				nImage = 9;
			else if(nStatus & eStatusFlags_InChangeSet)
				nImage = 10;
		}
		if(!nImage)
		{
			if(nStatus & eStatusFlags_CheckedOut_ThisUser)
				return (nStatus & eStatusFlags_CheckedOut_Multiple) ? 5 : 2;
			if(nStatus & eStatusFlags_CheckedOut_OtherUser)
				return (nStatus & eStatusFlags_CheckedOut_Multiple) ? 6 : 4;
		}
	}
	if(!nImage)
		nImage = (nStatus & eStatusFlags_CheckedOut) ? 2 : 1;
	return nImage;
}























/************************************************************************/
// Appends the source control commands for the file to the popup menu
bool CBaseRezDlg::AppendSourceControlMenu(CMenu* pPopup, DFileIdent* pFileIdent)
{


	LTASSERT(pPopup, __FUNCTION__);
	LTASSERT(pFileIdent, __FUNCTION__);
	if(!pPopup || !pFileIdent)
		return false;

	if(!CSourceControlMgr::GetSingleton().IsConnected())
		return true;

	// Make sure that the menu fits the current status
	CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
	UpdateSourceControlForFile(sFile);

	uint32 nMenuID = SourceControlMenuForFile(pFileIdent);
	if(!nMenuID)
		return true;

	CMenu Menu;
	if(!Menu.LoadMenu(nMenuID))
		return false;

	CMenu* pSubMenu = Menu.GetSubMenu(0);
	if(!pSubMenu)
		return false;

	MENUITEMINFO ItemInfo;
	for(uint32 nCurrItem = 0; nCurrItem < pSubMenu->GetMenuItemCount(); nCurrItem++)
	{
		memset(&ItemInfo, 0, sizeof(ItemInfo));
		ItemInfo.cbSize = sizeof(ItemInfo);
		ItemInfo.fMask = MIIM_ID | MIIM_TYPE;
		pSubMenu->GetMenuItemInfo(nCurrItem, &ItemInfo, TRUE);

		CString sItem;
		pSubMenu->GetMenuString(nCurrItem, sItem, MF_BYPOSITION);
		pPopup->AppendMenu(ItemInfo.fType, ItemInfo.wID, sItem);
	}

	return true;
}
/************************************************************************/
// Gets the ID of the menu with the source control commands for the file
uint32 CBaseRezDlg::SourceControlMenuForFile(DFileIdent* pFileIdent)
{
	LTASSERT(pFileIdent, __FUNCTION__);
	if(!pFileIdent)
		return 0;

	if(!CSourceControlMgr::GetSingleton().IsConnected())
		return 0;

	CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
	int nStatus = CSourceControlMgr::GetSingleton().GetFileStatus(sFile);

	if(nStatus == CSourceControlMgr::SCSTATUS_UNKNOWN)
		return IDR_SOURCECONTROL_ADD;

	if(nStatus & eStatusFlags_NotManaged)
	{
		if(nStatus & eStatusFlags_CheckedOut)
			return IDR_SOURCECONTROL_CHECKEDOUT;
		return IDR_SOURCECONTROL_CONTROLLED;
	}
	if(nStatus & eStatusFlags_Moved)
	{
		if(nStatus & eStatusFlags_CheckedOut)
			return IDR_SOURCECONTROL_CHECKEDOUT;
		if(nStatus & eStatusFlags_InChangeSet)
			return IDR_SOURCECONTROL_OTHER;
		return IDR_SOURCECONTROL_CONTROLLED;
	}
	if(nStatus & eStatusFlags_Imported)
	{
		if(nStatus & eStatusFlags_CheckedOut)
			return IDR_SOURCECONTROL_CHECKEDOUT;
		if(nStatus & eStatusFlags_InChangeSet)
			return IDR_SOURCECONTROL_OTHER;
		return IDR_SOURCECONTROL_CONTROLLED;
	}
	if(nStatus & eStatusFlags_CheckedOut_ThisUser)
		return IDR_SOURCECONTROL_CHECKEDOUT;
	if(nStatus & eStatusFlags_CheckedOut_OtherUser)
		return IDR_SOURCECONTROL_OUTOFDATE;
	if(nStatus & eStatusFlags_CheckedOut)
		return IDR_SOURCECONTROL_CHECKEDOUT;

	return IDR_SOURCECONTROL_CONTROLLED;
}


void CBaseRezDlg::GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files)
{
	CString sFile(pszFile);
	Files.push_back(sFile);
}

void CBaseRezDlg::OnSourceControlAdd()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::TFileList Files;
			GetSourceControlFiles(sFile, Files);
			CSourceControlMgr::GetSingleton().AddFiles(Files);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlAdd(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_ADD:
		pCmdUI->Enable(TRUE);
		break;
	default:
		pCmdUI->Enable(FALSE);
		break;
	}
}

void CBaseRezDlg::OnSourceControlDelete()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::TFileList Files;
			GetSourceControlFiles(sFile, Files);
			CSourceControlMgr::GetSingleton().DeleteFiles(Files);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlDelete(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_OUTOFDATE:
	case IDR_SOURCECONTROL_ADD:
	case IDR_SOURCECONTROL_CHECKEDOUT:
		pCmdUI->Enable(FALSE);
		break;
	default:
		pCmdUI->Enable(TRUE);
		break;
	}
}

void CBaseRezDlg::OnSourceControlEdit()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::TFileList Files;
			GetSourceControlFiles(sFile, Files);
			CSourceControlMgr::GetSingleton().EditFiles(Files);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlEdit(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_OUTOFDATE:
	case IDR_SOURCECONTROL_ADD:
	case IDR_SOURCECONTROL_CHECKEDOUT:
		pCmdUI->Enable(FALSE);
		break;
	default:
		pCmdUI->Enable(TRUE);
		break;
	}
}

void CBaseRezDlg::OnSourceControlGetLatest()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::TFileList Files;
			GetSourceControlFiles(sFile, Files);
			CSourceControlMgr::GetSingleton().GetLatestFiles(Files);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlGetLatest(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	if(!(CSourceControlMgr::GetSingleton().GetCapabilities() & eSupportFlags_GetLatestVersion))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_ADD:
	case IDR_SOURCECONTROL_OTHER:
		pCmdUI->Enable(FALSE);
		break;
	default:
		pCmdUI->Enable(TRUE);
		break;
	}
}

void CBaseRezDlg::OnSourceControlHistory()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::GetSingleton().ShowHistory(sFile);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlHistory(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	if(!(CSourceControlMgr::GetSingleton().GetCapabilities() & eSupportFlags_HistoryDialog))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_ADD:
	case IDR_SOURCECONTROL_OTHER:
		pCmdUI->Enable(FALSE);
		break;
	default:
		pCmdUI->Enable(TRUE);
		break;
	}
}

void CBaseRezDlg::OnSourceControlSubmit()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::TFileList Files;
			GetSourceControlFiles(sFile, Files);
			CSourceControlMgr::GetSingleton().SubmitFiles(Files);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlSubmit(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_OUTOFDATE:
	case IDR_SOURCECONTROL_ADD:
	case IDR_SOURCECONTROL_CONTROLLED:
		pCmdUI->Enable(FALSE);
		break;
	default:
		pCmdUI->Enable(TRUE);
		break;
	}
}

void CBaseRezDlg::OnSourceControlRevert()
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem != -1)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(pFileIdent)
		{
			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CSourceControlMgr::TFileList Files;
			GetSourceControlFiles(sFile, Files);
			CSourceControlMgr::GetSingleton().RevertFiles(Files);
		}
	}
}

void CBaseRezDlg::OnUpdateSourceControlRevert(CCmdUI* pCmdUI)
{
	if(!CSourceControlMgr::GetSingleton().IsConnected() || !m_pList || (m_pList->GetSelectedCount() != 1))
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	switch(SourceControlMenuForFile(pFileIdent))
	{
	case IDR_SOURCECONTROL_OUTOFDATE:
	case IDR_SOURCECONTROL_ADD:
	case IDR_SOURCECONTROL_CONTROLLED:
		pCmdUI->Enable(FALSE);
		break;
	default:
		pCmdUI->Enable(TRUE);
		break;
	}
}

/************************************************************************/
// Opens the selected directory in the Explorer
void CBaseRezDlg::OnExploreDirectory()
{
	if(!m_pTree || !m_pTree->GetSelectedItem())
		return;

	CString sDirectory = dfm_GetFullFilename(GetFileMgr(), m_csCurrentDir);

	CString sParams = "/n,\"";
	sParams += sDirectory;
	sParams += "\"";

	::ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParams, NULL, SW_SHOWNORMAL);
}

void CBaseRezDlg::OnUpdateExploreDirectory(CCmdUI* pCmdUI)
{
	if(m_pTree && m_pTree->GetSelectedItem())
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}

/************************************************************************/
// Opens the directory of the selected file in the Explorer, and selects the file
void CBaseRezDlg::OnExploreFile()
{
	if(!m_pList)
		return;

	POSITION pos = m_pList->GetFirstSelectedItemPosition();
	if(!pos)
		return;

	int nItem = m_pList->GetNextSelectedItem(pos);
	if(nItem == -1)
		return;

	DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
	if(!pFileIdent)
		return;

	CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);

	CString sParams = "/n,/select,\"";
	sParams += sFile;
	sParams += "\"";

	::ShellExecute(GetSafeHwnd(), NULL, "explorer.exe", sParams, NULL, SW_SHOWNORMAL);
}

void CBaseRezDlg::OnUpdateExploreFile(CCmdUI* pCmdUI)
{
	if(m_pList && (m_pList->GetSelectedCount() > 0))
		pCmdUI->Enable(TRUE);
	else
		pCmdUI->Enable(FALSE);
}























































/************************************************************************/
// Shows the current source control status of the file
void CBaseRezDlg::UpdateSourceControlForFile(const char* szFile)
{
	LTASSERT(szFile, __FUNCTION__);
	if(!szFile || !m_pList)
		return;

	uint32 nNumItems = m_pList->GetItemCount();
	CString sFullName;
	for(uint32 nCurrItem = 0; nCurrItem < nNumItems; nCurrItem++)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nCurrItem);
		if(!pFileIdent)
			continue;

		sFullName = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
		if(LTStrIEquals(sFullName, szFile))
		{
			// The file may be gone
			if(GetFileAttributes(sFullName) == INVALID_FILE_ATTRIBUTES)
				m_pList->DeleteItem(nCurrItem);
			else
			{
				int nStatus = CSourceControlMgr::GetSingleton().GetFileStatus(sFullName);
				m_pList->SetItemState(nCurrItem, INDEXTOSTATEIMAGEMASK(GetSourceControlImage(nStatus)), LVIS_STATEIMAGEMASK);
			}
			break;
		}
	}
}

/************************************************************************/
// Shows the current source control status of all files in the list
void CBaseRezDlg::UpdateSourceControl()
{
	if(!m_pList)
		return;

	int nNumItems = m_pList->GetItemCount();
	CString sFullName;
	for(int nCurrItem = nNumItems - 1; nCurrItem >= 0; nCurrItem--)
	{
		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nCurrItem);
		if(!pFileIdent)
			continue;

		sFullName = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
		if(GetFileAttributes(sFullName) == INVALID_FILE_ATTRIBUTES)
			m_pList->DeleteItem(nCurrItem);
		else
		{
			int nStatus = CSourceControlMgr::GetSingleton().GetFileStatus(sFullName);
			m_pList->SetItemState(nCurrItem, INDEXTOSTATEIMAGEMASK(GetSourceControlImage(nStatus)), LVIS_STATEIMAGEMASK);
		}
	}
}

/************************************************************************/
// Provides tool tips for the source control icons in the list
int CBaseRezDlg::OnToolHitTest(CPoint point, TOOLINFO* pTI) const
{
	if(pTI && m_pList)
	{
		CPoint ptList = point;
		ClientToScreen(&ptList);
		m_pList->ScreenToClient(&ptList);

		UINT nFlags;
		int nItem = m_pList->HitTest(ptList, &nFlags);
		if(nItem == -1)
			return CProjectTabControlBar::OnToolHitTest(point, pTI);

		// The text is still known if the mouse did not leave the item
		if(nItem == m_nToolTipItem)
		{
			pTI->hwnd = m_pList->GetSafeHwnd();
			pTI->uFlags |= TTF_ALWAYSTIP;
			pTI->lpszText = (char*)malloc(LTStrLen(m_sToolTip) + 1);
			LTStrCpy(pTI->lpszText, m_sToolTip, LTStrLen(m_sToolTip) + 1);
			pTI->uId = nItem + 1000;
			return pTI->uId;
		}

		DFileIdent* pFileIdent = (DFileIdent*)m_pList->GetItemData(nItem);
		if(!pFileIdent)
			return CProjectTabControlBar::OnToolHitTest(point, pTI);

		if((nFlags & LVHT_ONITEMSTATEICON) && CSourceControlMgr::GetSingleton().IsConnected())
		{
			pTI->hwnd = m_pList->GetSafeHwnd();
			pTI->uFlags |= TTF_ALWAYSTIP;
			m_pList->GetClientRect(&pTI->rect);

			CString sFile = dfm_GetFullFilename(GetFileMgr(), pFileIdent->m_Filename);
			CString sToolTip;
			CSourceControlMgr::GetSingleton().GetFileToolTip(sToolTip, sFile);

			pTI->lpszText = (char*)malloc(LTStrLen(sToolTip) + 1);
			LTStrCpy(pTI->lpszText, sToolTip, LTStrLen(sToolTip) + 1);
			pTI->uId = nItem + 1000;

			m_nToolTipItem = nItem;
			m_sToolTip = sToolTip;
			return pTI->uId;
		}

		return CProjectTabControlBar::OnToolHitTest(point, pTI);
	}

	return CProjectTabControlBar::OnToolHitTest(point, pTI);
}
