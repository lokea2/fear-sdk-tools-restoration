#include "bdefs.h"
#include "editregion.h"
#include "preworld.h"
#include "processing.h"
#include "node_ops.h"
#include "iltoutconverter.h"
#include "BrushHull.h"
#include <vector>

#define STALK_BLINDOBJECTID		0x6aaf0885

// creates a little endian converter that appends to the given buffer (PreWorld.cpp)
ILTOutConverter* CreateBlindDataConverter( std::vector<uint8>& Buffer );

static uint32 FindChildObjects( CWorldNode* parentNode, std::vector<CWorldNode*>& childObjects )
{





	ASSERT( parentNode );

	childObjects.clear();

	for( GPOS pos = parentNode->m_Children; pos; )
	{
		CWorldNode* pChild = parentNode->m_Children.GetNext( pos );
		if( pChild->GetType() == Node_Object )
		{
			childObjects.push_back( pChild->AsNode() );
		}
	}

	return childObjects.size();
}

static uint32 FindObjectsOfType( CEditRegion* region, const char* objectType, std::vector<CWorldNode*>& objects )
{
	objects.clear();

	for( uint32 i = 0; i < region->m_Objects.GetSize(); i++ )
	{
		CBaseEditObj* curObj = region->m_Objects[i];
		if( (curObj->GetType() == Node_Object) && curObj->GetClassName() && !strcmp( curObj->GetClassName(), objectType ) )
			objects.push_back( curObj );
	}

	return objects.size();
}























bool ConvertStalkNodes( CPreMainWorld* pWorld, CEditRegion* pRegion )
{
	std::vector<CWorldNode*> nodes;
	FindObjectsOfType( pRegion, "AINodeStalk", nodes );

	for( std::vector<CWorldNode*>::iterator it = nodes.begin(); it != nodes.end(); ++it )
	{
		CWorldNode* pNode = *it;
		if( !pNode )
			continue;

		if( pNode->m_Children.GetSize() != 1 )
		{
			ReportWarning( "Object '%s', a '%s', requires a single brush child, with thickness.", pNode->GetName(), "AINodeStalk" );
			continue;
		}

		GPOS pos = pNode->m_Children.GetHead();
		CWorldNode* pChild = pNode->m_Children.GetAt( pos );
		if( pChild->GetType() != Node_Brush )
		{
			ReportWarning( "Object '%s', a '%s', child is not a brush.", pNode->GetName(), "AINodeStalk" );
			continue;
		}

		CRealProp* pIndexProp = (CRealProp*)pNode->GetPropertyList()->GetProp( "StalkDataIndex", LT_PT_REAL );
		if( !pIndexProp )
		{
			ReportWarning( "Found out of date object.  Please resave this level before reprocessing." );
			continue;
		}

		CEditBrush* pBrush = pChild->AsBrush();
		ASSERT( pBrush );

		CBrushHull hull;
		hull.BuildFromBrush( pBrush );

		std::vector<uint8> blindData;
		ILTOutConverter* pOut = CreateBlindDataConverter( blindData );
		if( !pOut )
			return false;

		*pOut << (uint32)0;
		hull.Write( pOut );
		pOut->Release();

		uint32 nIndex;
		if( !pWorld->AddBlindObjectData( blindData, STALK_BLINDOBJECTID, nIndex ) )
			continue;

		pIndexProp->SetValue( (float)nIndex + 0.1f );

		for( GPOS childPos = pNode->m_Children; childPos; )
		{
			no_DestroyNode( pRegion, pNode->m_Children.GetNext( childPos ), true );
		}
	}

	return true;
}

bool ConvertNode( CWorldNode* node )
{









	ASSERT( node );

	std::vector<CWorldNode*> childNodes;
	FindChildObjects( node, childNodes );

	std::vector<bool> used;
	std::vector<CStringProp*> nodeProps;

	used.reserve( 1 );
	nodeProps.reserve( 16 );

	uint32 nCurProp = 1;
	char szPropName[64];
	sprintf( szPropName, "Node%d", nCurProp++ );

	CStringProp* pProp = (CStringProp*)node->GetPropertyList()->GetMatchingProp( szPropName, LT_PT_STRING );
	while( pProp )
	{
		nodeProps.push_back( pProp );
		if( pProp->GetString()[0] == '\0' )
			used.push_back( false );
		else
			used.push_back( true );

		sprintf( szPropName, "Node%d", nCurProp++ );
		pProp = (CStringProp*)node->GetPropertyList()->GetMatchingProp( szPropName, LT_PT_STRING );
	}

	uint32 nNumProps = nodeProps.size();
	for( std::vector<CWorldNode*>::iterator it = childNodes.begin(); it != childNodes.end(); ++it )
	{

		const char* pszParentName = node->GetName();
		CStringProp* pEmptyProp = NULL;
		uint32 nEmptyIndex = (uint32)-1;
		uint32 i;
		for( i = 0; i < nNumProps; ++i )
		{
			if( used[i] )
			{
				if( stricmp( nodeProps[i]->GetString(), pszParentName ) == 0 )
				{
					pEmptyProp = NULL;
					break;
				}
			}
			else if( !pEmptyProp )
			{
				pEmptyProp = nodeProps[i];
				nEmptyIndex = i;
			}
		}

		if( i < nNumProps )
			continue;

		if( !pEmptyProp )
		{
			ReportError( "AINode: %s has too many child Nodes!", pszParentName );
			return false;
		}

		pEmptyProp->SetString( (*it)->GetName() );
		used[nEmptyIndex] = true;
	}
	return true;
}

static bool ConvertNodesOfType( CEditRegion* pRegion, const char* pszClassName )
{
	std::vector<CWorldNode*> nodes;
	FindObjectsOfType( pRegion, pszClassName, nodes );

	for( std::vector<CWorldNode*>::iterator it = nodes.begin(); it != nodes.end(); ++it )
	{
		if( !ConvertNode( *it ) )
			return false;
	}

	return true;
}

bool ConvertAINodes( CPreMainWorld* pWorld, CEditRegion* pRegion )
{
	if( !ConvertStalkNodes( pWorld, pRegion ) )
		return false;

	if( !ConvertNodesOfType( pRegion, "AINodeGuard" ) )
		return false;
	if( !ConvertNodesOfType( pRegion, "AINodeFollow" ) )
		return false;
	if( !ConvertNodesOfType( pRegion, "AINodeSearch" ) )
		return false;
	if( !ConvertNodesOfType( pRegion, "AINodeSafety" ) )
		return false;

	return true;
}
