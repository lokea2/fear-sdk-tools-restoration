//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditPoly.cpp
//
//	PURPOSE	  : Defines the CEditPoly class.
//
//	CREATED	  : October 5 1996
//
//
//------------------------------------------------------------------
// Includes....
#include "bdefs.h"
#include "editpoly.h"
#include "geomroutines.h"
#include "editbrush.h"
#include "de_world.h"
#include "ltanode.h"
#include "ltamgr.h"
#include "ltasaveutils.h"
#include "resourceextensions.h"
#ifdef DIRECTEDITOR_BUILD

	#include "texture.h"
	#include "dedit.h"
#endif
// The main texture alignment planes.
CVector g_TexturePlanes[] =
{
	CVector(0.0f, 1.0f, 0.0f),		// Bottom
	CVector(0.0f, -1.0f, 0.0f),		// Top
	CVector(1.0f, 0.0f, 0.0f),		// East-facing wall
	CVector(-1.0f, 0.0f, 0.0f),		// West-facing wall
	CVector(0.0f, 0.0f, 1.0f),		// North-facing wall
	CVector(0.0f, 0.0f, -1.0f)		// South-facing wall
};
CVector g_RightVectors[] =
{
	CVector(1.0f, 0.0f, 0.0f),
	CVector(-1.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 1.0f),	
	CVector(0.0f, 0.0f, -1.0f),
	CVector(-1.0f, 0.0f, 0.0f),
	CVector(1.0f, 0.0f, 0.0f),	
};
#define NUM_TEXTURE_PLANES	(sizeof(g_TexturePlanes) / sizeof(CVector))
inline void CEditPoly::CommonConstructor( )
{
#ifdef DIRECTEDITOR_BUILD
	m_pMaterialFile			= NULL;
#endif
	m_pMaterial				= NULL;
	m_pOcclusion			= NULL;
	m_pBrush				= NULL;
}
CEditPoly::CEditPoly()
{
	CommonConstructor( );
}
CEditPoly::CEditPoly( CEditPoly *pCopyFrom )
{
	CommonConstructor( );
	CopyEditPoly( pCopyFrom );
}
CEditPoly::CEditPoly( CEditBrush *pBrush )
{
	CommonConstructor( );
	m_pBrush = pBrush;
}
CEditPoly::~CEditPoly()
{
	Term();
}
void CEditPoly::Term()
{
	m_Indices.SetSize(0);
}
void CEditPoly::SetMaterial(char* pszMaterial)
{
	m_pMaterial = pszMaterial;
#ifdef DIRECTEDITOR_BUILD
	dfm_GetFileIdentifier(GetFileMgr(), m_pMaterial, &m_pMaterialFile);
#endif
}
void CEditPoly::ClearMaterial()
{
	m_pMaterial = NULL;
#ifdef DIRECTEDITOR_BUILD
	m_pMaterialFile = NULL;
#endif
}
void CEditPoly::SetOcclusion(char* pszOcclusion)
{
	m_pOcclusion = pszOcclusion;
}
void CEditPoly::ClearOcclusion()
{
	m_pOcclusion = NULL;
}
BOOL CEditPoly::LoadEditPolyLTA( CLTANode* pNode, CStringHolder *pStringHolder )
{
	BOOL retval = FALSE;
	if ( LoadBasePolyLTA(pNode) )
	{
		CLTANode* pMaterial = CLTAUtil::ShallowFindList(pNode, "material");
		if (pMaterial)
		{
			ASSERT(pMaterial->IsList());
			ASSERT(pMaterial->GetNumElements() >= 2);
			ASSERT(pMaterial->GetElement(0)->IsAtom());
			ASSERT(pMaterial->GetElement(1)->IsAtom());

			const char* pszMaterial = pMaterial->GetElement(1)->GetValue();
			if (pszMaterial && *pszMaterial)
			{
				while (*pszMaterial == '\\' || *pszMaterial == '/')
					++pszMaterial;
				char szMaterial[MAX_PATH];
				LTStrCpy(szMaterial, pszMaterial, LTARRAYSIZE(szMaterial));
				CResExtUtil::SetFileExtension(szMaterial, LTARRAYSIZE(szMaterial), RESEXT_MATERIAL);
				m_pMaterial = pStringHolder->AddString(szMaterial, true);
#ifdef DIRECTEDITOR_BUILD
				dfm_GetFileIdentifier(GetFileMgr(), m_pMaterial, &m_pMaterialFile);
#endif
			}
		}
		CLTANode* pOcclusion = CLTAUtil::ShallowFindList(pNode, "occlusion");
		if (pOcclusion)
		{



			ASSERT(pOcclusion->IsList());
			ASSERT(pOcclusion->GetNumElements() >= 2);
			ASSERT(pOcclusion->GetElement(0)->IsAtom());
			ASSERT(pOcclusion->GetElement(1)->IsAtom());

			CLTANode* pOccVal = pOcclusion->GetElement(1);
			if (strlen(pOccVal->GetValue()))
			{
				m_pOcclusion = pStringHolder->AddString(pOccVal->GetValue(), true);
			}
		}

		//initialize all of our surfaces just in case some aren't specified
		for(uint32 nCurrTex = 0; nCurrTex < NUM_MAPPINGS; nCurrTex++)
		{
			SetupBaseTextureSpace(nCurrTex, 100.0f, 100.0f);
		}

		CLTANode* pMappings = CLTAUtil::ShallowFindList(pNode, "mappings");
		if(pMappings)
		{



			ASSERT(pMappings->IsList());
			ASSERT(pMappings->GetNumElements() >= 2);
			ASSERT(pMappings->GetElement(0)->IsAtom());
			ASSERT(pMappings->GetElement(1)->IsList());

			CLTANode* pTexList = pMappings->GetElement(1);

			for(uint32 nCurrTex = 0; nCurrTex < pTexList->GetNumElements(); nCurrTex++)
			{
				CLTANode* pTexture = pTexList->GetElement(nCurrTex);

				//read in the index of this texture
				uint32 nTex = atoi(pTexture->GetElement(0)->GetValue());

				//only proceed if it is a valid index
				if(nTex < NUM_MAPPINGS)
				{
					GetMapping(nTex).LoadTextureInfoLTA(pTexture->GetElement(1));
				}
			}
		}

		retval=TRUE;
	}
	return retval;
}

void CEditPoly::SaveEditPolyLTA( CLTAFile* pFile, uint32 level )
{
	PrependTabs(pFile, level);
	pFile->WriteStr("( editpoly " );
		SaveBasePolyLTA( pFile, level+1 );

		//write out the material
		std::string sMaterial = (m_pMaterial) ? m_pMaterial : "";
		PrependTabs(pFile, level + 1);
		pFile->WriteStrF("( material \"%s\" )", sMaterial.c_str());

		//write out the occlusion
		std::string sOcclusion = (m_pOcclusion) ? m_pOcclusion : "";
		PrependTabs(pFile, level + 1);
		pFile->WriteStrF("( occlusion \"%s\" )", sOcclusion.c_str());

		//write out the texture mappings
		PrependTabs(pFile, level + 1);
		pFile->WriteStr("( mappings (");
		
		for(uint32 nCurrTex = 0; nCurrTex < NUM_MAPPINGS; nCurrTex++)
		{
			PrependTabs(pFile, level + 2);
			pFile->WriteStrF("( %d", nCurrTex);

			GetMapping(nCurrTex).SaveTextureInfoLTA(pFile, level + 3);

			PrependTabs(pFile, level + 2);
			pFile->WriteStr(") ");
		}

		//close off the mapping list
		PrependTabs(pFile, level + 1);
		pFile->WriteStr(") ) ");
	
	PrependTabs(pFile, level);
	pFile->WriteStr(") " );
}








void CEditPoly::CopyAttributes( CBasePoly *pBase, CStringHolder *pStringHolder )
{
	CEditPoly	*pOther = (CEditPoly*)pBase;





	ASSERT(pOther);

	m_Plane = pOther->m_Plane;

	if(pOther->HasMaterial())
	{
		if(pStringHolder)
			SetMaterial(pStringHolder->AddString(pOther->m_pMaterial, true));
		else
			SetMaterial(pOther->m_pMaterial);
	}
	else
	{
		SetMaterial(NULL);
	}

	if(pOther->HasOcclusion())
	{
		if(pStringHolder)
			m_pOcclusion = pStringHolder->AddString(pOther->m_pOcclusion, true);
		else
			m_pOcclusion = pOther->m_pOcclusion;
	}
	else
	{
		m_pOcclusion = NULL;
	}
	
	for(uint32 nCurrTex = 0; nCurrTex < NUM_MAPPINGS; nCurrTex++)
		GetMapping(nCurrTex).CopyTextureAttributes(&pOther->GetMapping(nCurrTex));

}


void CEditPoly::DecrementPoints( uint32 index )
{
	CBasePoly::DecrementPoints(index);
}




BOOL CEditPoly::IntersectRay( CEditRay &ray, CReal &t, BOOL bBackface )
{
	ASSERT(NumVerts() > 1);

	CReal dot1, dot2, div;
	LTVector testPt;

	// Trivial reject.
	if( (Normal().Dot(ray.m_Pos) - Dist()) >= 0.0f )
	{
		// It's pointing away from (or is perpendicular to) the polygon.
		if( Normal().Dot(ray.m_Dir) >= -0.001f )
			return FALSE;
	}
	else
	{
		// Backfacing.
		if( !bBackface )
		{
			return FALSE;
		}
		else
		{
			// It's pointing away from (or is perpendicular to) the polygon.
			if( Normal().Dot(ray.m_Dir) <= 0.001f )
				return FALSE;
		}
	}

	dot1 = Normal().Dot( ray.m_Pos ) - Dist();
	dot2 = Normal().Dot( ray.m_Pos + ray.m_Dir ) - Dist();

	div = dot2 - dot1;
	if(fabs(div) < 0.00001f)
		t = 0.0f;
	else
		t = -dot1 / div;
	
	ASSERT( t >= 0 );

	testPt = ray.m_Pos + (ray.m_Dir * t);
	
	// See if the intersection point lies inside the poly.
	uint32 nFanPt  = NumVerts() - 1;
	uint32 nPrevPt = 0;
	uint32 nCurrPt = 1;

	//the count of the number of triangles it is in
	uint32 nInCount = 0;

	for(; nCurrPt < NumVerts(); nPrevPt = nCurrPt, nCurrPt++)
	{
		//see if it the point is within the triangle defined by 
		//the edges fanpt->prev, fanpt->curr
		if( (g_TriArea2( Normal(), Pt(nFanPt),  Pt(nPrevPt), testPt ) > 0) ||
			(g_TriArea2( Normal(), Pt(nPrevPt), Pt(nCurrPt), testPt ) > 0) ||
			(g_TriArea2( Normal(), Pt(nCurrPt), Pt(nFanPt),  testPt ) > 0))
			continue;

		//we are in this tri
		nInCount++;
	}

	return (nInCount % 2) ? TRUE : FALSE;
}


BOOL CEditPoly::CopyEditPoly( CEditPoly *pPoly, BOOL bCopyIndices, CStringHolder *pStringHolder )
{
	if( bCopyIndices )
		m_Indices.CopyArray( pPoly->m_Indices );

	CopyAttributes( pPoly, pStringHolder );
	m_pBrush = pPoly->m_pBrush;
	
	return TRUE;
}

void CEditPoly::Flip()
{
	uint32		i, temp;

	for( i=0; i < m_Indices/2; i++ )
	{
		temp = m_Indices[i];
		m_Indices[i] = m_Indices[m_Indices-i-1];
		m_Indices[m_Indices-i-1] = temp;
	}

	Normal() = -Normal();
	Dist() = -Dist();
}


void CEditPoly::SetupBaseTextureSpace(uint32 nTex, float fScaleU, float fScaleV)
{
	uint32 i, closestPlane;
	CReal dot, maxDot;


	// Find the closest texture alignment plane to this poly.
	maxDot = (CReal)-MAX_CREAL;

	closestPlane = 0;
	for( i=0; i < NUM_TEXTURE_PLANES; i++ )
	{
		dot = Normal().Dot( g_TexturePlanes[i] );
		if( dot > maxDot )
		{
			maxDot = dot;
			closestPlane = i;
		}
	}

	LTVector vP = g_RightVectors[closestPlane] / fScaleU;
	LTVector vQ = g_RightVectors[closestPlane].Cross( g_TexturePlanes[closestPlane] ) / fScaleV;

	GetMapping(nTex).SetP(vP);
	GetMapping(nTex).SetQ(vQ);
}

void CEditPoly::SetTextureSpace(uint32 nTex, const LTVector& newO, const LTVector& newP, const LTVector& newQ)
{
	GetMapping(nTex).SetTextureSpace(Normal(), newO, newP, newQ);
}

//determines if this polygon is concave or not
bool CEditPoly::IsConcave()
{
	uint32 nNumPts = NumVerts();

	if(nNumPts <= 3)
	{
		return false;
	}

	//get the normal for this polygon
	LTVector vNormal = Normal();

	//now go through every edge
	uint32 nPrevPt = nNumPts - 1;
	for(uint32 nCurrPt = 0; nCurrPt < nNumPts; nPrevPt = nCurrPt, nCurrPt++)
	{
		//build the edge normal
		LTVector vEdge = m_pBrush->m_Points[Index(nCurrPt)] - m_pBrush->m_Points[Index(nPrevPt)];

		//find the normal
		LTVector vEdgeNorm = vNormal.Cross(vEdge);
		vEdgeNorm.Normalize();

		//now run through all the other points
		for(uint32 nTestPt = 0; nTestPt < nNumPts; nTestPt++)
		{
			//ignore the points on the edge
			if((nTestPt == nCurrPt) || (nTestPt == nPrevPt))
				continue;

			//see if it is on the correct side
			if(vEdgeNorm.Dot(m_pBrush->m_Points[Index(nTestPt)] - m_pBrush->m_Points[Index(nCurrPt)]) > 0.001f)
			{
				return true;
			}
		}
	}

	return false;

}

//determines if this polygon lies entirely within a single plane
bool CEditPoly::IsCoplanar()
{
	if(NumVerts() < 4)
	{
		//if we have 3 or less points, we mathmatically have to be coplanar, so just bail to
		//prevent mathmatical errors from causing problems
		return true;
	}

	//find the center of the polygon
	LTVector vCenter(0.0f, 0.0f, 0.0f);

	uint32 nCurrPt;
	for(nCurrPt = 0; nCurrPt < NumVerts(); nCurrPt++)
	{
		vCenter += m_pBrush->m_Points[Index(nCurrPt)];
	}
	vCenter /= (float)NumVerts();

	//find two directions in the polygon that are not parallel
	LTVector vFirst = (m_pBrush->m_Points[Index(0)] - vCenter).GetUnit();
	LTVector vSecond = vFirst;

	for(nCurrPt = 1; nCurrPt < NumVerts(); nCurrPt++)
	{
		vSecond = (m_pBrush->m_Points[Index(nCurrPt)] - vCenter).GetUnit();

		if((float)fabs(vSecond.Dot(vFirst)) < 0.9f)
			break;
	}

	LTVector vNormal = vFirst.Cross(vSecond).GetUnit();
	float fDist = vNormal.Dot(vCenter);

	//the points are not allowed to stray from the plane
	for(nCurrPt = 0; nCurrPt < NumVerts(); nCurrPt++)
	{
		float fPtDist = vNormal.Dot(m_pBrush->m_Points[Index(nCurrPt)]);
		if((float)fabs(fPtDist - fDist) > 0.5f)
			return false;
	}

	return true;
}

//determines the surface area of the polygon
CReal CEditPoly::GetSurfaceArea()
{
	//accumulate the area occupied by each triangle
	CReal fArea = 0.0f;

	uint32 nNumPts = NumVerts();

	//safety first...
	if(nNumPts < 3)
		return 0.0f;

	//fan out from vertex 0 to all other verts
	LTVector vFanPt = m_pBrush->m_Points[Index(0)];

	for(uint32 nCurrPt = 1; nCurrPt < nNumPts - 1; nCurrPt++)
	{
		//get the two edges
		LTVector vEdge1 = m_pBrush->m_Points[Index(nCurrPt)] - vFanPt;
		LTVector vEdge2 = m_pBrush->m_Points[Index(nCurrPt + 1)] - vFanPt;

		//the cross product gives us the area of the rect, so we want to add
		//half of that
		fArea += vEdge1.Cross(vEdge2).Mag();
	}

	return fArea * 0.5f;
}

bool CEditPoly::RemoveDuplicateVerts()
{
	uint32 nCurrVert = 0;
	while(nCurrVert < m_Indices.GetSize())
	{
		uint32 nNextVert = (nCurrVert + 1) % m_Indices.GetSize();
		if(m_Indices[nCurrVert] == m_Indices[nNextVert])
			m_Indices.Remove(nCurrVert);
		else
			nCurrVert++;
	}

	return m_Indices.GetSize() > 2;
}

