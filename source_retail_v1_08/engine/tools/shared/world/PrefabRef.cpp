//------------------------------------------------------
// PrefabRef.cpp
//
// Prefab reference object implementation
//
// Author: Kevin Francis
// Created: 03/15/2001
// Modification History: 
//		03/15/2001 - First implementation
//
//------------------------------------------------------

#include "bdefs.h"

#include "prefabref.h"
#include "editregion.h"
#include "editobjects.h"
#include "node_ops.h"
#include "geomroutines.h"
#include "lteulerangles.h"
#include "editbrush.h"

#ifdef DIRECTEDITOR_BUILD
#include "edit_actions.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// Some recursive functions I couldn't find anywhere else in DEdit for doing
// heirarchy-type manipulations

struct SInstantiateParams
{
	SInstantiateParams(CEditRegion *pRegion) : 
		m_pRegion(pRegion) 
	{
		m_pName			= NULL;
		m_nNameLen		= 0;
		m_ErrorCallback	= NULL;
		m_bRecursive	= true;

		m_vPos.Init(0, 0, 0);
		m_mTransform.Identity();
	}

	SInstantiateParams(const SInstantiateParams& rhs)
	{
		m_pName = NULL;
		*this = rhs;
	}

	~SInstantiateParams()
	{
		delete [] m_pName;
	}

	//assignment operator
	const SInstantiateParams& operator=(const SInstantiateParams& rhs)
	{
		if (this != &rhs)
		{
			m_pRegion		= rhs.m_pRegion;
			m_mTransform	= rhs.m_mTransform;
			m_vPos			= rhs.m_vPos;
			m_ErrorCallback	= rhs.m_ErrorCallback;
			m_bRecursive	= rhs.m_bRecursive;

			//copy over the name
			m_nNameLen		= rhs.m_nNameLen;

			delete [] m_pName;
			m_pName = NULL;
			
			if(rhs.m_pName)
			{
				m_pName = LTStrDup(rhs.m_pName);
			}

#ifdef DIRECTEDITOR_BUILD
			m_pUndo			= rhs.m_pUndo;
#endif
		}
		return *this;
	}

	//adds a prefab to the stack. This accumulates the transformation and names
	//appropriately
	void PushPrefab(CPrefabRef* pPrefabRef)
	{
		//first off, append the name
		if(m_pName && (strlen(m_pName) != 0))
		{
			//already a name in there, so we need to add a period
			AppendToString(".");
		}
		AppendToString(pPrefabRef->GetName());
		
		//now update the transformation

		//rotate
		LTMatrix mRotation;
		gr_SetupMatrixEuler(pPrefabRef->GetOr(), mRotation.m);

		//translate
		LTMatrix mTranslation;
		mTranslation.Identity();
		mTranslation.SetTranslation(pPrefabRef->GetPos());

		m_mTransform = m_mTransform * mTranslation * mRotation;	
		
		//save the translation
		m_vPos += pPrefabRef->GetPos();
	}

	//appends text onto the name string
	void AppendToString(const char* pszString)
	{
		//figure out the new length
		uint32 nNewLen = strlen(pszString) + m_nNameLen;

		//allocate the new memory
		char* pNewName = new char[nNewLen + 1];
		pNewName[0] = '\0';

		if(pNewName)
		{
			//copy over the old string
			if(m_pName)
				LTStrCpy(pNewName, m_pName, nNewLen + 1);

			//append on the new stirng
			LTStrCat(pNewName, pszString, nNewLen + 1);
		}
		else
		{
			nNewLen = 0;
		}

		//free the old string and set this one up as it
		delete [] m_pName;
		m_pName		= pNewName;
		m_nNameLen	= nNewLen;
	}

	//reports an error to the registered callback function 
	void ReportError(const char* pszString, ...) const
	{
		if(m_ErrorCallback)
		{
			char pszBuffer[1024];
			va_list marker;
			va_start(marker, pszString);
			LTVSNPrintF(pszBuffer, sizeof(pszBuffer), pszString, marker);
			va_end(marker);

			m_ErrorCallback(pszBuffer);
		}
	}


	// The edit region
	CEditRegion *		m_pRegion;
	// Length of the prefab name (to avoid recalculating it at every node)
	uint32				m_nNameLen;
	// The name of the prefab (to avoid having to search the parameter list at every node)
	char *				m_pName;
	// The base transform of the prefab
	LTMatrix			m_mTransform;
	// Position of the prefab
	LTVector			m_vPos;

	// Whether to recursively instantiate child prefabs
	bool				m_bRecursive;

	CPrefabRef::TInstantiateErrorCallback	m_ErrorCallback;


#ifdef DIRECTEDITOR_BUILD
	PreActionList *		m_pUndo;
#endif
};

static CString ExpandPrefabString(const char* pszSrc, const char* pszPrefabName)
{
	CString sResult(pszSrc);
	sResult.Replace("#", pszPrefabName);
	return sResult;
}

static bool ContainsPrefabChar(const char* pszStr)
{
	for (const char* pszCurr = pszStr; *pszCurr; ++pszCurr)
	{
		if (*pszCurr == '#')
			return true;
	}
	return false;
}

// Convert #'s in the parameters to the name of the prefabref
// and add the parent's name to the beginning of the child's name
static void AddNameToChild(const SInstantiateParams &sParams, CWorldNode *pNode)
{
	// Add on to the child name
	CString sNewName(sParams.m_pName);
	sNewName += '.';
	sNewName += pNode->GetName();
	pNode->SetName(sNewName);

	// Replace # in the properties
	CPropList *pPropList = pNode->GetPropertyList();
	for (uint32 nCurProp = 0; nCurProp < (uint32)pPropList->GetSize(); ++nCurProp)
	{
		CBaseProp *pProp = pPropList->GetAt(nCurProp);
		if (pProp->GetType() == LT_PT_STRING)
		{
			CStringProp *pStringProp = (CStringProp*)pProp;
			if (ContainsPrefabChar(pStringProp->GetString()))
			{
				pStringProp->SetString(ExpandPrefabString(pStringProp->GetString(), sParams.m_pName));
			}
		}
		else if (pProp->GetType() == LT_PT_COMMAND)
		{
			CCommandProp *pCmdProp = (CCommandProp*)pProp;
			if (ContainsPrefabChar(pCmdProp->GetString()))
			{
				pCmdProp->SetString(ExpandPrefabString(pCmdProp->GetString(), sParams.m_pName));
			}
		}
	}
}

static void TransformChild(SInstantiateParams &sParams, CWorldNode *pNode)
{
	// Rotate the child
	pNode->Rotate(sParams.m_mTransform, LTVector(0.0f, 0.0f, 0.0f));
	// Handle the movement of a brush
	if(pNode->GetType() == Node_Brush)
	{
		CEditBrush *pBrush = pNode->AsBrush();
		pBrush->MoveBrush(pBrush->GetUpperLeftCornerPos());
	}
}

static CWorldNode* InternalInstantiatePrefab(SInstantiateParams& Params, CPrefabRef* pRef, CWorldNode* pParent);
static void RecurseAndInstantiate(SInstantiateParams &sParams, CWorldNode *pDestRoot, const CWorldNode *pSrcRoot);

static CWorldNode* InternalInstantiatePrefab(SInstantiateParams& Params, CPrefabRef* pRef, CWorldNode* pParent)
{
	//create the new instantiate parameters
	SInstantiateParams NewParams(Params);

	//allow this prefab to 
	NewParams.PushPrefab(pRef);

	// Add a null node to stick everything under
	CWorldNode *pResult = new CWorldNode;

	//safety check
	if(pResult == NULL)
	{
		return NULL;
	}

	pResult->SetNodeLabel(pRef->GetName());

	no_InitializeNewNode(Params.m_pRegion, pResult, pParent);

#ifdef DIRECTEDITOR_BUILD
	if (Params.m_pUndo)
		Params.m_pUndo->push_back(new CPreAction(ACTION_ADDEDNODE, pResult));
#endif

	
	RecurseAndInstantiate(NewParams, pResult, pRef->GetPrefabTree());

	return pResult;
}

static void RecurseAndInstantiate(SInstantiateParams &sParams, CWorldNode *pDestRoot, const CWorldNode *pSrcRoot)
{
	if((pSrcRoot == NULL) || (pDestRoot == NULL))
		return;

	GPOS iCurChild = pSrcRoot->m_Children.GetHeadPosition();
	while (iCurChild)
	{
		CWorldNode *pChild = pSrcRoot->m_Children.GetNext(iCurChild);

		//see if this is a prefab
		if((pChild->GetType() == Node_PrefabRef) && sParams.m_bRecursive)
		{
			//if this is a prefab, we need to instantiate it
			InternalInstantiatePrefab(sParams, (CPrefabRef*)pChild, pDestRoot);
		}
		else
		{
			//this is not a prefab
			CWorldNode *pCopiedChild = pChild->AllocateSameKind();
			pCopiedChild->DoCopy(pChild, NULL);

			if(pCopiedChild->GetType() != Node_Null)
			{
				AddNameToChild(sParams, pCopiedChild);
				TransformChild(sParams, pCopiedChild);
			}


			no_InitializeNewNode(sParams.m_pRegion, pCopiedChild, pDestRoot);

#ifdef DIRECTEDITOR_BUILD
			if (sParams.m_pUndo)
			{
				sParams.m_pUndo->push_back(new CPreAction(ACTION_ADDEDNODE, pCopiedChild));
			}
#endif
			RecurseAndInstantiate(sParams, pCopiedChild, pChild);
		}

	}
}

//////////////////////////////////////////////////////////////////////////////
// CPrefabRef object implementation

CPrefabRef::CPrefabRef() :
	m_pPrefabTree(LTNULL),
	m_sPrefabFilename(""),
	m_vMin(-2.5f, -2.5f, -2.5f),
	m_vMax(2.5f, 2.5f, 2.5f)
{
	m_Type = Node_PrefabRef;

	// Set the class name
	SetClassName("PrefabRef");
	
	// Add the default properties
	m_PropList.m_Props.Add(new CStringProp(g_NameName));
	m_PropList.m_Props.Add(new CVectorProp(g_PosName));
	m_PropList.m_Props.Add(new CRotationProp(g_AnglesName));
}

CPrefabRef::CPrefabRef(const CPrefabRef &cOther)
{
	m_Type = Node_PrefabRef;

	DoCopy(const_cast<CPrefabRef *>(&cOther));
}

CPrefabRef::~CPrefabRef()
{
}



void CPrefabRef::DoCopy(CWorldNode *pOther, CEditRegion *pRegion)
{








	ASSERT(pOther->m_Type == Node_PrefabRef);

	// Copy the base stuff
	CWorldNode::DoCopy(pOther, pRegion);

	if (!pRegion)
	{
		CWorldNode* pRoot = GetWorldRoot();
		if (pRoot && pRoot != this)
		{
			pRegion = ((CWorldRoot*)pRoot)->m_pRegion;
		}
	}

	CPrefabRef *pOtherRef = (CPrefabRef*)pOther;

	if (pOtherRef->m_pPrefabTree && pRegion)
	{
		m_sPrefabFilename = pOtherRef->m_sPrefabFilename;
		CPrefabMgr* pPrefabMgr = pRegion->GetPrefabMgr();
		if (pPrefabMgr)
		{
			pPrefabMgr->BindRef(this);
		}
	}
	else
	{
		m_pPrefabTree		= pOtherRef->m_pPrefabTree;
		m_sPrefabFilename	= pOtherRef->m_sPrefabFilename;
		m_vMin				= pOtherRef->m_vMin;
		m_vMax				= pOtherRef->m_vMax;
	}
}

#ifdef DIRECTEDITOR_BUILD
CWorldNode *CPrefabRef::InstantiatePrefab(CEditRegion *pRegion, TInstantiateErrorCallback pErrorCallback, PreActionList *pUndo, bool bRecursive)
#else
CWorldNode *CPrefabRef::InstantiatePrefab(CEditRegion *pRegion, TInstantiateErrorCallback pErrorCallback, bool bRecursive)
#endif
{
	if (!m_pPrefabTree)
		return LTNULL;

	SInstantiateParams sParams(pRegion);
	sParams.m_ErrorCallback = pErrorCallback;
	sParams.m_bRecursive = bRecursive;

#ifdef DIRECTEDITOR_BUILD
	sParams.m_pUndo = pUndo;
#endif

	
	CWorldNode* pResult = InternalInstantiatePrefab(sParams, this, GetParent());


	return pResult;

}

#ifdef DIRECTEDITOR_BUILD
#include "regiondoc.h"
#include "editregion.h"
#include "edithelpers.h"
#include "genericprop_setup.h"
#include "prefabmgr.h"
#include "iobjectplugin.h"
#include "mainfrm.h"

// Tells the game code about all the properties of the objects in the prefab that want to be notified
void CPrefabRef::NotifyObjects( const CEditRegion *pPrefabRegion, const char *pszModifiers )
{
	if( !pPrefabRegion )
		return;

	for( uint32 nCurrObj = 0; nCurrObj < pPrefabRegion->m_Objects.GetSize(); ++nCurrObj )
	{
		CBaseEditObj *pObject = pPrefabRegion->m_Objects[nCurrObj];
		
		CPropList *pProps = pObject->GetPropertyList();
		if( !pProps )
			continue;

		for( uint32 nCurrProp = 0; nCurrProp < pProps->GetSize(); ++nCurrProp )
		{
			// Get the reference property...
			CBaseProp *pRefProp = pProps->GetAt(nCurrProp);

			if( (pRefProp->m_PropFlags & PF_NOTIFYCHANGE) && (pRefProp->m_Type != LT_PT_COMMAND) )
			{
				ClassDef *pDef = GetProject()->FindClassDef( pObject->GetClassName() );

				while( pDef )
				{
					if( pDef->m_PluginFn )
					{			
						IObjectPlugin *pPlugin = pDef->m_PluginFn();
						if( pPlugin )
						{
							GenericProp	gpPropValue;
							
							// Create a new property of the same type so we can change the new property's values instead of the originals...
							CBaseProp	*pTempProp = pRefProp->CreateSameKind();
							
							if( pRefProp->m_Type == LT_PT_STRING )
							{
								// Copy into the temp property so we don't mess with the reference properties values..
								pTempProp->Copy( pRefProp );

								// Replace any #'s with the prefab name...
								CStringProp *pStringProp = (CStringProp*)pTempProp;
								if( ContainsPrefabChar( pStringProp->GetString() ) )
								{
									pStringProp->SetString( ExpandPrefabString( pStringProp->GetString(), GetName() ) );
								}

								pRefProp = pTempProp;	
							}
							else if( pRefProp->m_Type == LT_PT_COMMAND )
							{
								pTempProp->Copy( pRefProp );

								CCommandProp *pCommandProp = (CCommandProp*)pTempProp;
								if( ContainsPrefabChar( pCommandProp->GetString() ) )
								{
									pCommandProp->SetString( ExpandPrefabString( pCommandProp->GetString(), GetName() ) );
								}

								pRefProp = pTempProp;	
							}

							// Setup the new value for this property...
							pRefProp->SetupGenericProp( &gpPropValue );

							CString sName = GetName();
							sName += '.';
							sName += pObject->GetName();

							// Give the object a chance to do some debugging on the new value...
							pPlugin->PreHook_PropChanged( sName,
														  pRefProp->GetName(),
														  pRefProp->m_Type,
														  gpPropValue,
														  pObject,
														  pszModifiers );

							delete pPlugin;
							delete pTempProp;
						}

						break;
					}

					// The class didn't have the plugin fn, see if the parent does
					pDef = pDef->m_ParentClass;
				}
			}
		}		
	}
}

void CPrefabRef::OnPropertyChanged( CBaseProp* pProperty, bool bNotifyGame, const char *pModifiers )
{
	// Currently all this method does is notify the game code so just bail
	// if wea aren't supposed to notify the game...

	if( !bNotifyGame )
		return;

	CMainFrame *pFrame = GetMainFrame();
	CRegionDoc* pDoc = GetActiveRegionDoc();
	if( !pFrame || !pDoc )
	{
		return;
	}
	
	// Get the region
	CEditRegion* pRegion = pDoc->GetRegion();
	if (!pRegion)
	{	
		return;
	}

	CPrefabMgr* pPrefabMgr = pRegion->GetPrefabMgr();
	if( !pPrefabMgr )
	{
		return;
	}
	
	const CEditRegion *pPrefabRegion = pPrefabMgr->GetPrefabRegion( GetPrefabFilename() );
	if( !pPrefabRegion )
	{
		return;
	}

	CString		sModifiers( pModifiers );

	// Without modifiers all the variables have to be declared before the commands are checked
	if( sModifiers.IsEmpty() )
	{
		NotifyObjects( pPrefabRegion, "VVarDecsOnly;" );
		NotifyObjects( pPrefabRegion, "IMsgErs; IVarCmds;" );
	}

	// Develop the modifier string so the game knows how to handle the change...
	if( pFrame->ShouldIgnoreMsgsInPrefabs() )
	{
		sModifiers += "IMsgErs;"; // ignore message errors 
	}

	sModifiers += "IVarDecs; IAddDynaObj;";

	NotifyObjects( pPrefabRegion, sModifiers );
}

#endif