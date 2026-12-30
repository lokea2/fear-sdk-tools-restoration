// ------------------------------------------------------------------ //
//	FILE	  : BrushToWorld.cpp
//	CREATED	  : February 5, 1997
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
// ------------------------------------------------------------------ //

// Includes....
#include "bdefs.h"
#include "WorldNode.h"
#include "preworld.h"
#include "brushtoworld.h"
#include "processing.h"
#include "ltstrutils.h"
#include "iltoutconverter.h"
#include <float.h>
#include <time.h>

uint32 GetBrushType(CEditBrush *pBrush);

template<> inline GPOS CGLinkedList<CPrePoly*>::AddTail(CPrePoly* pPoly)
{
	if (m_pHead)
	{
		CGLLNode* pTail = m_pHead->m_pGPrev;
		pTail->m_pGNext->m_pGPrev = pPoly;
		pPoly->m_pGNext = pTail->m_pGNext;
		pPoly->m_pGPrev = pTail;
		pTail->m_pGNext = pPoly;
		++m_nElements;
		return pPoly;
	}
	else
	{
		CGLLNode* pNode = pPoly;
		pNode->m_pGNext = pNode;
		pNode->m_pGPrev = pNode;
		m_pHead = pNode;
		++m_nElements;
		return m_pHead;
	}
}

template<> inline GPOS CGLinkedList<CPreSurface*>::AddTail(CPreSurface* pPoly)
{
	CGLLNode* pNode = pPoly;
	if (m_pHead)
	{
		CGLLNode* pTail = m_pHead->m_pGPrev;
		pTail->m_pGNext->m_pGPrev = pNode;
		pNode->m_pGNext = pTail->m_pGNext;
		pNode->m_pGPrev = pTail;
		pTail->m_pGNext = pNode;
	}
	else
	{
		pNode->m_pGNext = pNode;
		pNode->m_pGPrev = pNode;
		m_pHead = pNode;
	}
	++m_nElements;
	return pNode;
}

//utility class that will manage a list of references from vertex to polygon and aid in calculating
//vertex normals
class CVertNormalGenerator
{
public:

	CVertNormalGenerator() :
		m_pIndices(NULL),
		m_ppPolyRefs(NULL)
	{
	}

	~CVertNormalGenerator()
	{
		Term();
	}

	void Term()
	{
		delete [] m_pIndices;
		m_pIndices = NULL;

		delete [] m_ppPolyRefs;
		m_ppPolyRefs = NULL;
	}


	LTVector CalculateVertNormal(const LTVector& vPolyNormal, float fCosCrease, uint32 nVert) const
	{
		//alright, so find our starting and ending indices
		uint32 nStart	= m_pIndices[nVert];
		uint32 nEnd		= m_pIndices[nVert + 1];

		//reset the normal
		LTVector vRV(0.0f, 0.0f, 0.0f);

		for(uint32 nCurrRef = nStart; nCurrRef < nEnd; nCurrRef++)
		{
			CEditPoly* pPoly = m_ppPolyRefs[nCurrRef];

			//see if this polygon is at a crease angle
			if(vPolyNormal.Dot(pPoly->Normal()) < fCosCrease)
				continue;

			vRV += pPoly->Normal();
		}

		vRV.Normalize();
		return vRV;
	}

	bool BuildLists(CEditBrush* pEditBrush);

private:
	
	uint32*			m_pIndices;
	CEditPoly**		m_ppPolyRefs;
};


bool CVertNormalGenerator::BuildLists(CEditBrush* pEditBrush)
{
	//this is how the algorithm works:
	// Generate the number of references to each point
	// Convert that into a list of indices into a big list of references
	// Fill in the list of references to each brush
	//
	// Then all you need to do to find touching vertices is to use the index list to
	// index into the list of references and you can find all polygons that refer to
	// that point
	//
	// One nuance is that the index list needs to have an extra element indicating the end
	// so that it can always use the next value as the end of the span for the vertex refs

	//cache some data about our brush
	uint32 nNumPoints = pEditBrush->m_Points.GetSize();
	uint32 nNumPolys  = pEditBrush->m_Polies.GetSize();

	//build up a count for each reference to each vertex
	m_pIndices = new uint32 [nNumPoints + 1];

	if(!m_pIndices)
	{
		Term();
		return false;
	}

	//clear it all out
	memset(m_pIndices, 0, sizeof(uint32) * (nNumPoints + 1));

	//and now add our references
	uint32 nTotalRefs = 0;
	uint32 nCurrPoly;

	for(nCurrPoly = 0; nCurrPoly < nNumPolys; nCurrPoly++)
	{
		CEditPoly* pPoly = pEditBrush->m_Polies[nCurrPoly];
		for(uint32 nCurrIndex = 0; nCurrIndex < pPoly->m_Indices.GetSize(); nCurrIndex++)
		{
			m_pIndices[pPoly->m_Indices[nCurrIndex]]++;
		}
		nTotalRefs += pPoly->m_Indices.GetSize();
	}

	//and now convert our reference list into an index list
	uint32 nPrevRefIndex = 0;
	for(uint32 nCurrRef = 0; nCurrRef <= nNumPoints; nCurrRef++)
	{
		uint32 nVertRefs = m_pIndices[nCurrRef];
		m_pIndices[nCurrRef] = nPrevRefIndex;
		nPrevRefIndex += nVertRefs;
	}

	//alright, now allocate our reference list
	m_ppPolyRefs = new CEditPoly* [nTotalRefs];

	//verify the allocation
	if(!m_ppPolyRefs)
	{
		Term();
		return false;
	}

	//now null it out
	memset(m_ppPolyRefs, 0, sizeof(CEditPoly*) * nTotalRefs);

	//and fill it in with references
	for(nCurrPoly = 0; nCurrPoly < nNumPolys; nCurrPoly++)
	{
		CEditPoly* pPoly = pEditBrush->m_Polies[nCurrPoly];
		for(uint32 nCurrIndex = 0; nCurrIndex < pPoly->m_Indices.GetSize(); nCurrIndex++)
		{
			//use the index list to find out where we need to put ourselves
			uint32 nPlaceAt = m_pIndices[pPoly->m_Indices[nCurrIndex]];

			//move past any other references that have already been placed
			while(m_ppPolyRefs[nPlaceAt])
				nPlaceAt++;

			//and place ourselves into the list
			m_ppPolyRefs[nPlaceAt] = pPoly;
		}
	}

	//we now have our two lists and can quickly and easily find any polygons that share the same
	//vertex

	//success
	return true;
}


template<> CPrePoly*
(CPreBasePolyInitializer<CPrePoly>::CreatePoly)(uint32 nVerts, bool bSetNumVerts);

static void CopyPolyColors(CEditPoly* pEditPoly, CPrePoly* pPrePoly, uint32 nStartVert, uint32 nEndVert)
{
	uint32 nCount = nEndVert - nStartVert;
	for (uint32 i = 0; i < nCount; ++i)
	{
		pPrePoly->Color(i).x = (float)pEditPoly->Pt(i + nStartVert).m_nR;
		pPrePoly->Color(i).y = (float)pEditPoly->Pt(i + nStartVert).m_nG;
		pPrePoly->Color(i).z = (float)pEditPoly->Pt(i + nStartVert).m_nB;
		pPrePoly->Alpha(i) = (float)pEditPoly->Pt(i + nStartVert).m_nA;
	}
}

#line 244 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\PreProcessor\\BrushToWorld.cpp"
static void SetupPolyAttributes(CEditPoly* pEditPoly, CPrePoly* pPrePoly,
                                const COcclusionGroupTable& occlusionGroups)
{
	CEditBrush* pBrush = pEditPoly->m_pBrush;
	pPrePoly->m_nName = pBrush->GetUniqueID();
	const char* pMethod = "World";
	CBaseProp* pProp = pBrush->m_PropList.GetProp("TangentMethod");
	if (pProp && pProp->GetType() == LT_PT_STRING)
		pMethod = static_cast<CStringProp*>(pProp)->GetString();

	if (LTStrICmp(pMethod, "Smooth") == 0)
		pPrePoly->m_nRenderFlags |= 4;
	else if (LTStrICmp(pMethod, "Kaldera") == 0)
		pPrePoly->m_nRenderFlags |= 8;
	else
		pPrePoly->m_nRenderFlags |= 2;

	const char* pszOcclusion = pEditPoly->m_pOcclusion;
	pPrePoly->m_nOcclusionGroup = (uint8)occlusionGroups.FindGroup(pszOcclusion);
}

static float GetCosCreaseAngle(CEditBrush* pEditBrush)
{
	float fCosCreaseAngle = cosf(MATH_DEGREES_TO_RADIANS(45.0f));
	CRealProp* pCreaseProp = static_cast<CRealProp*>(pEditBrush->m_PropList.GetMatchingProp("CreaseAngle", LT_PT_REAL));
	if (pCreaseProp)
		fCosCreaseAngle = cosf(MATH_DEGREES_TO_RADIANS(pCreaseProp->m_Value));
	fCosCreaseAngle -= 0.001f;
	return fCosCreaseAngle;
}

static float GetSurfaceDistance(CEditPoly* pEditPoly, const LTRigidTransform& tTransform, const PVector& vNormal)
{
	TVector3<double> vCenter(0.0, 0.0, 0.0);
	for (uint32 i = 0; i < pEditPoly->NumVerts(); ++i)
	{
		PVector vPoint = tTransform * pEditPoly->Pt(i);
		vCenter += TVector3<double>(vPoint.x, vPoint.y, vPoint.z);
	}
	vCenter /= (double)pEditPoly->NumVerts();
	return (float)vCenter.Dot(TVector3<double>(vNormal.x, vNormal.y, vNormal.z));
}

static CPrePoly* EditPolySectionToPrePoly(const LTRigidTransform& tTransform, CEditPoly* pEditPoly,
                                        CPreSurface* pSurface, uint32& nStartVert,
                                        const CVertNormalGenerator& VertNormGen, float fCosCreaseAngle,
                                        const COcclusionGroupTable& occlusionGroups)
{
	const uint32& k_nMaxNumVerts = 30;

	if (nStartVert >= pEditPoly->NumVerts())
		return NULL;

	const uint32& nMaxVertsToAdd = (nStartVert > 0) ? (k_nMaxNumVerts - 2) : k_nMaxNumVerts;
	uint32 nEndVert = LTMIN(nStartVert + nMaxVertsToAdd, pEditPoly->NumVerts());
	uint32 nVertCount = nEndVert - nStartVert;
	if (nStartVert > 0)
		nVertCount += 2;

	CPrePoly* pPrePoly = CreatePoly(CPrePoly, nVertCount, false);
	if (!pPrePoly)
		return NULL;

	pPrePoly->m_pSurface = pSurface;
	if (nStartVert > 0)
	{
		LTVector vPos0 = tTransform * pEditPoly->Pt(0);
		LTVector vNorm0 = tTransform.m_rRot.RotateVector(
			VertNormGen.CalculateVertNormal(pEditPoly->Normal(), fCosCreaseAngle, pEditPoly->m_Indices[0]));
		pPrePoly->AddVert(vPos0, vNorm0);

		LTVector vPos1 = tTransform * pEditPoly->Pt(nStartVert - 1);
		LTVector vNorm1 = tTransform.m_rRot.RotateVector(
			VertNormGen.CalculateVertNormal(pEditPoly->Normal(), fCosCreaseAngle, pEditPoly->m_Indices[nStartVert - 1]));
		pPrePoly->AddVert(vPos1, vNorm1);
	}

	for (uint32 nCurrVert = nStartVert; nCurrVert < nEndVert; nCurrVert++)
	{
		const LTVector& vPos = tTransform * pEditPoly->Pt(nCurrVert);
		LTVector vNormal = tTransform.m_rRot.RotateVector(
			VertNormGen.CalculateVertNormal(pEditPoly->Normal(), fCosCreaseAngle, pEditPoly->m_Indices[nCurrVert]));
		pPrePoly->AddVert(vPos, vNormal);
	}

	SetupPolyAttributes(pEditPoly, pPrePoly, occlusionGroups);
	CopyPolyColors(pEditPoly, pPrePoly, nStartVert, nEndVert);
	nStartVert = nEndVert;
	return pPrePoly;
}

static PVector GetSurfaceNormal(CEditPoly* pEditPoly, const LTRigidTransform& tTransform)
{
	LTVector vRotated = tTransform.m_rRot.RotateVector(pEditPoly->Normal());
	TVector3<double> vNormal(vRotated.x, vRotated.y, vRotated.z);
	vNormal.Normalize();

	bool bSnapped = false;
	for (uint32 i = 0; i < 3; ++i)
	{
		if (fabs(vNormal[i]) < 0.0001)
		{
			bSnapped = true;
			vNormal[i] = 0.0;
		}
	}
	if (bSnapped)
		vNormal.Normalize();

	for (uint32 i = 0; i < 3; ++i)
	{
		if (fabs(vNormal[i]) >= 0.9999)
		{
			vNormal[(i + 1) % 3] = 0.0;
			vNormal[(i + 2) % 3] = 0.0;
			break;
		}
	}
	return PVector((float)vNormal.x, (float)vNormal.y, (float)vNormal.z);
}

static CPreSurface* CreatePreSurface(const LTRigidTransform& tTransform, CPreWorld* pWorld,
                                    uint32 nSurfaceFlags, TPhysicalNormalMap& normals, CEditPoly* pEditPoly)
{
	CPreSurface* pSurface = new CPreSurface;
	if (!pSurface)
		return NULL;

	pSurface->m_pMaterialName = pEditPoly->m_pMaterial;
	for (uint32 i = 0; i < CPreSurface::NUM_TEXTURES; ++i)
	{
		pSurface->m_Texture[i].m_TextureO = tTransform * pEditPoly->GetMapping(i).GetO();
		pSurface->m_Texture[i].m_TextureP = tTransform.m_rRot.RotateVector(pEditPoly->GetMapping(i).GetP());
		pSurface->m_Texture[i].m_TextureQ = tTransform.m_rRot.RotateVector(pEditPoly->GetMapping(i).GetQ());
	}

	CPrePlane* pPlane = new CPrePlane;
	if (!pPlane)
		return NULL;

	PVector vNormal = GetSurfaceNormal(pEditPoly, tTransform);
	pPlane->m_Normal = vNormal;
	SNormalKey Key(vNormal);
	std::pair<TPhysicalNormalMap::iterator, bool> result;
	result = normals.insert(TPhysicalNormalMap::value_type(Key, pPlane));
	if (result.second)
		pWorld->m_pMainWorld->m_PhysicalNormals.push_back(pPlane);
	else
		delete pPlane;

	pSurface->m_pPlane = result.first->second;
	pSurface->m_Dist = GetSurfaceDistance(pEditPoly, tTransform, pSurface->m_pPlane->m_Normal);
	pSurface->m_nSurfaceFlags = nSurfaceFlags;
	pWorld->m_Surfaces.AddTail(pSurface);
	return pSurface;
}


























































static bool TransferBrushPolys(CPreWorld* pWorld, const LTRigidTransform& tTransform, CEditBrush* pEditBrush,
                               TPhysicalNormalMap& normals, const COcclusionGroupTable& occlusionGroups)
{
	assert(pEditBrush && pWorld);

	CVertNormalGenerator VertNormGen;
	if (!VertNormGen.BuildLists(pEditBrush))
	{
		ReportError("Unable to initialize normal generator for brush %s", pEditBrush->GetName());
		return false;
	}

	float fCosCreaseAngle = GetCosCreaseAngle(pEditBrush);
	uint32 nNumBrushPolys = pEditBrush->m_Polies.GetSize();
	uint32 nSurfaceFlags = GetBrushType(pEditBrush);
	for (uint32 nCurrPoly = 0; nCurrPoly < nNumBrushPolys; ++nCurrPoly)
	{
		CEditPoly* pEditPoly = pEditBrush->m_Polies[nCurrPoly];
		CPreSurface* pSurface = CreatePreSurface(tTransform, pWorld, nSurfaceFlags, normals, pEditPoly);
		if (!pSurface)
		{
			ReportError("Unable to create presurface for brush %s", pEditBrush->GetName());
			return false;
		}

		uint32 nStartVert = 0;
		CPrePoly* pPoly;
		while ((pPoly = EditPolySectionToPrePoly(tTransform, pEditPoly, pSurface, nStartVert,
		                                      VertNormGen, fCosCreaseAngle, occlusionGroups)) != NULL)
		{
			pPoly->m_pReplacement = pPoly;
			pWorld->m_Polies.AddTail(pPoly);
		}
	}
	return true;
}





bool BrushToWorld(const TWorldModelBrushList& brushes, CPreWorld* pWorld,
                  TPhysicalNormalMap& normals, const COcclusionGroupTable& occlusionGroups)
{
	if (brushes.empty())
	{
		ReportError("Found a world model with no brushes beneath it. This could be caused by having a world model with all brushes underneath it either hidden or frozen or of the type visualization. A world model must have at least one brush.", pWorld->m_WorldName);
		return false;
	}

	if (!g_pGlobs->m_bMakingWorldModel)
		ReportMessage("Transferring brush polygons to world");

	clock_t TransferStart = clock();
	for (uint32 i = 0; i < brushes.size(); i++)
	{
		CEditBrush* pEditBrush = brushes[i].m_pBrush;
		if (!TransferBrushPolys(pWorld, brushes[i].m_tTransform, pEditBrush, normals, occlusionGroups))
		{
			ReportError("Unable to convert from edit geometry to pre geometry for world %s.", pWorld->m_WorldName);
			return false;
		}
		SetProgressBar((float)i / (float)brushes.size());
	}

	if (!g_pGlobs->m_bMakingWorldModel)
		ReportMessage("Converting brushes took %.2f seconds", (clock() - TransferStart) / (float)CLOCKS_PER_SEC);

	pWorld->InitPolyVertexIndices();
	return true;
}

template<> CPrePoly*
(CPreBasePolyInitializer<CPrePoly>::CreatePoly)(uint32 nVerts, bool bSetNumVerts)
{
#line 45 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\preprocessor\\prebasepoly.h"
	ASSERT(nVerts >= 3);

	uint32 nSize = sizeof(CPrePoly) + sizeof(CPolyVert) * (nVerts - 3);
	void* pMemory = ::operator new[](nSize);
	if (!pMemory)
		return NULL;

	CPrePoly* pPoly = ::new (pMemory) CPrePoly;
	pPoly->m_BasePoly.m_nMaxVerts = (uint16)nVerts;
	if (bSetNumVerts)
		pPoly->m_BasePoly.SetNumVerts((uint16)nVerts);
	else
		pPoly->m_BasePoly.SetNumVerts(0);
	return pPoly;
}
