// this processes world models that can shatter and places their
// geometry into the blind object data

#include "bdefs.h"
#include "preworld.h"
#include "iltoutconverter.h"
#include "lttransform.h"
#include "ltstrutils.h"
#include "proputils.h"
#include "processing.h"
#include "findworldmodel.h"


#define SHATTER_BLINDOBJECTID		0xa85


ILTOutConverter* CreateBlindDataConverter(std::vector<uint8>& buffer);

static CBaseEditObj* FindObjectByName( const char* pszName, CPreMainWorld* pMainWorld )
{
	for( uint32 nCurrObj = 0; nCurrObj < pMainWorld->m_Objects.GetSize(); nCurrObj++ )
	{
		if( LTStrIEquals( pMainWorld->m_Objects[nCurrObj]->GetName(), pszName ) )
			return pMainWorld->m_Objects[nCurrObj];
	}
	return NULL;
}

static bool AddShatterBlindData( CPreMainWorld* pMainWorld, CPreWorld* pWorld, uint32& nBlindDataIndex )
{
	std::vector<uint8> blindData;
	ILTOutConverter* out = CreateBlindDataConverter( blindData );
	if( !out )
		return false;

	LTRigidTransform tWorld( pWorld->m_WorldTranslation, LTRotation( 0.0f, 0.0f, 0.0f, 1.0f ) );
	LTRigidTransform tInvWorld = tWorld.GetInverse();

	*out << uint32(pWorld->m_Polies.GetSize());
	for( GPOS pos = pWorld->m_Polies; pos; )
	{
		CPrePoly* pPoly = pWorld->m_Polies.GetNext( pos );
		CPreSurface* pSurface = pPoly->GetSurface();
		const CPreTexture& tex = pSurface->m_Texture[0];
		const LTVector& vTextureP = tex.m_TextureP;
		const LTVector& vTextureQ = tex.m_TextureQ;
		*out << tInvWorld.m_rRot.RotateVector( pPoly->Normal() );
		*out << tInvWorld.m_rRot.RotateVector( vTextureP.GetUnit() );
		*out << tInvWorld.m_rRot.RotateVector( vTextureQ.GetUnit() );
		*out << uint32(pPoly->NumVerts());
		for( uint32 nVert = 0; nVert < pPoly->NumVerts(); nVert++ )
		{
			const LTVector& vPt = pPoly->Pt( nVert );
			*out << tInvWorld * vPt;

			LTVector2 vUV;
			vUV.x = vPt.Dot( vTextureP ) - tex.m_TextureO.Dot( vTextureP );
			vUV.y = vPt.Dot( vTextureQ ) - tex.m_TextureO.Dot( vTextureQ );
			*out << vUV;
		}
	}

	out->Release();
	return pMainWorld->AddBlindObjectData( blindData, SHATTER_BLINDOBJECTID, nBlindDataIndex );
}

bool ConvertShatter( CPreMainWorld* pMainWorld )
{
	std::vector<uint32> blindIndices;
	blindIndices.resize( pMainWorld->m_WorldModels.GetSize(), (uint32)-1 );

	for( uint32 nCurrModel = 0; nCurrModel < pMainWorld->m_WorldModelNames.GetSize(); nCurrModel++ )
	{
		CWMToPreWorld* pName = pMainWorld->m_WorldModelNames[nCurrModel];
		CPreWorld* pWorld = pMainWorld->m_WorldModels[pName->m_nWorldModel];

		if( pWorld->m_WorldInfoFlags & WMDEF_PHYSICSBSP )
			continue;

		CWorldNode* pNode = FindObjectByName( pName->m_sName.c_str(), pMainWorld );
		if( !pNode )
		{
			ReportWarning( "Unable to find the corresponding object for the world %s. Skipping packing of shattering information.", pWorld->m_WorldName );
			continue;
		}

		const char* pszShatterType = GetStringProp( pNode, "ShatterType", "" );
		if( !pszShatterType || !pszShatterType[0] || LTStrICmp( pszShatterType, "None" ) == 0 )
			continue;

		CBaseProp* pProp = pNode->GetPropertyList()->GetProp( "BlindObjectIndex" );
		if( !pProp || (pProp->GetType() != LT_PT_REAL) )
		{
			ReportWarning( "Unable to find a property to store the blind object index inside of when generating shatter information for the world model %s.", pNode->GetName() );
			continue;
		}

		if( blindIndices[pName->m_nWorldModel] != (uint32)-1 )
		{
			((CRealProp*)pProp)->m_Value = (float)blindIndices[pName->m_nWorldModel];
		}
		else
		{
			uint32 nNewIndex = 0;
			if( AddShatterBlindData( pMainWorld, pWorld, nNewIndex ) )
			{
				blindIndices[pName->m_nWorldModel] = nNewIndex;
				float fIndex = (float)nNewIndex;
				((CRealProp*)pProp)->m_Value = fIndex;
			}
		}
	}

	return true;
}
