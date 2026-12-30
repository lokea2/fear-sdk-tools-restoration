//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// ------------------------------------------------------------------ //
//
//	FILE	  : EditRegion.cpp
//
//	PURPOSE	  : Implements the CEditRegion class.
//
//	CREATED	  : October 5 1996
//
//
// ------------------------------------------------------------------ //


// Includes....
#include "bdefs.h"
#include <stdarg.h>
#include <algorithm>
#include <string>
#include "oldtypes.h"
#include "editregion.h"
#include "editpoly.h"
#include "geomroutines.h"
#include "node_ops.h"
#include "abstractio.h"
#include "ltanode.h"
#include "ltamgr.h"
#include "ltasaveutils.h"
#include "streamsim.h"
#include "resourceextensions.h"
#include "prefabref.h"
#include "ltstrutils.h"
#include "ltawriter.h"
#include "ltanodewriter.h"
#include "ltanodebuilder.h"
#include "ltadefaultalloc.h"
#include "assetlibrarysource.h"


#ifdef DIRECTEDITOR_BUILD
	#include "dedit.h"
	#include "regiondoc.h"
	#include "edithelpers.h"
	#include "nodeview.h"
	#include "edit_actions.h"	
	#include "texture.h"
#endif

#define MIN_DUPLICATE_DIST	0.001f

#if defined(_MSC_VER) && _MSC_VER == 1310
template const char *std::string::c_str() const;
#endif
CPropListContainer g_loadPropListContainer;
CPropListContainer g_propListContainer;

// ------------------------------------------------------------------ //
// Helper functions.
// ------------------------------------------------------------------ //

//disable this warning. It is complaining about the this being used since the object
//could be in an incomplete state, but since it only stores it, it is safe
#pragma warning(disable:4355)

static CWorldNode* RecurseAndFindNodeByID(CWorldNode *pRoot, uint32 nID)
{
	CWorldNode *pRet;
	GPOS pos;

	if(pRoot->GetUniqueID() == nID)
		return pRoot;

	for(pos=pRoot->m_Children; pos; )
	{
		if(pRet = RecurseAndFindNodeByID(pRoot->m_Children.GetNext(pos), nID))
			return pRet;
	}

	return NULL;
}

// Finds a node by its name (case-insensitive), pIgnore is skipped. The brushes are only
// checked if bIgnoreBrushes is not set.
static CWorldNode* RecurseAndFindOtherNodeByName(CWorldNode *pRoot, const char *pszName, CWorldNode *pIgnore, bool bIgnoreBrushes)
{
	if((pRoot != pIgnore) && (!bIgnoreBrushes || (pRoot->GetType() != Node_Brush)))
	{
		const char *pszNodeName = pRoot->GetName();
		if(LTStrICmp(pszNodeName, pszName) == 0)
			return pRoot;
	}

	GPOS pos;
	for(pos=pRoot->m_Children; pos; )
	{
		CWorldNode *pRet = RecurseAndFindOtherNodeByName(pRoot->m_Children.GetNext(pos), pszName, pIgnore, bIgnoreBrushes);
		if(pRet)
			return pRet;
	}

	return NULL;
}

CEditRegion::CEditRegion()
{
	m_pStringHolder = &m_DefaultStringHolder;
	m_pInfoString = "";

	m_Selections.SetCacheSize( 100 );
	m_Objects.SetCacheSize( 100 );
	m_PathNodes.SetCacheSize( 50 );

	m_vMarker.Init( 0.0f, 0.0f, 0.0f );
	m_nLastNavigatorPos=0;

	m_RootNode.m_Flags |= NODEFLAG_WORLDROOT;
	m_RootNode.m_pRegion = this;

#ifdef DIRECTEDITOR_BUILD
	m_pActiveParentNode=GetRootNode();
#endif

}

//reenable the warning
#pragma warning(default:4355)

CEditRegion::~CEditRegion()
{
	Term();
}

void CEditRegion::Term()
{
	ClearSelections();
	ClearPathNodes();
	m_RootNode.Term();

	// Must clear these because just deleting them won't remove them from the list.
	m_Brushes.clear();
	m_Objects.SetSize(0);

	// Remove the navigator position items
	unsigned int i;
	for (i=0; i < m_NavigatorPosArray.GetSize(); i++)
	{
		delete m_NavigatorPosArray[i];
	}
	m_NavigatorPosArray.SetSize(0);
}

void LoadPropList(CLTANode* pPropList, CPropListContainer& container )
{
	CPropList*	pDestPropList = new CPropList;
	if (!pDestPropList)
		return;

	const uint32 proplistSize = pPropList->GetNumElements();
	uint32 k = 0;
	// (  string "Name"( )( data "Prop59") )
	for( k=0; k < proplistSize; k++ )
	{
		BYTE				propCode;
		CBaseProp			*pProp;
		CLTANode			*pPropNode = pPropList->GetElement(k);		
		
		const char* typeString = GetString(pPropNode->GetElement(0));

		//default the property code to something invalid
		propCode = LT_NUM_PROPERTYTYPES;
		//do a quick binary split, to cut the number of strcmp's in half. Note, the
		//value is found by sorting the strings, and getting the first letter of
		//the first value in the upper half
		if(typeString[0] < 'r')
		{
			//search the lower half of the strings
			if( LTStrEquals(typeString,"bool") )
				propCode = LT_PT_BOOL;
			else if( LTStrEquals(typeString,"color") )
				propCode = LT_PT_COLOR;
			else if( LTStrEquals(typeString,"command") )
				propCode = LT_PT_COMMAND;
			else if( LTStrEquals(typeString,"longint") )
				propCode = LT_PT_LONGINT;
		}
		else
		{
			//search the upper half of the strings
			if( LTStrEquals(typeString,"real") )
				propCode = LT_PT_REAL;
			else if( LTStrEquals(typeString,"rotation") )
				propCode = LT_PT_ROTATION;
			else if( LTStrEquals(typeString,"string") )
				propCode = LT_PT_STRING;
			else if( LTStrEquals(typeString,"stringid") )
				propCode = LT_PT_STRINGID;
			else if( LTStrEquals(typeString,"vector") )
				propCode = LT_PT_VECTOR;
		}

		const char* propName = GetString(pPropNode->GetElement(1));

		if( pDestPropList->GetProp(propName) == NULL )
		{
			if( (pProp = CreatePropFromCode(propCode, propName)) )
			{
				pProp->m_PropFlags = 0;
				CLTANode* pFlagNode = pPropNode->GetElement(2);

				const uint32 listSize = pFlagNode->GetNumElements();
				for( uint32 numFlags = 0; numFlags < listSize; numFlags++ )
				{
					const char* flagsString = pFlagNode->GetElement(numFlags)->GetValue();
					
					//again do a binary split, see comments above
					if(flagsString[0] < 'g')
					{
						if( LTStrEquals(flagsString, "beziernexttangent") )	
							pProp->m_PropFlags |= PF_BEZIERNEXTTANGENT;
						else if( LTStrEquals(flagsString, "bezierprevtangent") )	
							pProp->m_PropFlags |= PF_BEZIERPREVTANGENT;
						else if( LTStrEquals(flagsString, "conefov") )
							pProp->m_PropFlags |= PF_CONEFOV;
						else if( LTStrEquals(flagsString, "dims") )					
							pProp->m_PropFlags |= PF_DIMS;
						else if( LTStrEquals(flagsString, "distance") )
							pProp->m_PropFlags |= PF_DISTANCE;
						else if( LTStrEquals(flagsString, "dynamiclist") )			
							pProp->m_PropFlags |= PF_DYNAMICLIST;
						else if( LTStrEquals(flagsString, "event") )
							pProp->m_PropFlags |= PF_EVENT;
						else if( LTStrEquals(flagsString, "filename") )				
							pProp->m_PropFlags |= PF_FILENAME;
						else if( LTStrEquals(flagsString, "fovfarz") )			
							pProp->m_PropFlags |= PF_FOVFARZ;
						else if( LTStrEquals(flagsString, "fovnearz") )
							pProp->m_PropFlags |= PF_FOVNEARZ;
					}
					else
					{
						if(LTSubStrCmp(flagsString, "group", 5) == 0)
						{
							if( LTStrEquals(flagsString, "groupowner") )	
								pProp->m_PropFlags |= PF_GROUPOWNER;
							else
								pProp->m_PropFlags |= PF_GROUP(atoi(flagsString + 5));
						}
						else if( LTStrEquals(flagsString, "hidden") )				
							pProp->m_PropFlags |= PF_HIDDEN;
						else if( LTStrEquals(flagsString, "localdims") )			
							pProp->m_PropFlags |= PF_LOCALDIMS;
						else if( LTStrEquals(flagsString, "model") )			
							pProp->m_PropFlags |= PF_MODEL;
						else if( LTStrEquals(flagsString, "notifychange" ) )
							pProp->m_PropFlags |= PF_NOTIFYCHANGE;
						else if( LTStrEquals(flagsString, "objectlink") )			
							pProp->m_PropFlags |= PF_OBJECTLINK;
						else if( LTStrEquals(flagsString, "orthofrustum") )				
							pProp->m_PropFlags |= PF_ORTHOFRUSTUM;
						else if( LTStrEquals(flagsString, "radius") )				
							pProp->m_PropFlags |= PF_RADIUS;
						else if( LTStrEquals(flagsString, "rectfovx") )
							pProp->m_PropFlags |= PF_RECTFOVX;
						else if( LTStrEquals(flagsString, "rectfovy") )
							pProp->m_PropFlags |= PF_RECTFOVY;
						else if( LTStrEquals(flagsString, "relativeorientation") )
							pProp->m_PropFlags |= PF_RELATIVEORIENTATION;
						else if( LTStrEquals(flagsString, "staticlist") )			
							pProp->m_PropFlags |= PF_STATICLIST;
					}
				}
				
				pProp->LoadDataLTA( pPropNode );
				pDestPropList->m_Props.Append(pProp);
			}
		}
	}
	container.AddPropList( pDestPropList, true );
}

void LoadPropLists(CLTANode* pPropLists, CPropListContainer& container )
{
	CLTANode* pListNode = PairCdrNode(pPropLists);
	if( pListNode )
	{
		const uint32 nNumPropLists = pListNode->GetNumElements();
		for( uint32 i = 0; i < nNumPropLists; i++ )
		{
			LoadPropList( PairCdrNode(pListNode->GetElement(i)), container );
		}
	}
}

static void UpdatePrefabLocationsV1ToV2(CWorldNode* pNode)
{
	//bail if not a valid node
	if(!pNode)
		return;

	//update if it is a prefab
	if(pNode->GetType() == Node_PrefabRef)
	{
		//we need to get the orientation to rotate the offset by
		LTMatrix mObjTrans;
		gr_SetupMatrixEuler(pNode->GetOr(), mObjTrans.m);

		CPrefabRef* pRef = (CPrefabRef*)pNode;
		pNode->SetPos(pNode->GetPos() - mObjTrans * pRef->GetPrefabCenter());
	}

	//recurse on the children
	GPOS ChildPos = pNode->m_Children;
	while(ChildPos)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(ChildPos);
		UpdatePrefabLocationsV1ToV2(pChild);
	}
}
//called after a level is loaded and set up to update any version incompatibilities.
bool CEditRegion::PostLoadUpdateVersion(uint32 nVersion, bool& bModified)
{
	uint32 nFinalVersion = nVersion;
	if(nFinalVersion == 1)
	{
		//the difference between 1 and 2 is the prefab locations were offset
		UpdatePrefabLocationsV1ToV2(GetRootNode());
		nFinalVersion = 2;
	}
	bModified = (nFinalVersion != nVersion);
	return (nFinalVersion == REGION_LTA_VERSION) ? TRUE : FALSE;
}
RegionLoadStatus CEditRegion::LoadLTA(const char* filename, CEditProjectMgr* pProject, uint32& nFileVersion )
{
	RegionLoadStatus	status = REGIONLOAD_INVALIDFILE;
	Term();
	m_LoadErrorCode = -1;
	//default the version to version 1
	nFileVersion = 1;
	CLTAReader Reader;
	CLTALoadOnlyAlloc Allocator(1024 * 512);
	if(Reader.Open(filename, CLTAUtil::IsFileCompressed(filename))) 
	{
		//------------------------------
		// let's start with the header
		CLTANode* pHeader = CLTANodeReader::LoadNode(&Reader, "header", &Allocator);
		if(pHeader)
		{
			CLTANodeIterator NodeIter(pHeader);
			CLTANode* pInfoString = NodeIter.FindNextList("infostring");
			m_pInfoString = m_pStringHolder->AddString((char*)
								PairCdr(pInfoString));
			//now load in the file version
			CLTANodeIterator VersionIter(pHeader);
			CLTANode* pVersionString = VersionIter.FindNextList("versioncode");
			if(pVersionString && pVersionString->IsList()  && (pVersionString->GetNumElements() >= 2))
			{
				nFileVersion = atoi(PairCdr(pVersionString));			
			}
		}
		//clean up that block
		pHeader = NULL;
		Allocator.FreeAllMemory();
		//--------------------------------
		//Load in the polyhedron list
		CLTANode* pPolyhedronList = CLTANodeReader::LoadNode(&Reader, "polyhedronlist", &Allocator);
		if(pPolyhedronList)
		{
			CLTANode* pPolyhedronListHead = pPolyhedronList->GetElement(1);
			//start out at 1 to skip over the name element
			for(uint32 nCurrPoly = 0; nCurrPoly < pPolyhedronListHead->GetNumElements(); nCurrPoly++)
			{
				CLTANode* pPolyhedron = pPolyhedronListHead->GetElement(nCurrPoly);
				//see if there are any more polyhedrons
				ASSERT(pPolyhedron);

				CEditBrush *pBrush = new CEditBrush;
				m_QuickBrushIndexer.Push(pBrush);
				AddBrush(pBrush);
				
				if( !pBrush->LoadLTA(pPolyhedron->GetElement(1), m_pStringHolder) )
				{
					m_LoadErrorCode = 1;
					break;
				}
			}
			
			//clean up the list of polyhedrons
			pPolyhedronList		= NULL;
			pPolyhedronListHead = NULL;
		}
		else
		{
			//missed it, need to start over at the beginning of the file
			Reader.Close();
			Reader.Open(filename, CLTAUtil::IsFileCompressed(filename));
		}

		//clean up
		pPolyhedronList = NULL;
		Allocator.FreeAllMemory();


		//--------------------------------
		// let's do the globablproplist

		{
			g_loadPropListContainer.Init();

			//get the main list of global properties
			CLTANode* pPropList = CLTANodeReader::LoadNode(&Reader, "globalproplist", &Allocator);






			//make sure we found it
			if(pPropList)
			{
				//okay, not point to the head of the list we will use
				CLTANode* pPropListHead = pPropList->GetElement(1);
				ASSERT(pPropListHead);

				//now run through and load in every property

				for(uint32 nCurrProp = 0; nCurrProp < pPropListHead->GetNumElements(); nCurrProp++)
				{		
					CLTANode* pProp = pPropListHead->GetElement(nCurrProp);

					//see if we hit the end
					if(pProp == NULL)
					{
						break;
					}

					LoadPropList(pProp->GetElement(1), g_loadPropListContainer );
				}

				//clear out the global lists
				pPropList		= NULL;
				pPropListHead	= NULL;
			}

			pPropList = NULL;
			Allocator.FreeAllMemory();

		}


		//-------------------------------
		// let's do the nodehierarchy
		
		//reset the file
		Reader.Close();
		Reader.Open(filename, CLTAUtil::IsFileCompressed(filename));

		CLTANode* pNodehierarchy = CLTANodeReader::LoadNode(&Reader, "nodehierarchy", &Allocator);
		if( pNodehierarchy )
		{
			CLTANodeIterator NodeIter(pNodehierarchy);

			if( !RecurseAndLoadNodeLTA(	NodeIter.FindNextList("worldnode" ),
										&m_RootNode, 
										pProject) )
			{
				Term();
				return REGIONLOAD_INVALIDFILE;
			}

			pNodehierarchy = NULL;
		}
		else
		{
			//missed it, need to reset the file
			Reader.Close();
			Reader.Open(filename, CLTAUtil::IsFileCompressed(filename));
		}

		g_loadPropListContainer.UnloadFromMemory();

		//clean up the nodes
		pNodehierarchy = NULL;
		Allocator.FreeAllMemory();


		//----------------------------------
		// Load the navigator positions
		
		CLTANode* pNavigatorposList = CLTANodeReader::LoadNode(&Reader, "navigatorposlist", &Allocator);
		if( pNavigatorposList )
		{
			m_NavigatorPosArray.LoadLTA( PairCdrNode(pNavigatorposList) );
			pNavigatorposList = NULL;
		}

		//clean up the nodes
		pNavigatorposList = NULL;
		Allocator.FreeAllMemory();

		m_RootNode.m_Flags |= NODEFLAG_WORLDROOT;
		// Update stuff.
		status = REGIONLOAD_OK;
	}
	
	Reader.Close();
	
	m_QuickBrushIndexer.Term();	

	CleanupGeometry(m_Brushes);

	return status;
}

void CEditRegion::SaveHeaderLTA(CLTAFile* pFile, uint32 level, uint32 versionCode)
{
	PrependTabs(pFile, level );
	pFile->WriteStr("( header (");
		PrependTabs(pFile, level+1 );
		pFile->WriteStrF("( versioncode %d )", versionCode );
		if( strlen(m_pInfoString) )
		{
			PrependTabs(pFile, level+1 );
			pFile->WriteStrF("( infostring \"%s\" )", m_pInfoString );
		}
	PrependTabs(pFile, level );
	pFile->WriteStr(") )");
}

void CEditRegion::SaveLTA(CLTAFile* pFile )
{
	uint32			i;
	
	// The files that are used come first, so tools do not have to read the whole level
	SaveDependenciesLTA(pFile);
	
	pFile->WriteStr("\n( world" );
	
	SaveHeaderLTA(pFile, 1, REGION_LTA_VERSION );
	
	// Give the brushes indices.
	i=0;
	for(TEditBrushList::iterator itIndex = m_Brushes.begin(); itIndex != m_Brushes.end(); ++itIndex)
	{
		(*itIndex)->m_RegionBrushIndex = i++;
	}

	PrependTabs(pFile, 1);
	pFile->WriteStr("( polyhedronlist (" );
		for(TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
		   (*it)->SaveLTA(pFile, 2);
	PrependTabs(pFile, 1);
	pFile->WriteStr(") )" );

	PrependTabs(pFile, 1);
	g_propListContainer.Init();
	pFile->WriteStr("( nodehierarchy " );
		RecurseAndSaveNodeLTA( pFile, &m_RootNode,2);
	PrependTabs(pFile, 1);

	pFile->WriteStr(")" );

	g_propListContainer.SaveLTA( pFile, 1 );
	// g_propListContainer.UnloadFromMemory();

	// Save the navigator positions	
	m_NavigatorPosArray.SaveLTA(pFile, 1);

	pFile->WriteStr("\n)");
}		

BOOL LoadNodePropertiesLTA(CLTANode* pParseNode,		CWorldNode *pNode, 
						   CPropListContainer& container, CEditProjectMgr* pProject	 )
{
	pNode->SetClassName(PairCdr( CLTAUtil::ShallowFindList(pParseNode, "name" ) ));
	uint32 propID = GetUint32(PairCdrNode(CLTAUtil::ShallowFindList(pParseNode, "propid")));

	pNode->m_PropList.Term();

	CPropList* propList = container.GetElem(propID);

	for( uint32 i = 0; i < propList->m_Props.GetSize(); i++ )
	{
		CBaseProp *pProp = CreatePropFromCode(propList->m_Props[i]->m_Type, propList->m_Props[i]->GetName());
		if( pProp )
		{
			pProp->m_PropFlags = propList->m_Props[i]->m_PropFlags;
			pProp->Copy(propList->m_Props[i]);
			
			#ifdef DIRECTEDITOR_BUILD
				if ( pProject )
				{
					// Associate the PropDef

					ClassDef* pClassDef = pProject->FindClassDef(pNode->GetClassName());
					if ( pClassDef )
					{
						CMoArray<PropDef*> *pPropList;
						if(pPropList = pProject->GetClassDefProps(pClassDef))
						{
							pProp->m_pPropDef = pProject->FindPropInList(*pPropList, pProp->m_Name);
						}
					}
				}
			#endif
				pNode->m_PropList.m_Props.Append( pProp );	
			
			#ifdef DIRECTEDITOR_BUILD
				//we need to give the object a chance to react to the change but don't send the chage to the game code...
				pNode->OnPropertyChanged(pProp, false, NULL);
			#endif
		}
	}

	return TRUE;
}





















































































































BOOL CEditRegion::RecurseAndLoadNodeLTA( CLTANode* pParseNode, CWorldNode *pNode, CEditProjectMgr* pProject )
{
	if(!LoadNodePropertiesLTA(CLTAUtil::ShallowFindList(pParseNode, "properties" ), pNode, 
								g_loadPropListContainer, pProject ))
	{
		m_LoadErrorCode = 5;
		return FALSE;
	}

	//now if this is an object, we need to add this object (it needs to wait until down
	//here because it uses the class name)
	if(pNode->GetType() == Node_Object)
	{
		AddObject(pNode->AsObject());
	}
	
	CLTANode* pFlagNode = PairCdrNode(CLTAUtil::ShallowFindList(pParseNode, "flags"));
	if( pFlagNode )
	{
		uint32 listSize = pFlagNode->GetNumElements();
		for( uint32 flagIndex = 0; flagIndex < listSize; flagIndex++ )
		{
			const char* pFlagString = pFlagNode->GetElement(flagIndex)->GetValue();
			if( LTStrEquals(pFlagString,"selected") )
				pNode->m_Flags |= NODEFLAG_SELECTED;
			else if( LTStrEquals(pFlagString,"hidden") )
				pNode->m_Flags |= NODEFLAG_HIDDEN;
			else if( LTStrEquals(pFlagString,"frozen") )
				pNode->m_Flags |= NODEFLAG_FROZEN;
			else if( LTStrEquals(pFlagString,"path") )
				pNode->m_Flags |= NODEFLAG_PATH;
			else if( LTStrEquals(pFlagString,"worldroot") )
				pNode->m_Flags |= NODEFLAG_WORLDROOT;
			else if( LTStrEquals(pFlagString,"expanded") )
				pNode->m_Flags |= NODEFLAG_EXPANDED;
		}
	}

	if (pNode->GetType() == Node_Null)
	{
		CLTANode* pLabelName = PairCdrNode(CLTAUtil::ShallowFindList(pParseNode, "label"));
		if(pLabelName)
		{
			pNode->SetNodeLabel(GetString(pLabelName));
		}
	}
	
	if(pNode->IsFlagSet(NODEFLAG_SELECTED))
		SelectNode( pNode );
     
	if(pNode->IsFlagSet(NODEFLAG_PATH))
		AddNodeToPath(pNode);

	CWorldNode *pChild;
	CLTANode* pChildListNode = PairCdrNode(CLTAUtil::ShallowFindList(pParseNode, "childlist") );
	uint32 nChildren = pChildListNode ? pChildListNode->GetNumElements() : 0;

	for( uint32 i=0; i < nChildren; i++ )
	{
		//the current child
		CLTANode* pCurrChild = pChildListNode->GetElement(i);

		const char* pNodeType = PairCdr(pCurrChild->GetElement(1));
	
		if( LTStrEquals(pNodeType, "null" ) )
		{
			pChild = new CWorldNode;
		}
		else if( LTStrEquals(pNodeType, "brush" ) )
		{
			uint32 index = GetUint32(PairCdrNode(pCurrChild->GetElement(2)));
			ASSERT( index != BAD_INDEX );
			if(index >= m_Brushes.size())
			{
				m_LoadErrorCode = 3;
				return FALSE;
			}
			pChild = m_QuickBrushIndexer[index];
		}
		else if( LTStrEquals(pNodeType, "object" ) )
		{
			pChild = new CBaseEditObj;
		}
		else if( LTStrEquals(pNodeType, "prefabref" ) )
		{
			std::string sFilename = PairCdrNode(pCurrChild->GetElement(2))->GetValue(); // prefabfile
			const char *pName = PairCdrNode(pCurrChild->GetElement(3))->GetValue(); // prefabname

			if (CLTAUtil::IsFileCompressed(sFilename.c_str()))
			{
				CResExtUtil::SetFileExtension(sFilename, RESEXT_WORLD_COMPRESSED);
			}
			else
			{
				CResExtUtil::SetFileExtension(sFilename, RESEXT_WORLD_UNCOMPRESSED);
			}

			pChild = GetPrefabMgr()->CreateUnboundRef(this, pNode, sFilename.c_str(), pName);
			if (!pChild)
			{
				m_LoadErrorCode = 6;
				return FALSE;
			}
		}
		else
		{
			m_LoadErrorCode = 4;
			return FALSE;
		}

		// Note : PrefabRef objects are created pre-attached
		if( pChild->GetType() != Node_PrefabRef)
		{
			pNode->m_Children.AddTail( pChild );
			pChild->SetParent( pNode );
		}

		RecurseAndLoadNodeLTA( pCurrChild, pChild, pProject);
	}

	return TRUE;		
}

void CEditRegion::RecurseAndSaveNodeLTA( CLTAFile* pFile, CWorldNode *pNode, uint32 level )
{
	CWorldNode	*pChild;
	GPOS pos;

	PrependTabs(pFile, level );
	pFile->WriteStr("( worldnode ");

		PrependTabs(pFile, level+1);

		pFile->WriteStr("( type");
		if( pNode->m_Type == Node_Null )
			pFile->WriteStr(" null ");
		else if(pNode->m_Type == Node_Brush)
			pFile->WriteStr(" brush ");
		else if(pNode->m_Type == Node_Object)
			pFile->WriteStr(" object ");
		else if(pNode->m_Type == Node_PrefabRef)
			pFile->WriteStrF(" prefabref ");
		else
			pFile->WriteStr(" invalid ");
		pFile->WriteStr(")");
			
		if( pNode->m_Type == Node_Brush )
		{
			PrependTabs(pFile, level+1);
			pFile->WriteStrF("( brushindex %d )", pNode->AsBrush()->m_RegionBrushIndex);
		}
		else if( pNode->m_Type == Node_PrefabRef )
		{
			CPrefabRef *pPrefab = (CPrefabRef*)pNode;
			PrependTabs(pFile, level+1);
			pFile->WriteStrF("( prefabfile \"%s\" )", pPrefab->GetPrefabFilename());
			PrependTabs(pFile, level+1);
			pFile->WriteStrF("( prefabname \"%s\" )", pPrefab->GetName());
		}

		const char *lpszLabel=pNode->GetNodeLabel();
		if( lpszLabel && strlen(lpszLabel) )
		{
			PrependTabs( pFile, level + 1 );
			pFile->WriteStrF("( label \"%s\" ) ", (char *)lpszLabel );
		}

		PrependTabs(pFile, level + 1);
		pFile->WriteStrF("( nodeid %d ) ", pNode->GetUniqueID() );
		PrependTabs(pFile, level + 1);
		pFile->WriteStr("( flags ( " );
		if( pNode->IsFlagSet(NODEFLAG_SELECTED) )
			pFile->WriteStr("selected " );
		if( pNode->IsFlagSet(NODEFLAG_HIDDEN) )
			pFile->WriteStr("hidden " );
		if( pNode->IsFlagSet(NODEFLAG_FROZEN) )
			pFile->WriteStr("frozen " );
		if( pNode->IsFlagSet(NODEFLAG_PATH) )
			pFile->WriteStr("path " );
		if( pNode->IsFlagSet(NODEFLAG_WORLDROOT) )
			pFile->WriteStr("worldroot " );
		if( pNode->IsFlagSet(NODEFLAG_EXPANDED) )
			pFile->WriteStr("expanded " );
		pFile->WriteStr(") ) ");
		
		SaveNodePropertiesLTA(pFile, pNode, level+1);

		if( pNode->m_Children.GetSize() )
		{
			PrependTabs(pFile, level + 1);
			pFile->WriteStr("( childlist ( " );
				for(pos=pNode->m_Children; pos; )
				{
					pChild = pNode->m_Children.GetNext(pos);
					RecurseAndSaveNodeLTA(pFile, pChild, level+2);
				}
			PrependTabs(pFile, level + 1);
			pFile->WriteStr(") )" );
		}
	PrependTabs(pFile, level);
	pFile->WriteStr(")");
}
#ifdef DIRECTEDITOR_BUILD
uint32 CEditRegion::RenameMaterial( const char *pSrcMaterialName, const char *pDestMaterialName )
{
	uint32 nRenamed = 0;

	for( TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it )
	{
		CEditBrush *pBrush = *it;

		for( uint32 i=0; i < pBrush->m_Polies; i++ )
		{
			CEditPoly *pPoly = pBrush->m_Polies[i];

			if( pPoly->m_pMaterial && (LTStrICmp(pPoly->m_pMaterial, pSrcMaterialName) == 0) )
			{
				pPoly->SetMaterial( m_pStringHolder->AddString(pDestMaterialName) );
				++nRenamed;
			}
		}
	}

	return nRenamed;
}
#endif
CWorldNode* CEditRegion::CheckNodes(CWorldNode *pRoot)
{
	uint32 i;
	CBaseProp *pProp;
	GPOS pos;
	CWorldNode *pNode;
	int nChildrenIterated;


	if(!pRoot)
	{
		pRoot = GetRootNode();
	}

	// Check the props.
	for(i=0; i < pRoot->m_PropList.m_Props; i++)
	{
		pProp = pRoot->m_PropList.m_Props[i];

		if((uint32)pProp->m_Type >= LT_NUM_PROPERTYTYPES)
			return pRoot;
	}

	nChildrenIterated = 0;
	for(pos=pRoot->m_Children; pos; )
	{
		pNode = CheckNodes(pRoot->m_Children.GetNext(pos));
		if(pNode)
			return pNode;

		++nChildrenIterated;
	}

	if(nChildrenIterated == (int)pRoot->m_Children.GetSize())
		return NULL;
	else
		return pRoot;
}

uint32 CEditRegion::GetTotalNumPolies()
{
	uint32 ret=0;
	
	for(TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
		ret += (*it)->m_Polies.GetSize();

	return ret;
}

uint32 CEditRegion::GetTotalNumPoints()
{
	uint32 ret=0;
	
	for(TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
		ret += (*it)->m_Points.GetSize();

	return ret;
}

uint32 CEditRegion::NumBrushSelections()
{
	uint32			i;
	uint32			num=0;

	for(i=0; i < m_Selections; i++)
		if(m_Selections[i]->GetType() == Node_Brush)
			++num;

	return num;
}

void CEditRegion::CleanupGeometry(TEditBrushList& Brushes)
{
	RemoveDuplicatePoints(Brushes);
	FixInaccurateGeometry(Brushes);
	UpdatePlanes(Brushes);
}

// Remove invalid point references in polygons and remove invalid polygons
void CEditRegion::RemoveCollinearVertices(TEditBrushList& Brushes)
{
	for(TEditBrushList::iterator it = Brushes.begin(); it != Brushes.end(); ++it)
	{
		CEditBrush *pBrush = *it;

		uint32 nCurrPoly = 0;
		while( nCurrPoly < pBrush->m_Polies )
		{
			CEditPoly *pPoly = pBrush->m_Polies[nCurrPoly];

			// Remove the vertices.
			pPoly->RemoveCollinearVertices();
			
			// Remove it if it went bad.
			if( pPoly->NumVerts() < 3 )
			{
				delete pPoly;
				pBrush->m_Polies.Remove( nCurrPoly );
			}
			else
			{
				nCurrPoly++;
			}
		}
	}
}

void CEditRegion::RemoveDuplicatePoints(TEditBrushList& Brushes)
{
	for(TEditBrushList::iterator it = Brushes.begin(); it != Brushes.end(); ++it)
	{
		(*it)->RemoveDuplicatePoints(0.1f);
	}
}

static float SnapFloat(float fValue, float fThreshold)
{
	int iSnapInt = (int)(fValue + ((fValue < 0.0f) ? -fThreshold : fThreshold));
	if (fabs(fValue - iSnapInt) < fThreshold)
		return (float)iSnapInt;
	else
		return fValue;
}

// Snaps the vertices of a brush to integer values based on a threshold
void CEditRegion::FixInaccurateGeometry(TEditBrushList& Brushes, float fThreshold)
{
	uint32			i;
	CEditBrush		*pBrush;

	for(TEditBrushList::iterator it = Brushes.begin(); it != Brushes.end(); ++it)
	{
		pBrush = *it;

		for( i = 0; i < pBrush->m_Points.GetSize(); i++)
		{
			CVector vPoint = pBrush->m_Points[i];
			if (vPoint.x != (int32)vPoint.x)
				vPoint.x = SnapFloat(vPoint.x, fThreshold);
			if (vPoint.y != (int32)vPoint.y)
				vPoint.y = SnapFloat(vPoint.y, fThreshold);
			if (vPoint.z != (int32)vPoint.z) 
				vPoint.z = SnapFloat(vPoint.z, fThreshold);
			pBrush->m_Points[i] = vPoint;
		}
	}
}

void CEditRegion::CopyRegion( CEditRegion *pOther )
{
	m_pStringHolder = pOther->m_pStringHolder;

	m_Brushes.reserve( m_Brushes.size() + pOther->m_Brushes.size() );

	for( TEditBrushList::iterator it = pOther->m_Brushes.begin(); it != pOther->m_Brushes.end(); ++it )
	{
		CEditBrush *pBrush = new CEditBrush;

		pBrush->CopyEditBrush( *it );
		m_Brushes.push_back( pBrush );
	}
}

void CEditRegion::RemoveUnusedBrushes()
{
	// The brushes are removed from the list when they are destroyed, so find them first
	TEditBrushList UnusedBrushes;

	for(TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
	{
		CEditBrush *pBrush = *it;

		if(pBrush->m_Polies.GetSize() == 0)
			UnusedBrushes.push_back(pBrush);
	}

	while(!UnusedBrushes.empty())
	{
		no_DestroyNode(this, UnusedBrushes.back(), FALSE);
		UnusedBrushes.pop_back();
	}
}

// The names in the string holder are only stored once, polygons with the same
// material have to point to the same name.
void CEditRegion::UpdateMaterialStrings()
{
	for( TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it )
	{
		CEditBrush *pBrush = *it;

		for( uint32 i=0; i < pBrush->m_Polies; i++ )
		{
			CEditPoly *pPoly = pBrush->m_Polies[i];

			if( pPoly->m_pMaterial )
			{
				char *pMaterial = m_pStringHolder->AddString( pPoly->m_pMaterial );

				if( pMaterial != pPoly->m_pMaterial )
					pPoly->SetMaterial( pMaterial );
			}
		}
	}
}

void CEditRegion::UpdatePlanes(TEditBrushList& Brushes)
{
	for(TEditBrushList::iterator it = Brushes.begin(); it != Brushes.end(); ++it)
	{
		CEditBrush *pBrush = *it;

		//have the brush update its planes
		if(pBrush)
		{
			pBrush->UpdatePlanes();
		}
	}
}

void CEditRegion::GetBoxIntersectBrushes( CEditBrush *pBrush, CMoArray<CEditBrush*> &intersects )
{
	intersects.SetSize( 0 );
	intersects.SetCacheSize( 100 );

	CBoundingBox Box = pBrush->CalcBoundingBox();

	for( TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it )
	{
		CEditBrush *pOther = *it;

		if( pOther == pBrush )
			continue;

		if( Box.Intersects( pOther->CalcBoundingBox() ) )
			intersects.Append( pOther );
	}
}

/************************************************************************/
// This function takes a world node and adds it and its children nodes
// to an array.  It is useful if you want to work with a flattened array
// of nodes rather than a tree of nodes.
void CEditRegion::FlattenTreeToArray(CWorldNode *pRoot, CMoArray<CWorldNode*> &array)
{
	// Add the root node to the array
	array.Append(pRoot);

	// Add the children	
	GPOS pos=pRoot->m_Children;
	while (pos)
	{
		// Get the child node
		CWorldNode *pChild=pRoot->m_Children.GetNext(pos);

		// Recurse into the child node
		FlattenTreeToArray(pChild, array);
	}
}

/************************************************************************/
// Offset (move them in the world) the selected nodes by a vector
void CEditRegion::OffsetSelectedNodes(CVector vOffset)
{
	// Go through each selection and offset them in the world
	uint32 i;
	for (i=0; i < GetNumSelections(); i++)
	{
		// Get the selection
		CWorldNode *pSelection=GetSelection(i);

		// Switch on the type
		switch (pSelection->GetType())
		{
		case Node_Brush:
			{
				// Get the brush pointer...
				CEditBrush *pBrush = pSelection->AsBrush();
				ASSERT(pBrush);

				// Calculate the new position
				CVector vPosition=pBrush->GetUpperLeftCornerPos()+vOffset;

				// Move the brush
				pBrush->MoveBrush(vPosition);
				break;
			}
		case Node_Object:
		case Node_PrefabRef:
			{
				// Calculate the new position
				CVector vPosition=pSelection->GetUpperLeftCornerPos()+vOffset;

				// Move the object
				pSelection->SetPos(vPosition);
				break;
			}
		}
	}

}

// Scale everything in the region by a scaling factor
void CEditRegion::ScaleBy(float fScaleFactor)
{
	uint32 iLoop;

	// Scale all of the brushes
	for(TEditBrushList::iterator it = m_Brushes.begin(); it != m_Brushes.end(); ++it)
	{
		CEditBrush *pBrush = *it;

		// Scale all of the points around the origin
		for(iLoop = 0; iLoop < pBrush->m_Points; iLoop++)
			pBrush->m_Points[iLoop] *= fScaleFactor;
	
		// Update the bounding box
		pBrush->UpdateBoundingInfo();

		// Update the polies of the brush
		for(iLoop = 0; iLoop < pBrush->m_Polies; iLoop++)
		{
			CEditPoly *pPoly = pBrush->m_Polies[iLoop];
			// Scale the texture, too..
			for(uint32 nCurrTex = 0; nCurrTex < CEditPoly::NUM_MAPPINGS; nCurrTex++)
			{
				CTexturedPlane& Texture = pPoly->GetMapping(nCurrTex);
				pPoly->SetTextureSpace(nCurrTex, Texture.GetO() * fScaleFactor, Texture.GetP() / fScaleFactor, Texture.GetQ() / fScaleFactor);
			}
			pPoly->UpdatePlane();
		}
	}

	// Scale the objects
	for(iLoop = 0; iLoop < m_Objects.GetSize(); iLoop++)
	{
		CBaseEditObj *pObject = m_Objects[iLoop];

		// Scale any dimension, distance, or radius properties 
		for(uint32 iPropLoop = 0; iPropLoop < pObject->m_PropList.GetSize(); iPropLoop++)
		{
			CBaseProp *pProp = pObject->m_PropList.GetAt(iPropLoop);

			// Handle a dimension or vector distance property
			if ((pProp->GetFlags() & (PF_DIMS | PF_LOCALDIMS | PF_DISTANCE)) && (pProp->m_Type == LT_PT_VECTOR))
			{
				((CVectorProp *)pProp)->m_Vector *= fScaleFactor;
#ifdef DIRECTEDITOR_BUILD
				pObject->OnPropertyChanged(pProp, true, NULL);
#endif
			}

			// Handle a radius or scalar distance property
			else if ((pProp->GetFlags() & (PF_RADIUS | PF_FOVFARZ | PF_FOVNEARZ | PF_DISTANCE)) && (pProp->m_Type == LT_PT_REAL))
			{
				((CRealProp *)pProp)->m_Value *= fScaleFactor;
#ifdef DIRECTEDITOR_BUILD
				pObject->OnPropertyChanged(pProp, true, NULL);
#endif
			}
			// Otherwise, it's an unknown property and we can't chance trying to scale it...
		}
	}
}

CBaseEditObj* CEditRegion::GetFirstSelectedObject()
{
	for( uint32 i=0; i < m_Selections; i++ )
	{
		if(m_Selections[i]->GetType() == Node_Object)
		{
			return m_Selections[i]->AsObject();
		}
	}

	return NULL;
}

void CEditRegion::DoSelectionOperation( CWorldNode *pNode, BOOL bMultiSelect, BOOL bDoSubtree )
{
	if( pNode->IsFlagSet(NODEFLAG_SELECTED) )
	{
		// Unselect everything.
		if( !bMultiSelect )
			ClearSelections();

		if( bDoSubtree )
			RecurseAndUnselect( pNode );
		else
			UnselectNode( pNode );
	}
	else
	{
		// Select everything.
		if( !bMultiSelect )
			ClearSelections();

		if( bDoSubtree )
		{
			bool bFrozenReported = false;
			RecurseAndSelect( pNode, bFrozenReported );
		}
		else
			SelectNode( pNode );
	}
}
void CEditRegion::RecurseAndSelect( CWorldNode *pNode, bool& bFrozenReported, BOOL bUpdateSelectionArray )
{
#ifdef DIRECTEDITOR_BUILD
	// Frozen nodes can't be selected, tell that once
	if(!bFrozenReported && pNode->IsFlagSet(NODEFLAG_FROZEN))
	{
		ShowMessageBox(NULL, MB_ICONEXCLAMATION, IDS_SELECT_FROZEN_CAPTION, IDS_SELECT_FROZEN_TEXT);
		bFrozenReported = true;
	}
#endif
	SelectNode( pNode, bUpdateSelectionArray );

	GPOS pos;
	for(pos=pNode->m_Children; pos; )
		RecurseAndSelect(pNode->m_Children.GetNext(pos), bFrozenReported, bUpdateSelectionArray);
}

void CEditRegion::RecurseAndUnselect( CWorldNode *pNode, BOOL bUpdateSelectionArray )
{
	GPOS pos;
	
	UnselectNode( pNode, bUpdateSelectionArray );

	for(pos=pNode->m_Children; pos; )
		RecurseAndUnselect(pNode->m_Children.GetNext(pos), bUpdateSelectionArray);
}

void CEditRegion::RecurseAndInverseSelect( CWorldNode *pNode, BOOL bUpdateSelectionArray )
{		
	// Check to see if the node is selected
	if (pNode->IsFlagSet(NODEFLAG_SELECTED))
	{
		// Unselect the node
		UnselectNode(pNode, bUpdateSelectionArray);
	}
	else
	{
		// Select the node
		SelectNode(pNode, bUpdateSelectionArray);
	}

	GPOS pos;
	for(pos=pNode->m_Children; pos; )
		RecurseAndInverseSelect(pNode->m_Children.GetNext(pos), bUpdateSelectionArray);
}

void CEditRegion::RecurseAndInverseHide( CWorldNode *pNode )
{
	// Check to see if the node is selected
	if (!pNode->IsFlagSet(NODEFLAG_SELECTED))
	{
#ifdef DIRECTEDITOR_BUILD
		pNode->HideNode();
#endif
	}
	
	// Recurse through the children
	GPOS pos=pNode->m_Children;
	while (pos)
	{
		RecurseAndInverseHide(pNode->m_Children.GetNext(pos));
	}
}

void CEditRegion::RecurseAndInverseUnhide( CWorldNode *pNode )
{
	// Check to see if the node is selected
	if (!pNode->IsFlagSet(NODEFLAG_SELECTED))
	{		
#ifdef DIRECTEDITOR_BUILD
		pNode->ShowNode();
#endif
	}
	
	// Recurse through the children
	GPOS pos=pNode->m_Children;
	while (pos)
	{
		RecurseAndInverseUnhide(pNode->m_Children.GetNext(pos));
	}
}















































void CEditRegion::SelectNode( CWorldNode *pNode, BOOL bUpdateSelectionArray )
{
	//sanity check


	ASSERT(pNode);

	//don't bother to atempt to select a frozen node
	if(pNode->IsFlagSet(NODEFLAG_FROZEN))
	{
		return;
	}

	// Determine if the selection array should be used
	if (bUpdateSelectionArray)
	{
		// Find the selection
		uint32	index = m_Selections.FindElement( pNode );
		if( index == BAD_INDEX )
		{
			// Update the node flag
			pNode->EnableFlag(NODEFLAG_SELECTED);	

			// Add the selection to the selection array
			m_Selections.Append( pNode );
#ifdef DIRECTEDITOR_BUILD
			GetNodeView( )->UpdateNodeImage( pNode, FALSE );
#endif
		}
	}
	else
	{
		// Just update the node flag
		pNode->EnableFlag(NODEFLAG_SELECTED);		
#ifdef DIRECTEDITOR_BUILD
		GetNodeView( )->UpdateNodeImage( pNode, FALSE );
#endif
	}
}

void CEditRegion::UnselectNode( CWorldNode *pNode, BOOL bUpdateSelectionArray )
{
	if(!pNode->IsFlagSet(NODEFLAG_SELECTED))
		return;

	// Determine if the selection array should be used
	if (bUpdateSelectionArray)
	{
		// Find the selection
		uint32	index = m_Selections.FindElement( pNode );
		if( index != BAD_INDEX )
		{
			// Update the node flag
			pNode->ClearFlag(NODEFLAG_SELECTED);	

			// Add the selection to the selection array
			m_Selections.Remove( index );
#ifdef DIRECTEDITOR_BUILD
			GetNodeView( )->UpdateNodeImage( pNode, FALSE );
#endif
		}
	}
	else
	{
		// Just update the node flag
		pNode->ClearFlag(NODEFLAG_SELECTED);	
#ifdef DIRECTEDITOR_BUILD
		GetNodeView( )->UpdateNodeImage( pNode, FALSE );
#endif
	}
}

void CEditRegion::FreezeNode( CWorldNode *pNode, bool bFreeze, bool bDeselect, bool bRecurse )
{
	if(!pNode)
		return;

	//we can't freeze selected nodes, so unselect
	if(bFreeze && bDeselect && pNode->IsFlagSet(NODEFLAG_SELECTED))
	{
		UnselectNode(pNode);
	}

	//we can now unfreeze this node
	pNode->SetFlag(NODEFLAG_FROZEN, bFreeze);

	//see if we need to recurse
	if(bRecurse)
	{
		GPOS ChildPos = pNode->m_Children;

		while(ChildPos)
		{
			FreezeNode(pNode->m_Children.GetNext(ChildPos), bFreeze, bDeselect, bRecurse);
		}
	}
}

void CEditRegion::UpdateSelectionArray()
{
	// Clear the selection array
	m_Selections.SetSize(0);

	// Build the selection array
	RecurseUpdateSelectionArray(GetRootNode());
}









BOOL CEditRegion::GenerateUniqueNameForNode(CWorldNode *pNode)
{
	// Get the object name
	const char *nodeName=pNode->GetName();
	ASSERT(nodeName);	

	// Nothing to do if no other node has the name
	if (!RecurseAndFindOtherNodeByName(&m_RootNode, nodeName, pNode, true))
		return TRUE;

	// Get the length of the name string
	int nNameLength=(nodeName) ? strlen(nodeName) : 0;

	// Here is a sample name:  Trigger441
	//                                 ^- Numeric component

	// Get the numeric component of the name
	int nIndex=nNameLength-1;
	while (nIndex >= 0 && isdigit(nodeName[nIndex]))
	{
		nIndex--;
	}

	// The first digit
	nIndex++;

	// Get the number as an integer
	int nObjectNumber=atoi(nodeName+nIndex);

	// Get the non-number portion of the string
	const int bufferSize=128;

	char lpszNonNumber[bufferSize];
	LTStrCpy(lpszNonNumber, nodeName, LTARRAYSIZE(lpszNonNumber));
	lpszNonNumber[LTMIN(bufferSize-1, nIndex)]='\0';

	// Build the new name, incrementing the number component until
	// the name is unique.
	char lpszNewName[256];
	LTSNPrintF(lpszNewName, LTARRAYSIZE(lpszNewName), "%s%02d", lpszNonNumber, nObjectNumber);
	while (RecurseAndFindOtherNodeByName(&m_RootNode, lpszNewName, pNode, true))
	{
		nObjectNumber++;
		LTSNPrintF(lpszNewName, LTARRAYSIZE(lpszNewName), "%s%02d", lpszNonNumber, nObjectNumber);
	}

	// Set the name
	pNode->SetName(lpszNewName);

#ifdef DIRECTEDITOR_BUILD
	// Update the label in the node view
	GetNodeView()->UpdateTreeItemLabel(pNode);
#endif

	return TRUE;
}













#ifdef DIRECTEDITOR_BUILD
void CEditRegion::GenerateUniqueNamesForSelected(CStringArray *pOldNamesArray, CStringArray *pNewNamesArray, PreActionList *pActionList, BOOL bStoreUndoOnly)
{
	// Go through the selected objects
	int i;
	for (i=0; i < GetNumSelections(); i++)
	{
		// Get the node
		CWorldNode *pNode=GetSelection(i);

		// Check to see if the node is an object
		if ((pNode->GetType() != Node_Object) && (pNode->GetType() != Node_PrefabRef))
		{
			// Continue on to the next node
			continue;
		}
		// Check to see if there are other nodes with this name
		const char *pszName = pNode->GetName();
		bool bNeedsRename = RecurseAndFindOtherNodeByName(&m_RootNode, pszName, pNode, true) != NULL;
		if (!bNeedsRename)
		{
			// This object already has a unique name
			continue;
		}
		// Setup the undo information
		if (bStoreUndoOnly)
		{
			ASSERT(pActionList);
			pActionList->push_back(new CPreAction(ACTION_MODIFYNODE, pNode));

			// Go to the next node since we are only storing the undo information
			continue;
		}

		// Generate a unique name for the object
		CString sOriginalName;
		if (pOldNamesArray)
		{
			// Store the original name
			sOriginalName=pNode->GetName();			
		}				

		// Generate a unique name for the object
		if (GenerateUniqueNameForNode(pNode))
		{
			// Add the original name to the array
			if (pOldNamesArray)
			{
				pOldNamesArray->Add(sOriginalName);
			}

			// Add the new name to the array
			if (pNewNamesArray)
			{
				pNewNamesArray->Add(pNode->GetName());
			}
		}
	}
}

void CEditRegion::UpdateObjectsReferenceProps(BOOL bSelectedOnly, const char *lpszOldName, const char *lpszNewName,
											  CStringArray *pPropertyNameArray, CStringArray *pOriginalValues, CStringArray *pUpdatedValues,
											  PreActionList *pActionList, BOOL bStoreUndoOnly)
{
	int i;
	for (i=0; i < m_Objects.GetSize(); i++)
	{
		// Get the object
		CBaseEditObj *pCurrentObject=m_Objects[i];

		// Make sure that this object is selected if it needs to be
		if (bSelectedOnly && !pCurrentObject->IsFlagSet(NODEFLAG_SELECTED))
		{
			continue;
		}

		// Update the object properties
		UpdateNodeRefProps(pCurrentObject, lpszOldName, lpszNewName, pPropertyNameArray, pOriginalValues, pUpdatedValues, pActionList, bStoreUndoOnly);	
	}
}




























BOOL CEditRegion::UpdateNodeRefProps(CWorldNode *pNode, const char *lpszOldObjectName, const char *lpszNewObjectName,
									 CStringArray *pPropertyNameArray, CStringArray *pOriginalValues, CStringArray *pUpdatedValues,
									 PreActionList *pActionList, BOOL bStoreUndoOnly)
{
	// Check the parameters
	if (!pNode || !lpszOldObjectName || !lpszNewObjectName)
	{
		ASSERT(FALSE);
		return FALSE;
	}

	// Get the property list
	CPropList *pPropList=pNode->GetPropertyList();
	if (!pPropList)
	{
		ASSERT(FALSE);
		return FALSE;
	}

	// This is changed to TRUE if the object has been updated
	BOOL bUpdated=FALSE;

	// Check each property
	uint32 i;
	for (i=0; i < pPropList->GetSize(); i++)
	{
		// Get the property
		CBaseProp *pProp=pPropList->GetAt(i);

		// Check to see if the property is a string property
		// and if it contains the PF_OBJECTLINK flag.
		if (!(pProp->GetType() == LT_PT_STRING && pProp->m_PropFlags & PF_OBJECTLINK))
		{
			// Go to the next property
			continue;
		}

		// Get the string property
		CStringProp *pStringProp=(CStringProp *)pProp;
		// Compare the names
		if (LTStrCmp(pStringProp->GetString(), lpszOldObjectName) == 0)
		{			
			// Check to see if we should only be storing undo information
			if (bStoreUndoOnly)
			{
				ASSERT(pActionList);
				pActionList->push_back(new CPreAction(ACTION_MODIFYNODE, pNode));

				// The undo information has been stored and the property values
				// don't actually change.
				return TRUE;
			}

			// Add the report information for the property name
			if (pPropertyNameArray)
			{
				CString sString;
				sString.Format("%s::%s", pNode->GetName(), pStringProp->GetName());
				pPropertyNameArray->Add(sString);
			}

			// Add the report information for the original property value
			if (pOriginalValues)
			{
				pOriginalValues->Add(pStringProp->GetString());
			}
			
			// Update the string property with the new name
			pStringProp->SetString(lpszNewObjectName);

			// Add the report information for the updated property value
			if (pUpdatedValues)
			{
				pUpdatedValues->Add(pStringProp->GetString());
			}

			// Set the update flag
			bUpdated=TRUE;
		}
	}

	// Return whether or not the object was updated
	return bUpdated;
}
#endif
void CEditRegion::RecurseUpdateSelectionArray(CWorldNode *pParentNode)
{
	// Check to see if this node is selected
	if (pParentNode->IsFlagSet(NODEFLAG_SELECTED))
	{
		// Add the node to the selection array
		m_Selections.Append(pParentNode);
	}

	// Update all of the children
	GPOS pos=pParentNode->m_Children;
	while (pos)
	{
		RecurseUpdateSelectionArray(pParentNode->m_Children.GetNext(pos));
	}	
}

CWorldNode* CEditRegion::AddNullNode( CWorldNode *pParentNode, const char* pszName )
{
	if( !pParentNode )
		pParentNode = &m_RootNode;

	CWorldNode *pNode = new CWorldNode;
	if( !pNode )
		return NULL;

	pNode->SetParent( pParentNode );

	// Show it at the end of the list
	pParentNode->m_Children.AddTail( pNode );

	pNode->SetNodeLabel( pszName );

#ifdef DIRECTEDITOR_BUILD
	GetNodeView( )->AddNode( pNode );
#endif

	return pNode;
}

void CEditRegion::AddNodeToRoot( CWorldNode *pNode )
{
	no_AttachNode(this, pNode, &m_RootNode);
}

void CEditRegion::AttachNode( CWorldNode *pChild, CWorldNode *pParent )
{
	no_AttachNode(this, pChild, pParent);
}

void CEditRegion::ClearSelections()
{
	for( uint32 i=0; i < m_Selections; i++ )
		m_Selections[i]->ClearFlag(NODEFLAG_SELECTED);

	m_Selections.SetSize(0);

#ifdef DIRECTEDITOR_BUILD
	if( this == GetNodeView( )->GetDoc( )->GetRegion( ))
		GetNodeView( )->UpdateNodeImage( GetRootNode( ));
#endif
}

void CEditRegion::ClearPathNodes()
{
	for( uint32 i=0; i < m_PathNodes.GetSize(); i++ )
		m_PathNodes[i]->ClearFlag(NODEFLAG_PATH);

	m_PathNodes.SetSize(0);

#ifdef DIRECTEDITOR_BUILD
	if( this == GetNodeView( )->GetDoc( )->GetRegion( ))
		GetNodeView( )->UpdateNodeImage( GetRootNode( ));
#endif
}

CWorldNode* CEditRegion::FindNodeByID(uint32 id)
{
	return RecurseAndFindNodeByID(GetRootNode(), id);
}

CWorldNode* CEditRegion::FindNodeByName(const char *pName, CWorldNode *pIgnore, bool bIgnoreBrushes)
{
	return RecurseAndFindOtherNodeByName(GetRootNode(), pName, pIgnore, bIgnoreBrushes);
}

uint32 CEditRegion::FindObjectsByName(const char *pName, bool bSearchPrefabs, CBaseEditObj **objectList, uint32 maxObjects)
{
	uint32 nFound = 0;

	// The name of an object in a prefab is made of the names of the prefabs it is in
	// and its own name, separated by dots
	if(bSearchPrefabs)
	{
		CString sName(pName);

		int nDot = sName.Find('.', 0);
		while(nDot != -1)
		{
			CString sPart = sName.Left(nDot);

			CWorldNode *pNode = FindNodeByName(sPart, NULL, true);
			if(pNode && (pNode->GetType() == Node_PrefabRef))
			{
				sPart = sName.Right(LTStrLen(pName) - nDot - 1);
				nFound += m_PrefabMgr.FindObjectsByNameInPrefab(((CPrefabRef*)pNode)->GetPrefabFilename(), sPart, objectList, maxObjects);
			}

			nDot = sName.Find('.', nDot + 1);
		}
	}

	for(uint32 i=0; i < m_Objects; i++)
	{
		CBaseEditObj *pObj = m_Objects[i];
		const char *pObjName = pObj->GetName();

		if(pObjName && (LTStrICmp(pObjName, pName) == 0))
		{
			if(nFound >= maxObjects)
				return nFound;

			if(objectList)
				objectList[nFound] = pObj;

			nFound++;
		}
	}

	return nFound;
}
#ifdef DIRECTEDITOR_BUILD
CWorldNode *CEditRegion::GetActiveParentNode()
{
	// The root is the active parent until another one is set
	if (!m_pActiveParentNode)
		m_pActiveParentNode = GetRootNode();

	return m_pActiveParentNode;
}

void CEditRegion::SetActiveParentNode(CWorldNode *pNode)
{
	m_pActiveParentNode=pNode;	
}

static void RecurseAndRefreshAllNodeProperties( CWorldNode *pRoot, const char *pModifiers )
{
	GPOS pos;

	if( (pRoot->m_Type == Node_Object) || (pRoot->m_Type == Node_PrefabRef) )
	{
		pRoot->RefreshAllProperties( pModifiers );
	}

	for( pos = pRoot->m_Children; pos; )
	{
		RecurseAndRefreshAllNodeProperties( pRoot->m_Children.GetNext(pos), pModifiers );
	}

	return;
}

void CEditRegion::UpdateAllObjectProperties( const char *pModifiers  )
{
	RecurseAndRefreshAllNodeProperties( GetRootNode(), pModifiers );
}
#endif
//called to add an object to the object list
void CEditRegion::AddObject(CBaseEditObj* pObject)
{
	//add this object onto the list
	m_Objects.Append(pObject);

	//make the object point to us
	pObject->m_pRegion = this;
}

//called to remove an object from the object list
void CEditRegion::RemoveObject(CBaseEditObj* pObject)
{
	//remove it from our internal lists
	m_Objects.Remove(m_Objects.FindElement(pObject));

	//clear its reference to us
	pObject->m_pRegion = NULL;
}

//called when a brush is added
void CEditRegion::AddBrush(CEditBrush* pBrush)
{
	//add it to our list
	m_Brushes.push_back(pBrush);

	//have the brush refer to us
	pBrush->SetRegion(this);
}































































//called when a brush is removed
void CEditRegion::RemoveBrush(CEditBrush* pBrush)
{
	//now remove it from our internal lists
	TEditBrushList::iterator it = std::find(m_Brushes.begin(), m_Brushes.end(), pBrush);
	if(it != m_Brushes.end())
	{
		std::swap(*it, m_Brushes.back());
		m_Brushes.pop_back();
	}
	else
	{
		LTERROR("Invalid brush removal encountered");
	}

	//clear the brush's reference to us
	pBrush->SetRegion(NULL);
}

void CEditRegion::UpdateBrushGeometry(CEditBrush* pBrush)
{
	//update the bouding information
	pBrush->UpdateBoundingInfo();

	//first off, update the planes
	pBrush->UpdatePlanes();
}

void CEditRegion::UpdateBrush(CEditBrush* pBrush)
{
	//the updating geometry currently handles everything we need
	UpdateBrushGeometry(pBrush);
}

void CEditRegion::UpdateNode(CWorldNode* pNode)
{
	//also notify the region of the change if it is an applicable type
	if(pNode->GetType() == Node_Brush)
		UpdateBrush(pNode->AsBrush());
}

//this will remove a node from the path list and clear out any related flags
void CEditRegion::RemoveNodeFromPath(CWorldNode* pNode)
{
	//see if we are even in the path
	if(!pNode->IsFlagSet(NODEFLAG_PATH))
		return;

	uint32 nIndex = m_PathNodes.FindElement(pNode);
	if(nIndex != BAD_INDEX)
	{
		pNode->ClearFlag(NODEFLAG_PATH);
		m_PathNodes.Remove(nIndex);
	}
}

//this will add a node to the list of nodes for paths
void CEditRegion::AddNodeToPath(CWorldNode* pNode)
{
	if(m_PathNodes.FindElement(pNode) == BAD_INDEX)
	{
		pNode->EnableFlag(NODEFLAG_PATH);
		m_PathNodes.Append(pNode);
	}
}







// Adds the files that the node and its children use to the library
bool CEditRegion::GatherDependencies(CAssetLibrarySource& Library, CWorldNode* pNode)
{
	if (!pNode)
		return false;

	switch (pNode->GetType())
	{
	case Node_Brush:
		{
			CEditBrush* pBrush = pNode->AsBrush();
			for (uint32 nCurrPoly = 0; nCurrPoly < pBrush->m_Polies.GetSize(); nCurrPoly++)
			{
				CEditPoly* pPoly = pBrush->m_Polies[nCurrPoly];
				if (pPoly && pPoly->GetMaterial() && pPoly->GetMaterial()[0])
				{
					Library.AddDependency("%CurrentFile%", pPoly->GetMaterial() + ((pPoly->GetMaterial()[0] == '\\') ? 1 : 0), "Material", "Polygon", NULL, 0);
				}
			}
		}
		break;

	case Node_Object:
		{
			CPropList* pPropList = pNode->GetPropertyList();
			if (!pPropList)
				break;

			for (uint32 nCurrProp = 0; nCurrProp < pPropList->GetSize(); nCurrProp++)
			{
				CBaseProp* pProp = pPropList->GetAt(nCurrProp);
				if (!pProp)
					continue;

				if ((pProp->m_Type == LT_PT_STRING) && (pProp->m_PropFlags & PF_FILENAME))
				{
					const char* pszFile = ((CStringProp*)pProp)->GetString();
					if (!LTStrEmpty(pszFile))
						Library.AddDependency("%CurrentFile%", pszFile, NULL, pProp->GetName(), NULL, 0);
				}
				else if (pProp->m_Type == LT_PT_STRINGID)
				{
					const char* pszID = ((CStringIDProp*)pProp)->GetString();
					if (pszID && pszID[0])
						Library.AddDependency("%CurrentFile%", pszID, "StringID", pProp->GetName(), NULL, 0);
				}
			}
		}
		break;

	case Node_PrefabRef:
		{
			CPrefabRef* pPrefabRef = (CPrefabRef*)pNode;
			const char* pszFilename = pPrefabRef->GetPrefabFilename();
			if (pszFilename && pszFilename[0])
			{
				Library.AddDependency("%CurrentFile%", pPrefabRef->GetPrefabFilename() + ((pPrefabRef->GetPrefabFilename()[0] == '\\') ? 1 : 0),
					"World", "Prefab", NULL, 0);
			}
		}
		break;
	}

	for (GPOS Pos = pNode->m_Children; Pos; )
	{
		if (!GatherDependencies(Library, pNode->m_Children.GetNext(Pos)))
			return false;
	}

	return true;
}

// Writes the list of the files that the level uses
bool CEditRegion::SaveDependenciesLTA(CLTAFile* pFile)
{
	CAssetLibrarySource Library;
	Library.AddResource("%CurrentFile%", "World");

	if (!GatherDependencies(Library, &m_RootNode))
		return false;

	CLTADefaultAlloc Allocator;
	CLTANodeBuilder Builder(&Allocator);
	Library.ExportLTAData(Builder);

	CLTANode* pNode = Builder.DetachHead();
	if (!pNode)
		return false;

	CLTAWriter Writer(pFile);
	if (!CLTANodeWriter::SaveNode(pNode, &Writer))
		return false;

	return true;
}
