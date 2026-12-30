//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditObjects.cpp
//
#include "bdefs.h"
#include "editobjects.h"
#include "editregion.h"
#include "ltanode.h"
#include "ltamgr.h"
#include "ltasaveutils.h"
#include "conparse.h"
#include "iltoutconverter.h"
#include "node_ops.h"
#include "resourceextensions.h"
#include <vector>
#ifdef DIRECTEDITOR_BUILD
	#include "objectimporter.h"
	#include "edithelpers.h"
	#include "editprojectmgr.h"
	#include "objectimporter.h"
	#include "projectbar.h"
	#include "iobjectplugin.h"
	#include "modelmgr.h"
	#include "optionsdisplay.h"
	#include "genericprop_setup.h"
	#include "prefabmgr.h"
	#include "deditinternal.h"
#endif
char *g_NameName="Name", *g_PosName="Pos", *g_AnglesName="Rotation";
CVector			g_DummyPos(0.0f, 0.0f, 0.0f);
LTVector		g_DummyRotation(0.0f, 0.0f, 0.0f);





CBaseProp* CreatePropFromCode( int code, const char *pName )
{
	CBaseProp		*pRet = NULL;
	if(code == LT_PT_REAL || code == LT_PT_LONGINT)
		pRet = new CRealProp(pName);
	else if(code == LT_PT_VECTOR)
		pRet = new CVectorProp(pName);
	else if(code == LT_PT_COLOR)
		pRet = new CColorProp(pName);
	else if(code == LT_PT_STRING)
		pRet = new CStringProp(pName);
	else if(code == LT_PT_ROTATION)
		pRet = new CRotationProp(pName);
	else if(code == LT_PT_BOOL)
		pRet = new CBoolProp(pName);
	else if(code == LT_PT_COMMAND)
		pRet = new CCommandProp(pName);
	else if(code == LT_PT_STRINGID)
		pRet = new CStringIDProp(pName);
	else
		ASSERT(FALSE);
	if(pRet)
		pRet->m_Type = code;
	return pRet;
}
#ifdef DIRECTEDITOR_BUILD
// Returns the default value of a string property. If it has a static list the value has to be in
// the list, otherwise the first string of the list is used.
static const char* GetDefaultString(PropDef *pVar)
{
	if((pVar->m_PropFlags & PF_STATICLIST) && pVar->m_pDEditInternal)
	{
		if(pVar->m_DefaultValueString)
		{
			for(uint32 i=0; i < pVar->m_pDEditInternal->m_cStrings; i++)
			{
				if(stricmp(pVar->m_DefaultValueString, pVar->m_pDEditInternal->m_aszStrings[i]) == 0)
					return pVar->m_DefaultValueString;
			}
		}

		return (pVar->m_pDEditInternal->m_cStrings > 0) ? pVar->m_pDEditInternal->m_aszStrings[0] : "";
	}

	if(pVar->m_DefaultValueString)
		return pVar->m_DefaultValueString;
	return "";
}
#endif



















void SetupNewProp(CBaseProp *pProp, PropDef *pVar)
{
	pProp->m_PropFlags |= pVar->m_PropFlags;
	pProp->m_pPropDef = pVar;
	// Fill in the default values.
	if(pProp->m_Type == LT_PT_BOOL)
	{
		((CBoolProp*)pProp)->m_Value = (char)pVar->m_DefaultValueFloat;
	}
	else if(pProp->m_Type == LT_PT_REAL || pProp->m_Type == LT_PT_LONGINT)
	{
		((CRealProp*)pProp)->m_Value = pVar->m_DefaultValueFloat;
	}
	else if(pProp->m_Type == LT_PT_STRING)
	{
#ifdef DIRECTEDITOR_BUILD
		((CStringProp*)pProp)->SetString(GetDefaultString(pVar));
#else
		((CStringProp*)pProp)->SetString(pVar->m_DefaultValueString);
#endif
	}
	else if(pProp->m_Type == LT_PT_COLOR)
	{
		((CColorProp*)pProp)->m_Vector = pVar->m_DefaultValueVector;
	}
	else if(pProp->m_Type == LT_PT_VECTOR)
	{
		((CVectorProp*)pProp)->m_Vector = pVar->m_DefaultValueVector;
	}
	else if(pProp->m_Type == LT_PT_ROTATION)
	{
		((CRotationProp*)pProp)->InitEulerAngles();
	}
	else if(pProp->m_Type == LT_PT_COMMAND)
	{
		((CCommandProp*)pProp)->SetString(pVar->m_DefaultValueString);
	}
	else if(pProp->m_Type == LT_PT_STRINGID)
	{
		((CStringIDProp*)pProp)->SetString(pVar->m_DefaultValueString);
	}
	else
	{
		ASSERT(FALSE);
	}
}

PropDef* FindPropInList(CMoArray<PropDef*> &propList, const char *pPropName, uint32 *pIndex)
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

void GetClassDefProps(ClassDef *pClass, CMoArray<PropDef*> &propList)
{
	int i, chainLen;
	uint32 j, propIndex, curPropIndex;
	ClassDef *pCurClass;
	CMoArray<ClassDef*> classChain;
	PropDef *pProp, *pAlreadyThere;
	CMoArray<PropDef*> unhiddenProps, hiddenProps;

	propList.Term();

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
	for(i=0; i < (int)classChain; i++)
	{
		pCurClass = classChain[i];

		for(j=0; j < (uint32)pCurClass->m_nProps; j++)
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
	for(i=0; i < (int)propList; i++)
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
	for(i=0; i < (int)unhiddenProps; i++)
		propList[curPropIndex++] = unhiddenProps[i];

	for(i=0; i < (int)hiddenProps; i++)
		propList[curPropIndex++] = hiddenProps[i];
}

static bool SetupWorldNodeFromClass(ClassDef *pClass, CWorldNode *pNode, CEditRegion *pRegion)
{
	pNode->SetClassName(pClass->m_ClassName);
	pNode->SetNodeLabel(pClass->m_ClassName);
	
	CMoArray<PropDef*> propList;
	GetClassDefProps(pClass, propList);
	
	for(uint32 i=0; i < propList.GetSize(); i++)
	{
		PropDef *pVar = propList[i];
		
		CBaseProp *pProp = CreatePropFromCode(pVar->m_PropType, pVar->m_PropName);
		if(!pProp)
			continue;

		SetupNewProp(pProp, pVar);

		pNode->m_PropList.m_Props.Append(pProp);
	}

#ifdef DIRECTEDITOR_BUILD
	pNode->RefreshAllProperties( NULL );
#endif

	// Give it a unique name.
	char szName[256];
	LTSNPrintF(szName, LTARRAYSIZE(szName), "%s00", pNode->GetClassName());

	pNode->SetName(szName);
	pRegion->GenerateUniqueNameForNode(pNode);

	return true;
}

BOOL SetupWorldNode(const char *pClassName, CWorldNode *pNode, CEditRegion *pRegion)
{
#ifdef DIRECTEDITOR_BUILD
	ClassDef *pClass = GetProject()->FindClassDef(pClassName);
	if( !pClass )
		return FALSE;

	return SetupWorldNodeFromClass(pClass, pNode, pRegion) ? TRUE : FALSE;
#else
	return TRUE;
#endif
}

class CPropListContainer;
extern CPropListContainer g_propListContainer;

void SaveNodeProperties(ILTOutConverter &OutConverter, CWorldNode *pObj)
{
	// Write the object data.
	if( LTStrLen( pObj->GetClassName() ) < 256 )
		OutConverter.WriteString( pObj->GetClassName() );
	else
		OutConverter.WriteString( "" );

	uint32 nNumProps = pObj->m_PropList.m_Props.GetSize();
	OutConverter << nNumProps;

	uint64 nDataSizePos = OutConverter.GetPos();
	OutConverter << (uint32)0;

	std::vector<uint32> vecNameOffsets;
	std::vector<uint32> vecDataOffsets;
	vecNameOffsets.resize(nNumProps);
	vecDataOffsets.resize(nNumProps);

	uint64 nDataStart = OutConverter.GetPos();

	for( uint32 k = 0; k < pObj->m_PropList.m_Props.GetSize(); ++k )
	{
		CBaseProp *pProp = pObj->m_PropList.m_Props[k];
		vecNameOffsets[k] = WriteAlignedString(OutConverter, nDataStart, pProp->m_Name);
		vecDataOffsets[k] = pProp->SaveData(OutConverter, nDataStart);
	}

	uint64 nEndPos = OutConverter.GetPos();
	OutConverter.SeekTo(nDataSizePos);
	OutConverter << (uint32)(nEndPos - nDataStart);
	OutConverter.SeekTo(nEndPos);

	for( uint32 k = 0; k < pObj->m_PropList.m_Props.GetSize(); ++k )
	{
		CBaseProp *pProp = pObj->m_PropList.m_Props[k];
		OutConverter << vecNameOffsets[k];
		OutConverter << (uint32)pProp->m_Type;
		OutConverter << vecDataOffsets[k];
	}
}

void SaveNodePropertiesLTA(CLTAFile* pFile, CWorldNode *pObj, uint32 level)
{
	//uint32			k;
	//CBaseProp		*pProp;

	PrependTabs(pFile, level);
	pFile->WriteStr("( properties" );
		if( strlen(pObj->GetClassName()) )
		{
			PrependTabs(pFile, level+1);
			pFile->WriteStrF("( name \"%s\" ) ", pObj->GetClassName() );
		}

		//save the ID of the property list
		PrependTabs(pFile, level+1);
		pFile->WriteStrF("( propid  %d ) ", g_propListContainer.AddPropList(&(pObj->m_PropList)) );

	PrependTabs(pFile, level);
	pFile->WriteStr(")" );
}

static bool ShouldSaveObject(CBaseEditObj *pObj, HCLASSMODULE hClassModule)
{
	if (!pObj)
		return false;

	if (!hClassModule)
		return true;

	ClassDef *pClassDef = cb_FindClass(hClassModule, pObj->GetClassName());
	if (!pClassDef)
		return true;

	return ((pClassDef->m_ClassFlags & CF_NORUNTIME) == 0);
}

void SaveObjectList(ILTOutConverter &OutConverter, CMoArray<CBaseEditObj*> &theList, HCLASSMODULE hClassModule)
{
	uint32 nNumObjects = 0;
	for( uint32 i = 0; i < theList.GetSize(); ++i )
	{
		if( ShouldSaveObject(theList[i], hClassModule) )
			++nNumObjects;
	}

	OutConverter << nNumObjects;

	for( uint32 i = 0; i < theList.GetSize(); ++i )
	{
		if( ShouldSaveObject(theList[i], hClassModule) )
			SaveNodeProperties(OutConverter, theList[i]->AsNode());
	}
}

void CopyObjectList( CMoArray<CBaseEditObj*> &in, CMoArray<CBaseEditObj*> &out )
{
	uint32			i;
	
	DeleteAndClearArray( out );
	
	out.SetSize( in.GetSize() );
	for( i=0; i < in.GetSize(); i++ )
	{
		out[i] = new CBaseEditObj;

		if(out[i])
		{
			out[i]->DoCopy(in[i]);
		}
	}
}






























CBaseEditObj *FindMatchingObjectInList( CBaseEditObj *pObj, CMoArray<CBaseEditObj*> &in, CMoArray<CBaseEditObj*> &out )
{
	if (!pObj)
		return LTNULL;
	ASSERT(out.GetSize() == in.GetSize());
	for (uint32 nSearch = 0; nSearch < in.GetSize(); ++nSearch)
	{
		if (in[nSearch] == pObj)
			return out[nSearch];
	}

	// Note : This will happen when the object it's looking for is not in the list.  e.g. the root node.
	return LTNULL;
}

//------------------------------------------------------------------------------
//
//  CBaseEditObj::CBaseEditObj()
//
//  Purpose:		Defualt Constructor
//
//------------------------------------------------------------------------------
CBaseEditObj::CBaseEditObj()
{
	// Init misc. editor data.
	m_Type				= Node_Object;
	m_pRegion			= NULL;
#ifdef DIRECTEDITOR_BUILD
	m_bSearchForDims	= TRUE;
	m_pModelMgr			= NULL;

	//default the radius to something very large. Rendering will update this to be
	//a much more reasonable value.
	SetVisibleRadius(10000.0f);
#endif
}

//------------------------------------------------------------------------------
//
//  CBaseEditObj::CBaseEditObj( const CBaseEditObj& src )
//
//  Purpose:	Copy Constructor
//
//------------------------------------------------------------------------------
CBaseEditObj::CBaseEditObj( const CBaseEditObj& src )
{
	// Call assignment operator...
	this->operator=( src );
}

//------------------------------------------------------------------------------
//
//  CBaseEditObj::~CBaseEditObj()
//
//  Purpose:		Destructor
//
//------------------------------------------------------------------------------
CBaseEditObj::~CBaseEditObj()
{
#ifdef DIRECTEDITOR_BUILD
	ReleaseModelHandle();
#endif
	Term();
}

//------------------------------------------------------------------------------
//
//  CBaseEditObj& CBaseEditObj::operator=( const CBaseEditObj& src )
//
//  Purpose:	Assignment operator
//
//------------------------------------------------------------------------------
CBaseEditObj& CBaseEditObj::operator=( const CBaseEditObj& src )
{
//	m_ArrowColor = src.m_ArrowColor;
//	m_BoxColor = src.m_BoxColor;
	m_PropList.CopyValues(( CPropList * ) &src.m_PropList );
	SetClassName(src.GetClassName() );
#ifdef DIRECTEDITOR_BUILD
	SetNodeLabel(src.GetNodeLabel());	
	SetVisibleRadius(src.GetVisibleRadius());
#endif // DIRECTEDITOR_BUILD
	return *this;
}





void CBaseEditObj::SetOr(const LTVector &v)
{
	CWorldNode::SetOr(v);
}
void CBaseEditObj::DoCopy(CWorldNode *pOther, CEditRegion *pRegion)
{
#ifdef DIRECTEDITOR_BUILD
	CBaseEditObj* pObj = pOther->AsObject();
	//copy over the model handle if we need to
	if(pObj->m_pModelMgr && pObj->GetModelHandle().IsValid())
	{
		//they have a handle, so let us grab a reference and store it
		m_pModelMgr = pObj->m_pModelMgr;
		const char* pszModelName = m_pModelMgr->GetFilename(pObj->GetModelHandle());
		m_pModelMgr->AddModel(pszModelName, m_ModelHandle);
	}
#endif
	CWorldNode::DoCopy(pOther, pRegion);
}
#ifdef DIRECTEDITOR_BUILD
/************************************************************************/
// Initializes the dims for this object
void CBaseEditObj::InitDims()
{
	// Terminate the dims array
	TermDims();
	// Remember we've got our dims, in case something calls us while we're handling this function
	m_bSearchForDims=FALSE;
	// Search each property
	uint32 i;
	for( i=0; i < m_PropList.m_Props.GetSize( ); i++ )
	{
		// Get the property
		CBaseProp *pProp = m_PropList.m_Props[i];
		ASSERT(pProp);

		// Make sure that this property has the dims flag set
		if (!(pProp->m_PropFlags & PF_DIMS))
		{
			// Go to the next property
			continue;
		}

		// [4/26/00 KLS] Check for special static list dims specification...
		if (pProp->m_PropFlags & PF_STATICLIST)
		{
			ClassDef *pDef = GetProject()->FindClassDef(GetClassName());
			if(pDef)
			{
				if (pDef->m_PluginFn)
				{
					IObjectPlugin* pPlugin = pDef->m_PluginFn();
					if (pPlugin)
					{
						char szFilename[255];
						szFilename[0] = '\0';
						LTVector vDims(0, 0, 0);
						const char* pszName = pProp->GetName();
						const char* pszValue = ((CStringProp * )pProp)->GetString();
						if (LT_OK == pPlugin->PreHook_Dims(GetProject()->m_BaseProjectDir, pszName,
							pszValue, szFilename, sizeof(szFilename), vDims, GetName(), this))
						{
							if (szFilename[0])
							{
								// Get the filename for the model
								CString fileName = dfm_BuildName( GetProject()->m_BaseProjectDir, szFilename);

								// Get the dims
								if (GetProjectBar( )->GetModelDims((char *)(LPCTSTR)fileName, &vDims) &&
									vDims.x > 0.0f && vDims.y > 0.0f && vDims.z > 0.0f)
								{					
									// Add the dims and its flags
									m_dimsArray.Add(vDims);
									m_dimsFlagArray.Add(pProp->m_PropFlags & (PF_DIMS | PF_LOCALDIMS));
								}	



								// Ultra-mega-hack to feed the filename back into any hidden PF_MODEL properties
								CStringProp *pFilenameProp = (CStringProp*)m_PropList.GetPropByFlagsAndType(PF_HIDDEN | PF_MODEL, LT_PT_STRING);
								if (pFilenameProp)
								{
									pFilenameProp->SetString(szFilename);
									OnPropertyChanged(pFilenameProp, true, NULL);
								}
							}
							else if (vDims.x > 0.0f && vDims.y > 0.0f && vDims.z > 0.0f)
							{
								// Add the dims and its flags
								m_dimsArray.Add(vDims);
								m_dimsFlagArray.Add(pProp->m_PropFlags & (PF_DIMS | PF_LOCALDIMS));
							}
						}
						else if (vDims.x > 0.0f && vDims.y > 0.0f && vDims.z > 0.0f)
						{
							// Add the dims and its flags
							m_dimsArray.Add(vDims);
							m_dimsFlagArray.Add(pProp->m_PropFlags & (PF_DIMS | PF_LOCALDIMS));
						}
						else
						{
							ASSERT(FALSE);
						}
					}
					else
					{
						ASSERT(FALSE);
					}
				}
				else
				{
					ASSERT(FALSE);
				}
			}
		}
		else
		{
			// Handle the vector property
			switch (pProp->m_Type)
			{
			case LT_PT_VECTOR:
				{
					// Add the dims and its flags
					m_dimsArray.Add(((CVectorProp * )pProp)->m_Vector);
					m_dimsFlagArray.Add(pProp->m_PropFlags & (PF_DIMS | PF_LOCALDIMS));
					break;
				}
			case LT_PT_STRING:
				{
					// Get the filename for the model
					CString fileName = dfm_BuildName( GetProject()->m_BaseProjectDir, (( CStringProp * )pProp )->GetString() );
					// Get the dims
					CVector vDims;
					if( GetProjectBar( )->GetModelDims((char *)(LPCTSTR)fileName, &vDims ))
					{					
						// Add the dims and its flags
						m_dimsArray.Add(vDims);
						m_dimsFlagArray.Add(pProp->m_PropFlags & (PF_DIMS | PF_LOCALDIMS));
					}	
					break;
				}
			default:
				{

					ASSERT(FALSE);
					break;
				}
			}
		}
	}
}

//gets the largest dims of the object along each axis
LTVector CBaseEditObj::GetMaxDims()
{
	LTVector vMax(0.0f, 0.0f, 0.0f);

	for(uint32 nCurrDim = 0; nCurrDim < m_dimsArray.GetSize(); nCurrDim++)
	{
		CVector& vDims = m_dimsArray[nCurrDim];

		if((float)fabs(vDims.x) > vMax.x)
			vMax.x = (float)fabs(vDims.x);
		if((float)fabs(vDims.y) > vMax.y)
			vMax.y = (float)fabs(vDims.y);
		if((float)fabs(vDims.z) > vMax.z)
			vMax.z = (float)fabs(vDims.z);
	}

	return vMax;
}

//determines if the designated file exists
static BOOL DoesFileExist(const char* pszFileName)
{
	CFile InFile;
	if(InFile.Open(pszFileName, CFile::modeRead) == TRUE)
	{
		InFile.Close();
		return TRUE;
	}

	return FALSE;
}

//retreives the name of the file that should be used
bool CBaseEditObj::UpdateModelHandle(const char* pszFileString, CModelMgr& ModelMgr)
{
	//build up the actual file name
	CString sFileString(pszFileString);

	CString sFilename;

	//see if this is absolute or not
	if(CHelpers::IsFileAbsolute(pszFileString))
	{
		sFilename = pszFileString;
	}
	else
	{
		sFilename = dfm_BuildName( GetProject()->m_BaseProjectDir, pszFileString);
	}

	//take off all the whitepsace on the string to be safe
	sFilename.TrimLeft();
	sFilename.TrimRight();

	//now we need to get the extension
	char pszFile[MAX_PATH];
	char pszExtension[MAX_PATH];

	CHelpers::ExtractFileNameAndExtension(sFilename, pszFile, pszExtension);

	//see if we have a valid extension, and if we don't, we need to try different files
	if((stricmp(pszExtension, RESEXT_MODEL_UNCOMPRESSED) != 0) && (stricmp(pszExtension, RESEXT_MODEL_COMPRESSED) != 0))
	{
		//first check for the uncompressed extension
		sFilename.Format("%s." RESEXT_MODEL_UNCOMPRESSED, pszFile);
		if(::DoesFileExist(sFilename) == FALSE)
		{
			//no uncompressed file
			sFilename.Format("%s." RESEXT_MODEL_COMPRESSED, pszFile);
		}
	}

	//see if this filename happens to match the model we are currently using
	const char* pszOldFilename = ModelMgr.GetFilename(GetModelHandle());

	if(pszOldFilename)
	{
		if(stricmp(sFilename, pszOldFilename) == 0)
		{
			//the files match, don't bother trying to add it
			return true;
		}
	}

	//make sure that we add the reference first, to prevent releasing a model, to only
	//load it back again
	CModelHandle NewHandle;
	ModelMgr.AddModel(sFilename, NewHandle);

	if(!NewHandle.IsValid())
	{
		//we couldn't add the file, so release our old handle
		ReleaseModelHandle();

		//notify that there was a failure
		return false;
	}

	//now release our stuff
	ReleaseModelHandle();

	SetModelHandle(NewHandle);
	m_pModelMgr		= &ModelMgr;

	return true;
}

// releases the current model handle
void CBaseEditObj::ReleaseModelHandle()
{
	//release the old handle
	if(m_pModelMgr)
	{
		m_pModelMgr->ReleaseHandle(GetModelHandle());
		m_pModelMgr = NULL;
	}

	m_ModelHandle = CModelHandle();
}

// Notification that a property of this object has changed
void CBaseEditObj::OnPropertyChanged(CBaseProp* pProperty, bool bNotifyGame, const char *pModifiers)
{
	//see if this property had a model associated with it
	if((pProperty->m_PropFlags & PF_MODEL) && (pProperty->m_Type == LT_PT_STRING))
	{
		//the model name was changed we should update the handle
		UpdateModelHandle(((CStringProp*)pProperty)->GetString(), GetApp()->GetModelMgr());

		//update the views to match
		CRegionDoc* pDoc = GetActiveRegionDoc();
		if( pDoc )
		{
			pDoc->RedrawAllViews();
		}
		
	}

	// [10/01/01 ARP] Notify the object...

	if( bNotifyGame && (pProperty->m_PropFlags & PF_NOTIFYCHANGE) )
	{
		ClassDef *pDef = GetProject()->FindClassDef(GetClassName());
		IObjectPlugin* pPlugin = LTNULL;

		while( pDef )
		{
			if( pDef->m_PluginFn )
			{			
				pPlugin = pDef->m_PluginFn();
				if( pPlugin )
				{
					GenericProp	gpPropValue;
					CString		sModifiers( pModifiers );

					// Setup the new value for this property...

					pProperty->SetupGenericProp( &gpPropValue );

					// Give the object a chance to do some debugging on the new value...

					pPlugin->PreHook_PropChanged( GetName(),
												  pProperty->GetName(),
												  pProperty->m_Type,
												  gpPropValue,
												  this,
												  sModifiers );

					delete pPlugin;
				}

				break;
			}

			// The class didn't have the plugin fn, see if the parent does
			pDef = pDef->m_ParentClass;
		}
	}
}

////////////////////////////////////
//	ILTPreInterface implementation

LTRESULT CBaseEditObj::Parse( ConParse *pParse )
{
	return pParse->Parse() ? LT_OK : LT_FINISHED;
}

LTRESULT CBaseEditObj::CPrint( const char *pMsg, ... )
{
	va_list marker;
	char msg[500];

	va_start(marker, pMsg);
	LTVSNPrintF(msg, LTARRAYSIZE(msg), pMsg, marker);
	va_end(marker);

	AddDebugMessage(msg);

	return LT_OK;
}

LTRESULT CBaseEditObj::ShowDebugWindow( bool bShow )
{
	GetDebugDlg()->ShowWindow( bShow );

	return LT_OK;
}

LTRESULT CBaseEditObj::GetObject( const char* pObjName, CBaseEditObj **ppObj )
{
	// Get the document
	CRegionDoc* pDoc = GetActiveRegionDoc();
	if (!pDoc)
	{		
		return LT_ERROR;
	}

	// Get the region
	CEditRegion* pRegion = pDoc->GetRegion();
	if (!pRegion)
	{	
		return LT_ERROR;
	}

	CPrefabMgr* pPrefabMgr = pRegion->GetPrefabMgr();
	if( !pPrefabMgr )
	{
		return LT_ERROR;
	}

	// Try to find the object, it can also be in a prefab
	if( pRegion->FindObjectsByName( pObjName, true, ppObj, 1 ) > 0 )
	{
		if( ppObj )
		{
			return LT_OK;
		}
	}

	return LT_NOTFOUND;
}

LTRESULT CBaseEditObj::FindObject( const char *pName )
{
	CBaseEditObj *pObj;
	return GetObject( pName, &pObj );
}

const char* CBaseEditObj::GetObjectClass( const char *pObjName )
{
	CBaseEditObj *pObj = LTNULL;
	if( GetObject( pObjName, &pObj ) == LT_OK )
	{
		return (pObj ? pObj->GetClassName() : LTNULL);
	}
	
	return LTNULL;
}

const char* CBaseEditObj::GetProjectDir( )
{
	CEditProjectMgr *pEditProjMgr = GetProject();
	if( !pEditProjMgr ) return LTNULL;

	return (pEditProjMgr->m_BaseProjectDir.IsEmpty() ? LTNULL : (const char*)pEditProjMgr->m_BaseProjectDir);
}	

const char* CBaseEditObj::GetWorldName( )
{
	// Get the document
	CRegionDoc *pDoc = GetActiveRegionDoc();
	if( !pDoc )
		return LTNULL;

	return (pDoc->m_WorldName.IsEmpty() ? LTNULL : (const char*)pDoc->m_WorldName );
}

LTRESULT CBaseEditObj::GetPropGeneric( const char* pObjName, const char* pPropName, GenericProp *pProp )
{
	if( !pObjName[0] || !pPropName[0] )
		return LT_NOTFOUND;

	CBaseEditObj *pObject = LTNULL;
	if( GetObject( pObjName, &pObject ) == LT_OK )
	{
		if( !pObject )
			return LT_ERROR;

		CPropList *pProps = pObject->GetPropertyList();
			
		if( !pProps )
			return LT_NOTFOUND;

		for( uint32 nCurrProp = 0; nCurrProp < pProps->GetSize(); ++nCurrProp )
		{
			// Get the property...
			
			CBaseProp *pCurProp = pProps->GetAt(nCurrProp);
			
			if( LTStrICmp( pCurProp->GetName(), pPropName ) == 0)
			{
				pCurProp->SetupGenericProp( pProp );
				
				return LT_OK;
			}
		}
	}

	return LT_NOTFOUND;
}

#endif // DIRECTEDITOR_BUILD
