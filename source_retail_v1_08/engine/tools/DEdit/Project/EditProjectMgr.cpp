//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditProjectMgr.cpp
//
//	PURPOSE	  : 
//
//	CREATED	  : December 16 1996
//
//
//------------------------------------------------------------------

// Includes....
#include "bdefs.h"
#include "oldtypes.h"
#include "editprojectmgr.h"
#include "resource.h"
#include "texture.h"
#include "edithelpers.h"
#include "iobjectplugin.h"
#include "deditinternal.h"
#include "igameworldedit.h"
#include "mainfrm.h"
#include "sourcecontrolmgr.h"
#include "deditmaterialinstancemgr.h"
#include "occlusiondlg.h"
#include "objectselfilterdlg.h"






// called by the file manager before deleting a file identifier to clean up user data
static void EPM_GoingAwayFn(DFileIdent *pIdent, void *pUser)
{
	// clean up the user data,
	// depending on what it is
	if(pIdent->m_pUser)
	{
		switch(pIdent->m_UserType)
		{
		case 0:		dib_DestroyDibTexture((CTexture*)pIdent->m_pUser);	break;
		case 1:		CDEditMaterialInstanceMgr::GetSingleton().DestroyMaterialInstance((CDEditMaterialInstance*)pIdent->m_pUser);	break;
		default:	LTERROR("Warning: Found a file identifier with user data but an invalid user type");	break;
		}
	}
}

static char* _CopyStringPointer(const char *pIn)
{
	char *pRet;

	if(pIn)
	{
		pRet = (char*)malloc(strlen(pIn) + 1);
		strcpy(pRet, pIn);
	}
	else
	{
		pRet = (char*)malloc(1);
		pRet[0] = 0;
	}

	return pRet;
}


static void _ExtractClassHeirarchy(ClassDef *pClass, ClassDef **pHeirarchy, uint32 *pnInHeirarchy)
{
	int i;
	uint32 nInHeirarchy;
	ClassDef *pCur;

	
	// Count the number of classes.
	nInHeirarchy = 0;
	pCur = pClass;
	while(pCur)
	{
		++nInHeirarchy;
		pCur = pCur->m_ParentClass;
	}

	*pnInHeirarchy = nInHeirarchy;

	// Now put them in the heirarchy.
	pCur = pClass;
	--nInHeirarchy;
	pCur = pClass;
	while(pCur)
	{
		pHeirarchy[nInHeirarchy] = pCur;
		--nInHeirarchy;
		pCur = pCur->m_ParentClass;
	}
}

CProjectClass::~CProjectClass()
{
	DeleteAndClearArray( m_Children );
}
CEditProjectMgr::CEditProjectMgr()
{
	m_hFileMgr = NULL;
	m_ClassDefs = NULL;
	m_nClassDefs = 0;
	m_hModule = NULL;
}
CEditProjectMgr::~CEditProjectMgr()
{
	Term();	
}
bool CEditProjectMgr::LoadClasses()
{
	DeleteAndClearArray(m_Classes);
	if(!LoadBinaries())
		return false;
	if(!MakeClassTree())
		return false;
	return true;
}
bool CEditProjectMgr::OnOpenProject(const char *pBaseDir, const char *pProjectFile)
{
	Term();
	ASSERT(!m_hFileMgr);

	// Find the directories of the project
	if(!LocateProject(pProjectFile, m_DirInfo, true))
	{
		CString sError;
		sError.Format("Failed to locate the locator file (*.proj00) for the following project.  The project could not be loaded.\n\n%s", pProjectFile);
		AfxGetMainWnd()->MessageBox(sError, "Project Error", MB_OK | MB_ICONERROR);
		Term();
		return false;
	}

	m_BaseProjectDir = m_DirInfo.GetResourceRoot();
	if(m_BaseProjectDir.GetAt(m_BaseProjectDir.GetLength() - 1) == '\\')
		m_BaseProjectDir.Delete(m_BaseProjectDir.GetLength() - 1);

	CDEditMaterialInstanceMgr::GetSingleton().Init(m_BaseProjectDir);

	m_DibMgr.Init( AfxGetInstanceHandle(), GetDesktopWindow() );
	m_hFileMgr = dfm_Open(m_BaseProjectDir);

	// Load all binaries, and make the class tree.
	if(!LoadClasses())
	{
		Term();
		return false;
	}

	//update the filter dialog to reflect the new classes
	GetObjectSelFilterDlg()->UpdateClassListing();

	//update the listing of the occlusion settings
	GetOcclusionDlg()->UpdateListing();

	if(!InitSourceControl())
		return false;

	return true;
}


bool CEditProjectMgr::InitSourceControl()
{
	GetMainFrame()->GetStatusBar()->SetPaneText(0, "Initializing Source Control...");

	while(!CSourceControlMgr::GetSingleton().Init(m_DirInfo, L"WorldEdit", L"Change set created by WorldEdit", NULL, false))
	{
		switch(AfxGetMainWnd()->MessageBox("Failed to initialize source control integration.", "Source Control Integration", MB_ABORTRETRYIGNORE | MB_ICONERROR))
		{
		case IDABORT:
			return false;
		case IDRETRY:
			break;
		case IDIGNORE:
			AfxGetMainWnd()->MessageBox("Failed to recover from critical error.  This project cannot be opened.", "Source Control Integration", MB_OK | MB_ICONERROR);
			return false;
		default:
			return true;
		}
	}

	return true;
}



void CEditProjectMgr::Term()
{
	CSourceControlMgr::GetSingleton().Term();
	CDEditMaterialInstanceMgr::GetSingleton().Term();

	if(m_hFileMgr)
	{
		// EPM_GoingAwayFn is at the top of this file.
		dfm_Close(m_hFileMgr, EPM_GoingAwayFn, this);
		m_hFileMgr = NULL;
	}

	UnloadBinaries();
	m_DibMgr.Term( );

	//update the filter dialog to reflect no classes
	GetObjectSelFilterDlg()->ClearClassListing();
}



























bool CEditProjectMgr::LoadBinaries()
{
	uint32 i, j;
	int status, version, nClasses;
	ClassDef **pClasses, *pInClass, *pOutClass;


	UnloadBinaries();

	// Load the object DLL of the project.
	status = cb_LoadModule(GetProjectDirInfo().GetGameServer(), &m_hModule, &version, "DEditLoadModule", m_BaseProjectDir);

	if(status != CB_NOERROR)
	{
		CString str;

		if(status == CB_CANTFINDMODULE)
		{
			str.FormatMessage(IDS_CANTFINDCLASSMODULE, GetProjectDirInfo().GetGameServer());
		}
		else if(status == CB_NOTCLASSMODULE)
		{
			str.FormatMessage(IDS_INVALIDCLASSMODULE, GetProjectDirInfo().GetGameServer());
		}
		else if(status == CB_VERSIONMISMATCH)
		{
			str.FormatMessage(IDS_INVALIDCLASSMODULEVERSION, SERVEROBJ_VERSION, version);
		}

		AppMessageBox(str, MB_OK | MB_ICONERROR);

		UnloadBinaries();
		return false;
	}
	
	// Get the ClassDefs.
	nClasses = cb_GetNumClassDefs(m_hModule);
	pClasses = cb_GetClassDefs(m_hModule);

	// Copy the class data over.
	m_ClassDefs = (ClassDef*)malloc(sizeof(ClassDef) * nClasses);
	m_nClassDefs = nClasses;

	// Prepare some temporary data for editstring lists
	const DDWORD cMaxStrings = 2048;
	const DDWORD cMaxStringLen = 256;
	char* aszStrings[cMaxStrings];
	{for ( int iString = 0 ; iString < cMaxStrings ; iString++ )
	{
		aszStrings[iString] = new char[cMaxStringLen];
	}}

	// Read in all class definitions
	for(i=0; i < m_nClassDefs; i++)
	{
		pInClass = pClasses[i];
		pOutClass = &m_ClassDefs[i];
		
		memcpy(pOutClass, pInClass, sizeof(ClassDef));

		pOutClass->m_ClassName = _CopyStringPointer(pInClass->m_ClassName);
		pOutClass->m_ClassDesc = _CopyStringPointer(pInClass->m_ClassDesc);

		// {BP 2/11/98}
		// Only allocate if there are some props to deal with...
		if( pInClass->m_nProps )
		{
			pOutClass->m_Props = (PropDef*)malloc(sizeof(PropDef) * pInClass->m_nProps);
			memcpy(pOutClass->m_Props, pInClass->m_Props, sizeof(PropDef) * pInClass->m_nProps);

			for(j=0; j < pInClass->m_nProps; j++)
			{
				PropDef* pPropDef = &pOutClass->m_Props[j];
				pPropDef->m_PropName = _CopyStringPointer(pInClass->m_Props[j].m_PropName);
				pPropDef->m_PropDesc = _CopyStringPointer(pInClass->m_Props[j].m_PropDesc);
				pPropDef->m_DefaultValueString = _CopyStringPointer(pInClass->m_Props[j].m_DefaultValueString);
				
				// {BL 11/06/99}
				// See if this property supports EditStringLists

				ClassDef* pDef = pOutClass;
				while(pDef)
				{
					if(pDef->m_PluginFn && ((pPropDef->m_PropFlags & PF_STATICLIST) || (pPropDef->m_PropFlags & PF_DYNAMICLIST)) )
					{
						IObjectPlugin* pPlugin = pDef->m_PluginFn();
						if( pPlugin )
						{
							DDWORD cStrings = 0;
							if ( LT_OK == pPlugin->PreHook_EditStringList(m_BaseProjectDir, pPropDef->m_PropName,
																		  aszStrings, &cStrings, cMaxStrings, cMaxStringLen) )
							{
								DEditInternal* pDEditInternal = new DEditInternal;
								pPropDef->m_pDEditInternal = pDEditInternal;

								pDEditInternal->m_cStrings = cStrings;

								if( cStrings <= 0 )
 								{
 									pDEditInternal->m_aszStrings = NULL;
 								}
 								else
								{
									pDEditInternal->m_aszStrings = new char*[cStrings];
								
									for ( uint32 iString = 0 ; iString < cStrings ; iString++ )
									{
										pDEditInternal->m_aszStrings[iString] = _CopyStringPointer(aszStrings[iString]);
									}
								}

								delete pPlugin;
								break;
							}

							delete pPlugin;
						}
					}
					
					pDef = pDef->m_ParentClass;
				}
			}
		}
		else
			pOutClass->m_Props = NULL;
	}

	for ( int iString = 0 ; iString < cMaxStrings ; iString++ )
	{
		delete [] aszStrings[iString];
	}

	// Setup the parent info.
	for(i=0; i < m_nClassDefs; i++)
	{
		pInClass = pClasses[i];
		pOutClass = &m_ClassDefs[i];
		if(pInClass->m_ParentClass)
		{
			pOutClass->m_ParentClass = FindClassDef(pInClass->m_ParentClass->m_ClassName);
			ASSERT(pOutClass->m_ParentClass);
		}
		else
		{
			pOutClass->m_ParentClass = NULL;
		}
	}		

	// Let the game code validate its surface records
	PFNGETIGAMEWORLDEDIT pfnGetIGameWorldEdit = (PFNGETIGAMEWORLDEDIT)cb_GetFunctionPointer(m_hModule, "GetIGameWorldEdit");
	if(pfnGetIGameWorldEdit)
	{
		IGameWorldEdit* pGameWorldEdit = pfnGetIGameWorldEdit();
		if(pGameWorldEdit)
		{
			char szError[256];
			if(!pGameWorldEdit->ValidateSurfaceRecords(szError, LTARRAYSIZE(szError)))
			{
				szError[LTARRAYSIZE(szError) - 1] = '\0';

				CString sCaption;
				sCaption.LoadString(IDS_ERR_SURFACE_RECORDS);
				AfxGetMainWnd()->MessageBox(szError, sCaption, MB_OK | MB_ICONERROR);
			}
		}
	}

	return true;
}

void CEditProjectMgr::UnloadBinaries()
{
	uint32 i, j;
	ClassDef *pClass;

	DeleteAndClearArray(m_Classes);

	if(m_ClassDefs)
	{
		for(i=0; i < m_nClassDefs; i++)
		{
			pClass = &m_ClassDefs[i];

			for(j=0; j < pClass->m_nProps; j++)
			{
				free((void*)pClass->m_Props[j].m_PropName);
				free((void*)pClass->m_Props[j].m_PropDesc);
				free((void*)pClass->m_Props[j].m_DefaultValueString);

				// {BL 11/07/99}
				// Deallocate all edit string lists
				DEditInternal* pDEditInternal = pClass->m_Props[j].m_pDEditInternal;
				if ( pDEditInternal && pDEditInternal->m_aszStrings && (pDEditInternal->m_cStrings > 0) )
				{
					for ( int iString = 0 ; iString < pDEditInternal->m_cStrings ; iString++ )
					{
						delete pDEditInternal->m_aszStrings[iString];
						pDEditInternal->m_aszStrings[iString] = NULL;
					}

					delete [] pDEditInternal->m_aszStrings;
					pDEditInternal->m_aszStrings = NULL;
					pDEditInternal->m_cStrings = 0;
				}
				delete pDEditInternal;
			}
		
			free((void*)pClass->m_ClassName);
			free((void*)pClass->m_ClassDesc);

			// {BP 2/11/98}
			// Only deallocate if there were props allocated...
			if( pClass->m_Props )
				free(pClass->m_Props);
		}

		free(m_ClassDefs);
	
		m_ClassDefs = NULL;
		m_nClassDefs = 0;
	}


	// [4/26/00 KLS] make sure we free this bad boy...
	if (m_hModule)
	{
		cb_UnloadModule(m_hModule, "DEditUnloadModule");
		m_hModule = NULL;
	}
}


bool CEditProjectMgr::MakeClassTree()
{
	uint32 i, j;
	uint32 iClass;
	ClassDef *pClass, *pHeir;
	CMoArray<CProjectClass*> *pArray;
	CProjectClass *pFound, *pProjectClass;
	ClassDef *heirarchy[1024];
	uint32 nInHeirarchy;


	if(!m_ClassDefs)
		return false;
	
	
	for(i=0; i < m_nClassDefs; i++)
	{
		pClass = &m_ClassDefs[i];
		pArray = &m_Classes;

		_ExtractClassHeirarchy(pClass, heirarchy, &nInHeirarchy);
		for(j=0; j < nInHeirarchy; j++)
		{
			pHeir = heirarchy[j];
		
			if( !(pFound = FindClassInArray(pHeir, pArray)) )
			{
				pFound = new CProjectClass;
				
				pFound->m_pClass = pHeir;
				pFound->m_pClass->DEditSetClassHook(pFound);

				pArray->Append(pFound);
			}

			pArray = &pFound->m_Children;
		}
	}

	for(iClass=0; iClass < m_Classes; iClass++)
	{
		pProjectClass = m_Classes[iClass];

		RecurseAndBuildClassDefPropList(pProjectClass);
	}

	return true;
}


CProjectClass* CEditProjectMgr::FindClassInArray(ClassDef *pClass, CMoArray<CProjectClass*> *pArray)
{
	for( uint32 i=0; i < pArray->GetSize(); i++ )
		if(pArray->Get(i)->m_pClass == pClass)
			return pArray->Get(i);

	return NULL;
}


void CEditProjectMgr::LoadProjectFile( ILTInStream &file )
{
	uint32		extra=0;


	if( file.GetLen() == 0 )
	{
	}
	else
	{
		file >> extra >> extra >> extra >> extra;
	}
}


void CEditProjectMgr::SaveProjectFile( ILTOutStream &file )
{
	uint32		extra=0;

	file << extra << extra << extra << extra;
}


ClassDef* CEditProjectMgr::FindClassDef(const char *pName)
{
	uint32 i;

	for(i=0; i < m_nClassDefs; i++)
	{
		if(LTStrEquals(m_ClassDefs[i].m_ClassName, pName))
		{
			return &m_ClassDefs[i];
		}
	}

	return NULL;
}


PropDef* CEditProjectMgr::FindPropInList(CMoArray<PropDef*> &propList, const char *pPropName, uint32 *pIndex)
{
	uint32 i;

	for(i=0; i < propList.GetSize(); i++)
	{
		if(LTStrEquals(propList[i]->m_PropName, pPropName))
		{
			if(pIndex)
				*pIndex = i;

			return propList[i];
		}
	}

	return NULL;
}


void CEditProjectMgr::RecurseAndBuildClassDefPropList(
	CProjectClass *pProjectClass)
{
	uint32 i;

	BuildClassDefPropList(
		pProjectClass->m_pClass,
		pProjectClass->m_Props);

	for(i=0; i < pProjectClass->m_Children; i++)
	{
		RecurseAndBuildClassDefPropList(pProjectClass->m_Children[i]);
	}
}


void CEditProjectMgr::BuildClassDefPropList(
	ClassDef *pClass, 
	CMoArray<PropDef*> &propList)
{
	int i, chainLen;
	uint32 j, propIndex, curPropIndex;
	ClassDef *pCurClass;
	CMoArray<ClassDef*> classChain;
	PropDef *pProp, *pAlreadyThere;
	CMoArray<PropDef*> unhiddenProps, hiddenProps;


	propList.Term();
	propList.SetCacheSize(128);
	hiddenProps.SetCacheSize(128);
	unhiddenProps.SetCacheSize(128);


	// Unwind the chain.
	chainLen = 0;
	pCurClass = pClass;
	while(pCurClass)
	{
		pCurClass = pCurClass->m_ParentClass;
		++chainLen;
	}

	classChain.SetSize(chainLen);
	--chainLen;
	pCurClass = pClass;
	while(pCurClass)
	{
		classChain[chainLen] = pCurClass;
		pCurClass = pCurClass->m_ParentClass;
		--chainLen;
	}

	// Now go up the chain and add properties.
	for(i=0; i < classChain; i++)
	{
		pCurClass = classChain[i];

		for(j=0; j < pCurClass->m_nProps; j++)
		{
			pProp = &pCurClass->m_Props[j];

			pAlreadyThere = FindPropInList(propList, pProp->m_PropName, &propIndex);
			if(pAlreadyThere)
			{
				propList.Remove(propIndex);
			}
			
			propList.Append(pProp);
		}
	}

	// Move hidden properties to the end of the list.
	for(i=0; i < propList; i++)
	{
		if((propList[i]->m_PropFlags & PF_HIDDEN) || 
			((propList[i]->m_PropFlags & PF_GROUPMASK) && !(propList[i]->m_PropFlags & PF_GROUPOWNER)))
		{
			hiddenProps.Append(propList[i]);
		}
		else
		{
			unhiddenProps.Append(propList[i]);
		}
	}

	curPropIndex = 0;
	for(i=0; i < unhiddenProps; i++)
		propList[curPropIndex++] = unhiddenProps[i];

	for(i=0; i < hiddenProps; i++)
		propList[curPropIndex++] = hiddenProps[i];
}


CMoArray<PropDef*>* CEditProjectMgr::GetClassDefProps(
	ClassDef *pClass)
{
	CProjectClass *pProjectClass;

	
	if(pProjectClass = pClass->DEditGetClassHook())
	{
		return &pProjectClass->m_Props;
	}
	else
	{
		return NULL;
	}
}


CProjectClass* CEditProjectMgr::FindClassInTree( const char *pName )
{
	return RecurseAndFindClass(m_Classes, pName);
}


CProjectClass* CEditProjectMgr::RecurseAndFindClass( CMoArray<CProjectClass*> &classes, const char *pName )
{
	uint32				i;
	CProjectClass		*pClass;


	for( i=0; i < classes; i++ )
		if(LTStrEquals(classes[i]->m_pClass->m_ClassName, pName))
			return classes[i];

	for( i=0; i < classes; i++ )
	{
		pClass = RecurseAndFindClass( classes[i]->m_Children, pName );
		if( pClass )
			return pClass;
	}
	
	return NULL;
}

/************************************************************************/
// Fills sDestBaseClass in with the base class of sClassName.  FALSE is returned if
// sClassName could not be found.
BOOL CEditProjectMgr::GetBaseClassName(CString sClassName, CString &sDestBaseClass)
{	
	// Find this class
	CProjectClass *pClass=FindClassInTree(sClassName);
	if (!pClass)
	{
		return FALSE;
	}
	// Get the base class name
	ASSERT(pClass->m_pClass);
	ClassDef *pBaseClass=pClass->m_pClass->m_ParentClass;
	if (pBaseClass && pBaseClass->m_ClassName)
	{
		sDestBaseClass=pBaseClass->m_ClassName;
	}
	else
	{
		sDestBaseClass=sClassName;
	}

	return TRUE;
}

