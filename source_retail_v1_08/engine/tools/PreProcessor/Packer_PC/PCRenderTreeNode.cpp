//////////////////////////////////////////////////////////////////////////////
// PC-specific render tree node implementation

#include "bdefs.h"
#include "prepoly.h"
#include "presurface.h"
#include "pcrendertreenode.h"
#include "SectorVisGeometry.h"
#include "pcrendertree.h"
#include "vectoroctreenode.h"
#include "processing.h"
#include "iltoutconverter.h"

#include <algorithm>
#include <map>
#include <stack>
#include <float.h>	//for FLT_MIN and FLT_MAX
#include <vector>

// NvTriStrip (FEAR version with validateEnabled parameter)
enum PrimType
{
	PT_LIST,
	PT_STRIP,
	PT_FAN
};

struct PrimitiveGroup
{
	PrimType type;
	unsigned int numIndices;
	unsigned short *indices;

	PrimitiveGroup() : type(PT_STRIP), numIndices(0), indices(NULL) {}
	~PrimitiveGroup()
	{
		if (indices)
			delete[] indices;
		indices = NULL;
	}
};

void SetCacheSize(const unsigned int cacheSize);
void SetListsOnly(const bool bListsOnly);
bool GenerateStrips(const unsigned short *in_indices, const unsigned int in_numIndices,
	PrimitiveGroup **primGroups, unsigned short *numGroups, bool validateEnabled = false);

extern void LTMemPushMemoryContext(const char *pszFile, uint32 nLine, uint32 nType);
extern void LTMemPopMemoryContext();

typedef std::vector<uint32> TIndexList;

//////////////////////////////////////////////////////////////////////////////
// Local helpers

uint32 ConvVecPCColor(const LTVector &vColor, float fAlpha)
{
	uint32 nResult = LTMIN((uint32)(fAlpha + 0.5f), (uint32)255) << 24;
	nResult |= LTMIN((uint32)(vColor.x + 0.5f), (uint32)255) << 16;
	nResult |= LTMIN((uint32)(vColor.y + 0.5f), (uint32)255) << 8;
	nResult |= LTMIN((uint32)(vColor.z + 0.5f), (uint32)255);
	return nResult;
}

// In retail Lerp is a member (thiscall), but declaring it in CPolyVert changes the code of other files; where it was declared is not known.
struct SPolyVertLerp : public CPolyVert
{
	CPolyVert Lerp(const CPolyVert &cOther, float fT) const
	{
		CPolyVert cResult;
		cResult.m_Index = m_Index;
		cResult.m_Vec = m_Vec.Lerp(cOther.m_Vec, fT);
		cResult.m_Color = m_Color.Lerp(cOther.m_Color, fT);
		cResult.m_Alpha = LTLERP(m_Alpha, cOther.m_Alpha, fT);
		cResult.m_Normal = m_Normal.Lerp(cOther.m_Normal, fT).GetUnit();
		return cResult;
	}
};

enum EPlaneSide
{
	ePlaneSide_Back = 0,
	ePlaneSide_Front = 1,
	ePlaneSide_On = 2
};

EPlaneSide GetPointPlaneSide(const LTVector &vPt, const LTPlane &cPlane, float fEpsilon, float *pDist)
{
	float fDist = cPlane.DistTo(vPt);
	*pDist = fDist;
	if (fDist < -fEpsilon)
		return ePlaneSide_Back;
	if (fDist > fEpsilon)
		return ePlaneSide_Front;
	return ePlaneSide_On;
}

//////////////////////////////////////////////////////////////////////////////
// CPCRenderTreeNode::SVertex implementation

inline CPCRenderTreeNode::SVertex::SVertex(const CPolyVert &cVert, const CPrePoly *pPoly)
{
	m_vPos = cVert.m_Vec;
	CalcUVs(cVert.m_Vec, pPoly);
	m_nColor = ConvVecPCColor(cVert.m_Color, cVert.m_Alpha);
	m_vNormal = cVert.m_Normal;
	m_vTangent.Init();
	m_vBinormal.Init();
}

bool CPCRenderTreeNode::SVertex::operator==(const SVertex &cOther) const
{
	if (!m_vPos.NearlyEquals(cOther.m_vPos, 0.1f) ||
		(m_nColor != cOther.m_nColor) ||
		!m_vNormal.NearlyEquals(cOther.m_vNormal, 0.01f) ||
		!m_vTangent.NearlyEquals(cOther.m_vTangent, 0.01f) ||
		!m_vBinormal.NearlyEquals(cOther.m_vBinormal, 0.01f))
	{
		return false;
	}

	for (uint32 nCurUV = 0; nCurUV < 4; ++nCurUV)
	{
		if (!m_vUV[nCurUV].NearlyEquals(cOther.m_vUV[nCurUV], 0.002f))
			return false;
	}

	return true;
}

CPCRenderTreeNode::SVertex CPCRenderTreeNode::SVertex::Lerp(const SVertex &v1, const SVertex &v2, float fPercent)
{
	SVertex cResult;
	cResult.m_vPos = v1.m_vPos.Lerp(v2.m_vPos, fPercent);

	uint32 nColor = 0;
	for (uint32 nBit = 0; nBit < 32; nBit += 8)
	{
		float fC1 = (float)((v1.m_nColor >> nBit) & 0xFF);
		float fC2 = (float)((v2.m_nColor >> nBit) & 0xFF);
		float fLerped = LTLERP(fC1, fC2, fPercent);
		uint32 nVal = LTMIN((uint32)(fLerped + 0.5f), (uint32)255);
		nColor |= nVal << nBit;
	}
	cResult.m_nColor = nColor;

	cResult.m_vNormal = v1.m_vNormal.Lerp(v2.m_vNormal, fPercent);
	cResult.m_vTangent = v1.m_vTangent.Lerp(v2.m_vTangent, fPercent);
	cResult.m_vBinormal = v1.m_vBinormal.Lerp(v2.m_vBinormal, fPercent);

	for (uint32 nCurUV = 0; nCurUV < 4; ++nCurUV)
	{
		cResult.m_vUV[nCurUV] = v1.m_vUV[nCurUV].Lerp(v2.m_vUV[nCurUV], fPercent);
	}

	return cResult;
}

//////////////////////////////////////////////////////////////////////////////
// CPCRenderTreeNode::COptData implementation

struct CPCRenderTreeNode::COptData
{
	enum { k_NumHashBuckets = 256 };

	COptData(const CPCRenderTreeNode *pNode);

	void Clear()
	{
		for (uint32 nClearLoop = 0; nClearLoop < k_NumHashBuckets; ++nClearLoop)
			m_aVectorBuckets[nClearLoop].clear();
	}

	uint32 GetVectorBucket(const LTVector &vPos);

	TIndexList m_aVectorBuckets[k_NumHashBuckets];
	TVector3<int32> m_vMin;
};

CPCRenderTreeNode::COptData::COptData(const CPCRenderTreeNode *pNode)
{
	LTVector vMin = pNode->m_vCenter - pNode->m_vHalfDims;
	m_vMin = TVector3<int32>((int32)(vMin.x + 0.5f), (int32)(vMin.y + 0.5f), (int32)(vMin.z + 0.5f));
}

uint32 CPCRenderTreeNode::COptData::GetVectorBucket(const LTVector &vPos)
{
	TVector3<int32> vIntPos((int32)(vPos.x + 0.5f), (int32)(vPos.y + 0.5f), (int32)(vPos.z + 0.5f));
	TVector3<int32> vOfs = vIntPos - m_vMin;
	return (uint32)(vOfs.x - vOfs.y * 108 - vOfs.z * 19) % k_NumHashBuckets;
}

bool CPCRenderTreeNode::FixTJuncOnTri(const CTri &cMainTri, const LTVector &vSplitPt, CTri *pLeftResult, CTri *pRightResult, uint32 nIgnoreEdgeMask)
{
	const float k_fZeroEdgeSqrEpsilon = 0.001f;
	const float k_fEndPtEpsilon = 0.1f;
	const float k_fOnEdgeSqrEpsilon = 0.01f;

	if (cMainTri.Vert(0).m_vPos.NearlyEquals(vSplitPt, k_fEndPtEpsilon) ||
		cMainTri.Vert(1).m_vPos.NearlyEquals(vSplitPt, k_fEndPtEpsilon) ||
		cMainTri.Vert(2).m_vPos.NearlyEquals(vSplitPt, k_fEndPtEpsilon))
		return false;

	for (uint32 nCurEdge = 0; nCurEdge < 3; ++nCurEdge)
	{
		if (!cMainTri.IsExteriorEdge(nCurEdge) || (nIgnoreEdgeMask & (1 << nCurEdge)))
			continue;

		uint32 nStartIndex = nCurEdge;
		uint32 nEndIndex = (nCurEdge + 1) % 3;
		const SVertex &vEdgeStart = cMainTri.Vert(nStartIndex);
		const SVertex &vEdgeEnd = cMainTri.Vert(nEndIndex);

		LTVector vEdgeDir = vEdgeEnd.m_vPos - vEdgeStart.m_vPos;
		float fEdgeMag = vEdgeDir.MagSqr();
		if (fEdgeMag < k_fZeroEdgeSqrEpsilon)
			continue;
		fEdgeMag = LTSqrt(fEdgeMag);
		vEdgeDir *= 1.0f / fEdgeMag;

		LTVector vPtOfs = vSplitPt - vEdgeStart.m_vPos;
		float fT = vPtOfs.Dot(vEdgeDir);
		if ((fT < k_fEndPtEpsilon) || (fT > (fEdgeMag - k_fEndPtEpsilon)))
			continue;

		float fLineDistSqr = (vSplitPt - (vEdgeStart.m_vPos + vEdgeDir * fT)).MagSqr();
		if (fLineDistSqr > k_fOnEdgeSqrEpsilon)
			continue;

		fT /= fEdgeMag;

		*pLeftResult = cMainTri;
		pLeftResult->Vert(nEndIndex) = SVertex::Lerp(vEdgeStart, vEdgeEnd, fT);
		pLeftResult->Vert(nEndIndex).m_vPos = vSplitPt;
		pLeftResult->SetExteriorEdge(nEndIndex, false);
		pLeftResult->SetExteriorEdge((nEndIndex + 1) % 3, cMainTri.IsExteriorEdge((nEndIndex + 1) % 3));
		pLeftResult->SetExteriorEdge((nEndIndex + 2) % 3, cMainTri.IsExteriorEdge((nEndIndex + 2) % 3));

		*pRightResult = cMainTri;
		pRightResult->Vert(nStartIndex) = pLeftResult->Vert(nEndIndex);
		uint32 nOtherIndex = 3 - (nStartIndex + nEndIndex);
		pRightResult->SetExteriorEdge(nOtherIndex, false);
		pRightResult->SetExteriorEdge((nOtherIndex + 1) % 3, cMainTri.IsExteriorEdge((nOtherIndex + 1) % 3));
		pRightResult->SetExteriorEdge((nOtherIndex + 2) % 3, cMainTri.IsExteriorEdge((nOtherIndex + 2) % 3));

		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// CPCRenderTreeNode implementation

uint32 CPCRenderTreeNode::GetNumSkyPortalVerts() const
{
	uint32 nTotal = 0;
	for (TRawPolyList::const_iterator iCur = m_SkyPortals.begin(); iCur != m_SkyPortals.end(); ++iCur)
		nTotal += iCur->m_aVerts.size();
	return nTotal;
}

void CPCRenderTreeNode::UpdateBounds()
{
	if (!m_aTris.size())
		return;

	LTVector vNewMin = m_aTris[0].m_Vert0.m_vPos;
	LTVector vNewMax = vNewMin;

	TTriList::iterator iCurTri = m_aTris.begin();
	for (; iCurTri != m_aTris.end(); ++iCurTri)
	{
		CTri &cCurTri = *iCurTri;
		vNewMin.Min(cCurTri.m_Vert0.m_vPos);
		vNewMax.Max(cCurTri.m_Vert0.m_vPos);
		vNewMin.Min(cCurTri.m_Vert1.m_vPos);
		vNewMax.Max(cCurTri.m_Vert1.m_vPos);
		vNewMin.Min(cCurTri.m_Vert2.m_vPos);
		vNewMax.Max(cCurTri.m_Vert2.m_vPos);
	}

	TRawPolyList::iterator iCurPoly = m_SkyPortals.begin();
	for (; iCurPoly != m_SkyPortals.end(); ++iCurPoly)
	{
		CRawPoly &cCurPoly = *iCurPoly;
		vNewMin.Min(cCurPoly.m_vMin);
		vNewMax.Max(cCurPoly.m_vMax);
	}

	m_vCenter = (vNewMax + vNewMin) * 0.5f;
	m_vHalfDims = vNewMax - m_vCenter;
}

bool CPCRenderTreeNode::Write(ILTOutConverter &OutFile)
{
	OutFile << (uint32)m_aSections.size();
	OutFile << (uint32)m_SkyPortals.size();

	for (uint32 nCurSection = 0; nCurSection < m_aSections.size(); ++nCurSection)
	{
		const SSection &cSection = m_aSections[nCurSection];

		// Calculate the bounding box of the section
		LTVector vMin(FLT_MAX, FLT_MAX, FLT_MAX);
		LTVector vMax(-FLT_MAX, -FLT_MAX, -FLT_MAX);
		std::vector<SVertex>::const_iterator iCurVert = m_Verts.begin() + cSection.m_nStartVert;
		std::vector<SVertex>::const_iterator iEndVert = iCurVert + cSection.m_nNumVerts;
		for (; iCurVert != iEndVert; ++iCurVert)
		{
			vMin.Min(iCurVert->m_vPos);
			vMax.Max(iCurVert->m_vPos);
		}
		OutFile << vMin;
		OutFile << vMax;

		if (cSection.m_nFlags == 3)
			OutFile << (uint32)0;
		else
			OutFile << (uint32)(cSection.m_nFlags + 1);
		OutFile << cSection.m_nGlobalMeshIndex;
		OutFile << cSection.m_nGlobalSectionIndex;
	}

	std::vector<CRawPoly>::const_iterator iCurPortal = m_SkyPortals.begin();
	for (; iCurPortal != m_SkyPortals.end(); ++iCurPortal)
	{
		const CRawPoly &cCurPoly = *iCurPortal;
#line 630
		ASSERT(cCurPoly.m_aVerts.size() < 256);
		OutFile << (uint8)cCurPoly.m_aVerts.size();
		std::vector<LTVector>::const_iterator iCurVert = cCurPoly.m_aVerts.begin();
		for (; iCurVert != cCurPoly.m_aVerts.end(); ++iCurVert)
			OutFile << *iCurVert;
	}

	return true;
}

std::vector<bool> &BitwiseOr(std::vector<bool> &aDest, const std::vector<bool> &aSrc)
{
	std::vector<bool>::iterator iDest = aDest.begin();
	std::vector<bool>::const_iterator iSrc = aSrc.begin();
	for (; (iDest != aDest.end()) && (iSrc != aSrc.end()); ++iDest, ++iSrc)
	{
		*iDest = (*iDest || *iSrc);
	}
	return aDest;
}

bool CPCRenderTreeNode::IsClosedHullOutward(uint32 nStartTri, const std::vector<uint32> &aTriIndices, const std::vector<bool> &aHullTris)
{
	LTVector vMax(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	bool bPosX = true;
	bool bPosY = true;
	bool bPosZ = true;

	for (uint32 nCurTri = nStartTri; nCurTri < aTriIndices.size(); ++nCurTri)
	{
		if (!aHullTris[nCurTri])
			continue;

		const CTri &cTri = m_aTris[aTriIndices[nCurTri]];
		LTVector vTriNormal = (cTri.m_Vert2.m_vPos - cTri.m_Vert0.m_vPos).Cross(cTri.m_Vert1.m_vPos - cTri.m_Vert0.m_vPos);
		LTVector vTriMax = cTri.m_Vert0.m_vPos;
		vTriMax.Max(cTri.m_Vert1.m_vPos);
		vTriMax.Max(cTri.m_Vert2.m_vPos);

		if (vTriMax.x > vMax.x)
		{
			if (fabsf(vTriNormal.x) > 0.001f)
			{
				vMax.x = vTriMax.x;
				bPosX = (vTriNormal.x > 0.0f);
			}
		}
		if (vTriMax.y > vMax.y)
		{
			if (fabsf(vTriNormal.y) > 0.001f)
			{
				vMax.y = vTriMax.y;
				bPosY = (vTriNormal.y > 0.0f);
			}
		}
		if (vTriMax.z > vMax.z)
		{
			if (fabsf(vTriNormal.z) > 0.001f)
			{
				vMax.z = vTriMax.z;
				bPosZ = (vTriNormal.z > 0.0f);
			}
		}
	}

	return (bPosX & bPosY & bPosZ);
}

void CPCRenderTreeNode::UpdateSectionList()
{
	// Clear out the Section list counts
	for (uint32 nClearLoop = 0; nClearLoop < m_aSections.size(); ++nClearLoop)
		m_aSections[nClearLoop].m_nCount = 0;

	// Run through the triangles and count the Sections
	for (uint32 nTriLoop = 0; nTriLoop < m_aTris.size(); ++nTriLoop)
	{
		m_aSections[m_aTris[nTriLoop].m_nSection].m_nCount += 1;
	}

	// Get the number of previous empty sections for each section
	std::vector<uint32> aOffsets;
	aOffsets.resize(m_aSections.size(), 0);
	uint32 nOffset = 0;
	for (uint32 nOffsetSectionLoop = 0; nOffsetSectionLoop < m_aSections.size(); ++nOffsetSectionLoop)
	{
		aOffsets[nOffsetSectionLoop] = nOffset;
		if (m_aSections[nOffsetSectionLoop].m_nCount == 0)
			++nOffset;
	}

	// Adjust the triangle section indices
	for (uint32 nOffsetTriLoop = 0; nOffsetTriLoop < m_aTris.size(); ++nOffsetTriLoop)
	{
		CTri &cCurTri = m_aTris[nOffsetTriLoop];
		cCurTri.m_nSection -= aOffsets[cCurTri.m_nSection];
	}

	// Delete the empty sections
	TSectionList::iterator iCurSection = m_aSections.begin();
	while (iCurSection != m_aSections.end())
	{
		if ((*iCurSection).m_nCount == 0)
			iCurSection = m_aSections.erase(iCurSection);
		else
		{
			SSection &cCurSection = *iCurSection;
			cCurSection.m_nOriginalIndex -= aOffsets[cCurSection.m_nOriginalIndex];
			++iCurSection;
		}
	}
}

void CPCRenderTreeNode::RemoveInvisibleTris()
{
	TTriList::iterator iRead = m_aTris.begin();
	TTriList::iterator iWrite = m_aTris.begin();
	while (iRead != m_aTris.end())
	{
		const CPreSurface *pSurf = iRead->m_pPoly->GetSurface();
		if (((pSurf->m_nSurfaceFlags & 0x22) != 0 || (pSurf->m_nSurfaceFlags & 0x40) == 0) &&
			pSurf->m_pMaterialName && pSurf->m_pMaterialName[0])
		{
			*iWrite = *iRead;
			++iWrite;
		}
		++iRead;
	}
	if (iRead != iWrite)
		m_aTris.erase(iWrite, m_aTris.end());
}

uint32 CPCRenderTreeNode::AddSection(const CPrePoly *pPoly, uint32 nNumTris, uint32 nFlags)
{
	const char *pszMaterial = NULL;
	if (pPoly->GetSurface()->m_pMaterialName)
		pszMaterial = pPoly->GetSurface()->m_pMaterialName;

	SSection cNewSection(pszMaterial, nNumTris, nFlags);
	if (pszMaterial && LTStrIEquals(pszMaterial, m_ShadowVolumeSurface.m_pMaterialName))
		cNewSection.m_pszMaterial = m_ShadowVolumeSurface.m_pMaterialName;

	for (uint32 nCurSection = 0; nCurSection < m_aSections.size(); ++nCurSection)
	{
		if (m_aSections[nCurSection] == cNewSection)
		{
			m_aSections[nCurSection].m_nCount += nNumTris;
			return nCurSection;
		}
	}

	m_aSections.push_back(cNewSection);
	return m_aSections.size() - 1;
}

bool CPCRenderTreeNode::FilterWorldPolyIntoSector(
	const std::vector<CPolyVert> &aInput,
	const CSector *pSector,
	const LTVector &vNormal,
	float fEpsilon,
	std::vector<CPolyVert> *pIntersecting,
	std::vector<CPolyVert> *pDisjoint,
	std::vector<uint32> *pDisjointSizes)
{
#line 667
	ASSERT(pSector && pIntersecting && pDisjoint && pDisjointSizes);

	static std::vector<CPolyVert> aCurPoly;
	static std::vector<CPolyVert> aDisjointPoly;
	static std::vector<CPolyVert> aIntersectingPoly;

	if (aInput.size() < 3)
		return false;

	aCurPoly = aInput;

	for (uint32 nCurPlane = 0; (nCurPlane < pSector->m_Polies.GetSize()) && !aCurPoly.empty(); ++nCurPlane)
	{
		const LTPlane &cPlane = pSector->m_Polies.Get(nCurPlane)->m_Plane;
		const CPolyVert *pPrevVert = &aCurPoly[aCurPoly.size() - 1];
		float fPrevDist;
		EPlaneSide ePrevSide = GetPointPlaneSide(pPrevVert->m_Vec, cPlane, fEpsilon, &fPrevDist);

		for (int32 nVert = (int32)aCurPoly.size() - 2;
			ePrevSide == ePlaneSide_On && nVert >= 0; --nVert)
		{
			float fDist;
			ePrevSide = GetPointPlaneSide(aCurPoly[nVert].m_Vec, cPlane, fEpsilon, &fDist);
		}

		if (ePrevSide == ePlaneSide_On)
		{
			if (cPlane.m_Normal.Dot(vNormal) <= 0.0f)
			{
				pDisjoint->insert(pDisjoint->end(), aCurPoly.begin(), aCurPoly.end());
				pDisjointSizes->push_back(aCurPoly.size());
				aCurPoly.resize(0);
				break;
			}
		}
		else
		{
			aIntersectingPoly.resize(0);
			aDisjointPoly.resize(0);

			for (int32 nCurVert = 0; nCurVert < (int32)aCurPoly.size(); ++nCurVert)
			{
				const CPolyVert &cCurVert = aCurPoly[nCurVert];
				float fCurDist;
				EPlaneSide eCurSide = GetPointPlaneSide(cCurVert.m_Vec, cPlane, fEpsilon, &fCurDist);
				if (eCurSide == ePlaneSide_On)
					eCurSide = ePrevSide;

				if (eCurSide != ePrevSide)
				{
					if (fabsf(fPrevDist) < fEpsilon)
					{
						((eCurSide == ePlaneSide_Front) ? aIntersectingPoly : aDisjointPoly).push_back(*pPrevVert);
					}
					else
					{
						float fT = fPrevDist / (fPrevDist - fCurDist);
						CPolyVert cMidVert = static_cast<const SPolyVertLerp *>(pPrevVert)->Lerp(cCurVert, (fT < 0.0f) ? 0.0f : ((fT < 1.0f) ? fT : 1.0f));
						aIntersectingPoly.push_back(cMidVert);
						aDisjointPoly.push_back(cMidVert);
					}
				}

				((eCurSide == ePlaneSide_Front) ? aIntersectingPoly : aDisjointPoly).push_back(cCurVert);

				fPrevDist = fCurDist;
				pPrevVert = &cCurVert;
				ePrevSide = eCurSide;
			}

			if (!aDisjointPoly.empty())
			{
				pDisjoint->insert(pDisjoint->end(), aDisjointPoly.begin(), aDisjointPoly.end());
				pDisjointSizes->push_back(aDisjointPoly.size());
			}

			aIntersectingPoly.swap(aCurPoly);
		}
	}

	*pIntersecting = aCurPoly;
	return pIntersecting->size() != 0;
}

void CPCRenderTreeNode::RemoveCollinearVerts(std::vector<CPolyVert> &aVerts)
{
	uint32 nCurVert = 0;
	while (nCurVert < aVerts.size())
	{
		const CPolyVert &cV0 = aVerts[nCurVert];
		const CPolyVert &cV1 = aVerts[(nCurVert + 1) % aVerts.size()];
		const CPolyVert &cV2 = aVerts[(nCurVert + 2) % aVerts.size()];

		LTVector vEdge = cV2.m_Vec - cV0.m_Vec;
		float fMagSqr = vEdge.MagSqr();
		if (fMagSqr < 0.0001f)
		{
			aVerts.erase(aVerts.begin() + nCurVert);
			if (aVerts.size() < 3)
			{
				aVerts.resize(0);
				return;
			}
		}
		else
		{
			LTVector vEdgeDir = vEdge / LTSqrt(fMagSqr);
			LTVector vToMid = cV1.m_Vec - cV0.m_Vec;
			LTVector vClosest = vEdgeDir * vToMid.Dot(vEdgeDir) + cV0.m_Vec;
			float fDistSqr = (cV1.m_Vec - vClosest).MagSqr();
			if (fDistSqr < 0.0001f)
			{
				aVerts.erase(aVerts.begin() + nCurVert);
				if (aVerts.size() < 3)
				{
					aVerts.resize(0);
					return;
				}
			}
			else
			{
				++nCurVert;
			}
		}
	}
}

static bool DoesBoxOverlap(const LTVector &vMin1, const LTVector &vMax1, const LTVector &vMin2, const LTVector &vMax2, float fEpsilon)
{
	return (vMax1.x + fEpsilon >= vMin2.x) &&
		(vMax1.y + fEpsilon >= vMin2.y) &&
		(vMax1.z + fEpsilon >= vMin2.z) &&
		(vMin1.x - fEpsilon <= vMax2.x) &&
		(vMin1.y - fEpsilon <= vMax2.y) &&
		(vMin1.z - fEpsilon <= vMax2.z);
}

bool CPCRenderTreeNode::FilterWorldPolyIntoSectors(
	const CPrePoly *pPoly,
	const CPreSectorList *pSectors,
	std::vector<CPolyVert> &aOutVerts,
	std::vector<uint32> &aOutSizes,
	std::vector<CSector*> &aOutSectors)
{
	pPoly->CalcExtents(0.0f);

	static std::vector<CPolyVert> aWaitingVerts;
	static std::vector<uint32> aWaitingSizes;
	aWaitingVerts.resize(0);
	aWaitingSizes.resize(0);

	aWaitingVerts.insert(aWaitingVerts.end(), pPoly->VertList(), pPoly->VertList() + pPoly->NumVerts());
	aWaitingSizes.push_back(pPoly->NumVerts());

	static std::vector<CPolyVert> aCurPoly;
	uint32 nCurSector = 0;

	while (!aWaitingVerts.empty())
	{
		aCurPoly.resize(0);
		uint32 nPolySize = aWaitingSizes.back();
		std::vector<CPolyVert>::iterator iPolyStart = aWaitingVerts.end() - nPolySize;
		aCurPoly.insert(aCurPoly.end(), iPolyStart, aWaitingVerts.end());
		aWaitingVerts.erase(iPolyStart, aWaitingVerts.end());
		aWaitingSizes.pop_back();

		bool bFound = false;
		for (; nCurSector != pSectors->GetNumSectors(); ++nCurSector)
		{
			const CSector *pSector = pSectors->GetSector(nCurSector);
			if (DoesBoxOverlap(pPoly->m_vExtentsMin, pPoly->m_vExtentsMax, pSector->m_vMin, pSector->m_vMax, 0.5f))
			{
				static std::vector<CPolyVert> aIntersecting;
				static std::vector<CPolyVert> aDisjoint;
				static std::vector<uint32> aDisjointSizes;
				aIntersecting.resize(0);
				aDisjoint.resize(0);
				aDisjointSizes.resize(0);

				const CPrePlane *pPolyPlane = pPoly->GetSurface()->m_pPlane;
				FilterWorldPolyIntoSector(aCurPoly, pSectors->GetSector(nCurSector), pPolyPlane->m_Normal, 0.5f, &aIntersecting, &aDisjoint, &aDisjointSizes);
				if (!aIntersecting.empty())
				{
					RemoveCollinearVerts(aIntersecting);
					if (!aIntersecting.empty())
					{
						aOutVerts.insert(aOutVerts.end(), aIntersecting.begin(), aIntersecting.end());
						aOutSizes.push_back(aIntersecting.size());
						aOutSectors.push_back(pSectors->GetSector(nCurSector));
					}

					if (!aDisjoint.empty())
					{
						aWaitingVerts.insert(aWaitingVerts.end(), aDisjoint.begin(), aDisjoint.end());
						aWaitingSizes.insert(aWaitingSizes.end(), aDisjointSizes.begin(), aDisjointSizes.end());
						++nCurSector;
					}
					else
					{
						nCurSector = 0;
					}

					bFound = true;
					break;
				}
			}
		}

		if (!bFound)
		{
			RemoveCollinearVerts(aCurPoly);
			if (!aCurPoly.empty())
			{
				aOutVerts.insert(aOutVerts.end(), aCurPoly.begin(), aCurPoly.end());
				aOutSizes.push_back(aCurPoly.size());
				aOutSectors.push_back(NULL);
			}
			nCurSector = 0;
		}
	}

	return true;
}

//////////////////////////////////////////////////////////////////////////////
// CPCRenderTreeNode::SSection implementation

CPCRenderTreeNode::SSection::SSection(const char *pszMaterial, uint32 nNumTris, uint32 nFlags) :
	m_pszMaterial(pszMaterial),
	m_nOrderKey((uint32)-1),
	m_nGlobalMeshIndex((uint32)-1),
	m_nGlobalSectionIndex((uint32)-1),
	m_nFlags(nFlags),
	m_nCount(nNumTris),
	m_nOriginalIndex(0),
	m_nStartVert(0),
	m_nNumVerts(0)
{
	CMaterialFile *pMatFile = CPackMaterialMgr::GetSingleton().GetMaterial(pszMaterial);
	if (pMatFile)
		m_pMaterial = pMatFile->GetMaterialInfo();
	else
		m_pMaterial = NULL;
}

//////////////////////////////////////////////////////////////////////////////
// Tangent space calculation

struct STangentVert
{
	LTVector m_vPos;
	LTVector m_vNormal;
	LTVector m_vTangent;
	LTVector m_vBinormal;
	uint32 m_nSmoothMode;
	bool m_bHandedness;
	uint32 m_nName;
	LTVector2 m_vUV;
	CPCRenderTreeNode::SVertex *m_pVert;
};

static bool SortTangentVerts(const STangentVert &lhs, const STangentVert &rhs)
{
	return lhs.m_vPos.x < rhs.m_vPos.x;
}

static bool IsPolyTangentFlipped(const CPrePoly *pPoly)
{
	const LTVector &vP = pPoly->GetSurface()->m_Texture[0].m_TextureP;
	const LTVector &vQ = pPoly->GetSurface()->m_Texture[0].m_TextureQ;
	LTVector vCross = vP.GetUnit().Cross(vQ.GetUnit()); float fUnused = vCross.y; // never used: an extra read of vCross.y, which VC7.1 counts when ordering the products of the cross product
	return vCross.Dot(pPoly->Normal()) > 0.0f;
}

static void CalcPolyTangentSpace(const CPrePoly *pPoly, LTVector &vTangent, LTVector &vBinormal)
{
	vTangent = pPoly->GetSurface()->m_Texture[0].m_TextureP.GetUnit();
	vBinormal = pPoly->GetSurface()->m_Texture[0].m_TextureQ.GetUnit();

	vTangent = (vTangent - pPoly->Normal() * pPoly->Normal().Dot(vTangent)).GetUnit();
	vBinormal = (vBinormal - pPoly->Normal() * pPoly->Normal().Dot(vBinormal)).GetUnit();
}

void CPCRenderTreeNode::CalcTangentSpace()
{
	uint32 nNumVerts = 0;
	for (uint32 nTriLoop = 0; nTriLoop < m_aTris.size(); ++nTriLoop)
	{
		if (m_aTris[nTriLoop].m_pPoly != &m_ShadowVolumePoly)
			nNumVerts += 3;
	}

	STangentVert *pVerts = new STangentVert[nNumVerts];
	uint32 nCurOut = 0;

	for (uint32 nTriLoop = 0; nTriLoop < m_aTris.size(); ++nTriLoop)
	{
		CTri &cTri = m_aTris[nTriLoop];
		if (cTri.m_pPoly == &m_ShadowVolumePoly)
			continue;

		for (uint32 nCurVert = 0; nCurVert < 3; ++nCurVert)
		{
			uint32 nSmoothMode;
			if (cTri.m_pPoly->m_nRenderFlags & 4)
				nSmoothMode = 1;
			else if (cTri.m_pPoly->m_nRenderFlags & 8)
				nSmoothMode = 2;
			else
				nSmoothMode = 0;

			const LTVector &vNormal = (nSmoothMode != 2) ? cTri.Vert(nCurVert).m_vNormal : cTri.m_pPoly->Normal();

			LTVector vTangent, vBinormal;
			CalcPolyTangentSpace(cTri.m_pPoly, vTangent, vBinormal);

			STangentVert &cOut = pVerts[nCurOut];
			cOut.m_vPos = cTri.Vert(nCurVert).m_vPos;
			cOut.m_vNormal = vNormal;
			cOut.m_vTangent = vTangent;
			cOut.m_vBinormal = vBinormal;
			cOut.m_bHandedness = IsPolyTangentFlipped(cTri.m_pPoly);
			cOut.m_nName = cTri.m_pPoly->m_nName;
			cOut.m_nSmoothMode = nSmoothMode;
			cOut.m_vUV = cTri.Vert(nCurVert).m_vUV[0];
			cOut.m_pVert = &cTri.Vert(nCurVert);
			++nCurOut;
		}
	}

	std::sort(pVerts, pVerts + nNumVerts, SortTangentVerts);

	for (uint32 nCurVert = 0; nCurVert < nCurOut; ++nCurVert)
	{
		const STangentVert &cCur = pVerts[nCurVert];
		LTVector vNormal = cCur.m_vNormal;
		LTVector vTangent = cCur.m_vTangent;
		LTVector vBinormal = cCur.m_vBinormal;

		float fMinX = cCur.m_vPos.x - 0.1f;
		float fMaxX = cCur.m_vPos.x + 0.1f;

		if (nCurVert > 0)
		{
			uint32 nTest = nCurVert;
			do
			{
				--nTest;
				const STangentVert &cTest = pVerts[nTest];
				if (cTest.m_vPos.x < fMinX)
					break;

				if ((cTest.m_nName == cCur.m_nName) &&
					(cTest.m_nSmoothMode == cCur.m_nSmoothMode) &&
					cTest.m_vPos.NearlyEquals(cCur.m_vPos, 0.1f) &&
					((cTest.m_nSmoothMode == 1) || cTest.m_vUV.NearlyEquals(cCur.m_vUV, 0.01f)) &&
					((cTest.m_nSmoothMode == 2) || cTest.m_vNormal.NearlyEquals(cCur.m_vNormal, 0.01f)) &&
					(cTest.m_bHandedness == cCur.m_bHandedness))
				{
					if (cCur.m_nSmoothMode == 2)
						vNormal += cTest.m_vNormal;
					vTangent += cTest.m_vTangent;
					vBinormal += cTest.m_vBinormal;
				}
			}
			while (nTest > 0);
		}

		if (nCurVert < nNumVerts - 1)
		{
			uint32 nTest = nCurVert;
			do
			{
				++nTest;
				const STangentVert &cTest = pVerts[nTest];
				if (cTest.m_vPos.x > fMaxX)
					break;

				if ((cTest.m_nName == cCur.m_nName) &&
					(cTest.m_nSmoothMode == cCur.m_nSmoothMode) &&
					cTest.m_vPos.NearlyEquals(cCur.m_vPos, 0.1f) &&
					((cTest.m_nSmoothMode == 1) || cTest.m_vUV.NearlyEquals(cCur.m_vUV, 0.01f)) &&
					((cTest.m_nSmoothMode == 2) || cTest.m_vNormal.NearlyEquals(cCur.m_vNormal, 0.01f)) &&
					(cTest.m_bHandedness == cCur.m_bHandedness))
				{
					if (cCur.m_nSmoothMode == 2)
						vNormal += cTest.m_vNormal;
					vTangent += cTest.m_vTangent;
					vBinormal += cTest.m_vBinormal;
				}
			}
			while (nTest < nNumVerts - 1);
		}

		if (cCur.m_nSmoothMode == 2)
			vNormal.Normalize();

		bool bValidTangent = (vTangent.MagSqr() > 0.0001f);
		bool bValidBinormal = (vBinormal.MagSqr() > 0.0001f);
		if (!bValidTangent)
		{
			if (!bValidBinormal)
			{
				vTangent = vNormal.BuildOrthonormal();
			}
			else
			{
				float fSign = cCur.m_bHandedness ? -1.0f : 1.0f;
				vTangent = vNormal.Cross(vBinormal) * fSign;
			}
		}

		float fSign = cCur.m_bHandedness ? -1.0f : 1.0f;
		vBinormal = vTangent.Cross(vNormal) * fSign;

		vTangent.Normalize();
		vBinormal.Normalize();

		cCur.m_pVert->m_vNormal = vNormal;
		cCur.m_pVert->m_vTangent = vTangent;
		cCur.m_pVert->m_vBinormal = vBinormal;
	}

	delete[] pVerts;
}

//////////////////////////////////////////////////////////////////////////////
// T-Junction fixing

static bool IsPointOnLine(const LTVector &vLineStart, const LTVector &vLineDir, const LTVector &vPt)
{
	LTVector vOfs = vPt - vLineStart;
	LTVector vProj = vLineDir * vOfs.Dot(vLineDir);
	return (vOfs - vProj).MagSqr() <= (0.1f * 0.1f);
}

static bool DoesTriShareEdgeLine(const CPCRenderTreeNode::CTri &cTri, const LTVector &vP0, const LTVector &vP1)
{
	LTVector vDir = (vP1 - vP0).GetUnit();
	return (IsPointOnLine(vP0, vDir, cTri.m_Vert0.m_vPos) && IsPointOnLine(vP0, vDir, cTri.m_Vert1.m_vPos)) ||
		(IsPointOnLine(vP0, vDir, cTri.m_Vert1.m_vPos) && IsPointOnLine(vP0, vDir, cTri.m_Vert2.m_vPos)) ||
		(IsPointOnLine(vP0, vDir, cTri.m_Vert2.m_vPos) && IsPointOnLine(vP0, vDir, cTri.m_Vert0.m_vPos));
}

static bool IsSameEdge(const LTVector &v0, const LTVector &v1, const LTVector &vStart, const LTVector &vEnd)
{
	const float k_fEpsilon = 0.1f;
	return v0.NearlyEquals(vEnd, k_fEpsilon) && v1.NearlyEquals(vStart, k_fEpsilon);
}

static bool HasMatchingEdge(const CPCRenderTreeNode::CTri &cTri, const LTVector &vStart, const LTVector &vEnd)
{
	return IsSameEdge(cTri.m_Vert0.m_vPos, cTri.m_Vert1.m_vPos, vStart, vEnd) ||
		IsSameEdge(cTri.m_Vert1.m_vPos, cTri.m_Vert2.m_vPos, vStart, vEnd) ||
		IsSameEdge(cTri.m_Vert2.m_vPos, cTri.m_Vert0.m_vPos, vStart, vEnd);
}

void CPCRenderTreeNode::FixTJunctions()
{
	const float k_fDuplicateVertexEpsilon = 0.1f;

	CVectorOctreeNode sVectorOctree;
	SVectorRange sOctreeRange;

	TTriList::iterator iCurTri = m_aTris.begin();
	for (; iCurTri != m_aTris.end(); ++iCurTri)
	{
		for (uint32 nCurVert = 0; nCurVert < 3; ++nCurVert)
		{
			sOctreeRange.Expand(iCurTri->Vert(nCurVert).m_vPos);
		}
	}

	uint32 nCurTriIndex = 0;
	iCurTri = m_aTris.begin();
	for (; iCurTri != m_aTris.end(); ++iCurTri, ++nCurTriIndex)
	{
		LTVector vOldFacing = (iCurTri->Vert(0).m_vPos - iCurTri->Vert(1).m_vPos).Cross(iCurTri->Vert(2).m_vPos - iCurTri->Vert(1).m_vPos);

		bool bSnapped = false;
		for (uint32 nCurVert = 0; nCurVert < 3; ++nCurVert)
		{
			LTVector vPos = iCurTri->Vert(nCurVert).m_vPos;
			LTVector vClosest;
			if (sVectorOctree.FindClosestVector(sOctreeRange, vPos, k_fDuplicateVertexEpsilon, &vClosest))
			{
				iCurTri->Vert(nCurVert).m_vPos = vClosest;
				bSnapped = true;
			}
			sVectorOctree.AddVector(sOctreeRange, iCurTri->Vert(nCurVert).m_vPos, nCurTriIndex);
		}

		if (bSnapped)
		{
			LTVector vNewFacing = (iCurTri->Vert(0).m_vPos - iCurTri->Vert(1).m_vPos).Cross(iCurTri->Vert(2).m_vPos - iCurTri->Vert(1).m_vPos);
			if (vNewFacing.Dot(vOldFacing) < 0.0f)
				iCurTri->Flip();
		}
	}

	TTriList aNewTriList;
	typedef std::stack<CTri> TTriStack;
	TTriStack aWaitingTris;

	TTriList::const_iterator iCurInputTri = m_aTris.begin();
	for (uint32 nInputTriIndex = 0; iCurInputTri != m_aTris.end(); ++iCurInputTri, ++nInputTriIndex)
	{
		if (iCurInputTri->Vert(0).m_vPos.NearlyEquals(iCurInputTri->Vert(1).m_vPos, k_fDuplicateVertexEpsilon) ||
			iCurInputTri->Vert(0).m_vPos.NearlyEquals(iCurInputTri->Vert(2).m_vPos, k_fDuplicateVertexEpsilon) ||
			iCurInputTri->Vert(2).m_vPos.NearlyEquals(iCurInputTri->Vert(1).m_vPos, k_fDuplicateVertexEpsilon))
			continue;

		aWaitingTris.push(*iCurInputTri);

		while (!aWaitingTris.empty())
		{
			CTri cCurTri = aWaitingTris.top();
			aWaitingTris.pop();

			bool bFoundTJunc = false;

			SVectorRange sTriRange;
			sTriRange.Expand(cCurTri.m_Vert0.m_vPos);
			sTriRange.Expand(cCurTri.m_Vert1.m_vPos);
			sTriRange.Expand(cCurTri.m_Vert2.m_vPos);
			sTriRange.Expand(k_fDuplicateVertexEpsilon);

			static CVectorOctreeNode::TVertexList aCandidateVertices;
			aCandidateVertices.resize(0);

			if (sVectorOctree.FindVectorsInRange(sOctreeRange, sTriRange, &aCandidateVertices))
			{
				uint32 nIgnoreEdgeMask = 0;
				for (CVectorOctreeNode::TVertexList::const_iterator iVert = aCandidateVertices.begin(); iVert != aCandidateVertices.end(); ++iVert)
				{
					if (iVert->m_nIndex == nInputTriIndex)
						continue;
					const CTri &cOtherTri = m_aTris[iVert->m_nIndex];
					for (uint32 nEdge = 0; nEdge < 3; ++nEdge)
					{
						if (HasMatchingEdge(cOtherTri, cCurTri.Vert(nEdge).m_vPos, cCurTri.Vert((nEdge + 1) % 3).m_vPos))
							nIgnoreEdgeMask |= (1 << nEdge);
					}
				}

				CTri cLeftTri, cRightTri;
				for (CVectorOctreeNode::TVertexList::const_iterator iVert = aCandidateVertices.begin(); iVert != aCandidateVertices.end(); ++iVert)
				{
					if (iVert->m_nIndex == nInputTriIndex)
						continue;
					const CTri &cOtherTri = m_aTris[iVert->m_nIndex];
					if (!DoesTriShareEdgeLine(cOtherTri, cCurTri.m_Vert0.m_vPos, cCurTri.m_Vert1.m_vPos) &&
						!DoesTriShareEdgeLine(cOtherTri, cCurTri.m_Vert1.m_vPos, cCurTri.m_Vert2.m_vPos) &&
						!DoesTriShareEdgeLine(cOtherTri, cCurTri.m_Vert2.m_vPos, cCurTri.m_Vert0.m_vPos))
						continue;

					if (FixTJuncOnTri(cCurTri, iVert->m_vPos, &cLeftTri, &cRightTri, nIgnoreEdgeMask))
					{
						bFoundTJunc = true;
						aWaitingTris.push(cLeftTri);
						aWaitingTris.push(cRightTri);
						break;
					}
				}
			}

			if (!bFoundTJunc)
				aNewTriList.push_back(cCurTri);
		}
	}

	m_aTris.swap(aNewTriList);
	UpdateSectionList();
}

//////////////////////////////////////////////////////////////////////////////
// Shadow volume generation

void CPCRenderTreeNode::CacheReOrder()
{
	TSectionList::iterator iCurSection = m_aSections.begin();
	TIndexTriList::const_iterator iCurTri = m_Tris.begin();

	typedef std::vector<uint16> TIndex16List;
	TIndex16List aIndices;

	TIndexTriList aNewTris;
	aNewTris.reserve(m_Tris.size());

	SetCacheSize(24);
	SetListsOnly(true);

	for (; iCurSection != m_aSections.end(); ++iCurSection)
	{
		uint32 nTrisLeft = iCurSection->m_nCount;
		aIndices.reserve(nTrisLeft * 3);
		aIndices.resize(0);

		for (; (iCurTri != m_Tris.end()) && nTrisLeft; ++iCurTri, --nTrisLeft)
		{
			if ((iCurTri->m_nIndex[0] != iCurTri->m_nIndex[1]) &&
				(iCurTri->m_nIndex[0] != iCurTri->m_nIndex[2]) &&
				(iCurTri->m_nIndex[1] != iCurTri->m_nIndex[2]))
			{
				aIndices.push_back((uint16)iCurTri->m_nIndex[0]);
				aIndices.push_back((uint16)iCurTri->m_nIndex[1]);
				aIndices.push_back((uint16)iCurTri->m_nIndex[2]);
			}
		}

		PrimitiveGroup *pGroup;
		uint16 nNumGroups;
#line 1055
		LTMemPushMemoryContext(__FILE__, __LINE__, 0);
		GenerateStrips(&aIndices[0], aIndices.size(), &pGroup, &nNumGroups, false);
		LTMemPopMemoryContext();


#line 1056
		ASSERT(nNumGroups == 1);
		ASSERT(pGroup[0].type == PT_LIST);

		if (aIndices.size() == pGroup[0].numIndices)
		{
			const uint16 *pCurIndex = pGroup[0].indices;
			const uint16 *pEndIndex = pCurIndex + pGroup[0].numIndices;
			for (; pCurIndex != pEndIndex; pCurIndex += 3)
			{
				aNewTris.push_back(STriangle(pCurIndex[0], pCurIndex[1], pCurIndex[2]));
			}
			iCurSection->m_nCount = pGroup[0].numIndices / 3;
		}
		else
		{
			TIndex16List::const_iterator iCurIndex = aIndices.begin();
			for (; iCurIndex != aIndices.end(); iCurIndex += 3)
			{
				aNewTris.push_back(STriangle(iCurIndex[0], iCurIndex[1], iCurIndex[2]));
			}
			iCurSection->m_nCount = aIndices.size() / 3;
		}

		delete[] pGroup;
	}

	m_Tris.swap(aNewTris);
}

void CPCRenderTreeNode::StitchAdjacentTris(
	const CTri &cTri1,
	const CTri &cTri2,
	uint32 nEdgeV0,
	uint32 nEdgeV1,
	bool bDoubleSided,
	const CTri &cTemplate,
	TTriList &aOutTris)
{
	uint32 nMatchIdx;
	if (cTri2.FindVert(cTri1.Vert(nEdgeV0).m_vPos, 0.01f, &nMatchIdx) &&
		cTri2.FindVert(cTri1.Vert(nEdgeV1).m_vPos, 0.01f, &nMatchIdx))
	{
		CTri cNewTri(cTemplate);

		cNewTri.m_Vert0.m_vPos = cTri1.Vert(nEdgeV0).m_vPos;
		cNewTri.m_Vert0.m_vNormal = cTri1.m_pPoly->Normal();

		cNewTri.m_Vert1.m_vPos = cTri2.Vert(nMatchIdx).m_vPos;
		cNewTri.m_Vert1.m_vNormal = cTri2.m_pPoly->Normal();

		cNewTri.m_Vert2.m_vPos = cTri1.Vert(nEdgeV1).m_vPos;
		cNewTri.m_Vert2.m_vNormal = cTri1.m_pPoly->Normal();

		aOutTris.push_back(cNewTri);

		if (bDoubleSided)
		{
			cNewTri.m_Vert0.m_vNormal *= -1.0f;
			cNewTri.m_Vert1.m_vNormal *= -1.0f;
			cNewTri.m_Vert2.m_vNormal *= -1.0f;
			std::swap(cNewTri.m_Vert1, cNewTri.m_Vert2);
			aOutTris.push_back(cNewTri);
		}
	}
	else
	{
#line 1164
		ASSERT(!"Adjacent triangle found without matching vertices");
	}
}

void CPCRenderTreeNode::CapOpenEdge(
	const CTri &cTri,
	const CTri &cTemplate,
	uint32 nEdgeV0,
	uint32 nEdgeV1,
	TTriList &aOutTris)
{
	CTri cNewTri(cTemplate);

	cNewTri.m_Vert0.m_vPos = cTri.Vert(nEdgeV0).m_vPos;
	cNewTri.m_Vert0.m_vNormal = cTri.m_pPoly->Normal();

	cNewTri.m_Vert1.m_vPos = cTri.Vert(nEdgeV1).m_vPos;
	cNewTri.m_Vert1.m_vNormal = -cTri.m_pPoly->Normal();

	cNewTri.m_Vert2.m_vPos = cTri.Vert(nEdgeV1).m_vPos;
	cNewTri.m_Vert2.m_vNormal = cTri.m_pPoly->Normal();

	aOutTris.push_back(cNewTri);

	cNewTri.m_Vert0.m_vPos = cTri.Vert(nEdgeV0).m_vPos;
	cNewTri.m_Vert0.m_vNormal = cTri.m_pPoly->Normal();

	cNewTri.m_Vert1.m_vPos = cTri.Vert(nEdgeV0).m_vPos;
	cNewTri.m_Vert1.m_vNormal = -cTri.m_pPoly->Normal();

	cNewTri.m_Vert2.m_vPos = cTri.Vert(nEdgeV1).m_vPos;
	cNewTri.m_Vert2.m_vNormal = -cTri.m_pPoly->Normal();

	aOutTris.push_back(cNewTri);
}

bool CPCRenderTreeNode::TraceConnectedTris(uint32 nStartTri, const std::vector<STriangle> &aAdjacent, std::vector<bool> &aVisited)
{
	bool bClosed = true;
	aVisited.resize(aAdjacent.size(), false);

	std::stack<uint32> aTriStack;
	aTriStack.push(nStartTri);
	aVisited[nStartTri] = true;

	while (!aTriStack.empty())
	{
		uint32 nCurTri = aTriStack.top();
		aTriStack.pop();

		const CPCRenderTreeNode::STriangle &cAdj = aAdjacent[nCurTri];
		if (cAdj.m_nIndex[0] == (uint32)-1)
		{
			bClosed = false;
		}
		else if (!aVisited[cAdj.m_nIndex[0]])
		{
			aTriStack.push(cAdj.m_nIndex[0]);
			aVisited[cAdj.m_nIndex[0]] = true;
		}

		if (cAdj.m_nIndex[1] == (uint32)-1)
		{
			bClosed = false;
		}
		else if (!aVisited[cAdj.m_nIndex[1]])
		{
			aTriStack.push(cAdj.m_nIndex[1]);
			aVisited[cAdj.m_nIndex[1]] = true;
		}

		if (cAdj.m_nIndex[2] == (uint32)-1)
		{
			bClosed = false;
		}
		else if (!aVisited[cAdj.m_nIndex[2]])
		{
			aTriStack.push(cAdj.m_nIndex[2]);
			aVisited[cAdj.m_nIndex[2]] = true;
		}
	}

	return bClosed;
}



void CPCRenderTreeNode::FindClosedHulls(
	const std::vector<STriangle> &aAdjacent,
	const std::vector<uint32> &aTriIndices,
	std::vector<bool> &aOutwardHulls,
	std::vector<bool> &aClosedHulls)
{
	aClosedHulls.resize(aAdjacent.size(), false);
	aOutwardHulls.resize(aAdjacent.size(), false);

	std::vector<bool> aProcessed;
	aProcessed.resize(aClosedHulls.size(), false);

	for (uint32 nCurTri = 0; nCurTri != aClosedHulls.size(); ++nCurTri)
	{
		if (!aProcessed[nCurTri])
		{
			std::vector<bool> aCurHull;
			if (TraceConnectedTris(nCurTri, aAdjacent, aCurHull))
			{
				BitwiseOr(aClosedHulls, aCurHull);
				if (IsClosedHullOutward(nCurTri, aTriIndices, aCurHull))
					BitwiseOr(aOutwardHulls, aCurHull);
			}
			BitwiseOr(aProcessed, aCurHull);
		}
	}
}









static void ClearTriVerts(CPCRenderTreeNode::CTri &cTri)
{
	for (uint32 nInitVert = 0; nInitVert < 3; ++nInitVert)
		cTri.Vert(nInitVert).Init();
}

struct SEdge
{
	SEdge() {}
	SEdge(const SEdge &cOther) : m_nStart(cOther.m_nStart), m_nEnd(cOther.m_nEnd) {}
	SEdge(uint32 nStart, uint32 nEnd) : m_nStart(nStart), m_nEnd(nEnd) {}
	bool operator<(const SEdge &cOther) const
	{
		return (m_nStart < cOther.m_nStart) || ((m_nStart == cOther.m_nStart) && (m_nEnd < cOther.m_nEnd));
	}
	uint32 m_nStart, m_nEnd;
};

// a vertex of the shadow volume: only the position counts (name of the struct is ours)
struct SShadowVertex
{
	SShadowVertex(const CPCRenderTreeNode::SVertex &cVert) : m_vPos(cVert.m_vPos) {}

	bool operator==(const SShadowVertex &cOther) const
	{
		return m_vPos.NearlyEquals(cOther.m_vPos, 0.01f);
	}

	LTVector m_vPos;
};

template <class TVertex>
uint32 FindVertIndex(CPCRenderTreeNode::COptData *pOptData, const TVertex &cVert, std::vector<TVertex> &aVerts)
{
	uint32 nVecHash = pOptData->GetVectorBucket(cVert.m_vPos);
	TIndexList &vVecList = pOptData->m_aVectorBuckets[nVecHash];
	for (uint32 nCurIndex = 0; nCurIndex < vVecList.size(); ++nCurIndex)
	{
		uint32 nVertIndex = vVecList[nCurIndex];
		if (cVert == aVerts[nVertIndex])
			return nVertIndex;
	}
	vVecList.push_back(aVerts.size());
	aVerts.push_back(cVert);
	return aVerts.size() - 1;
}



void CPCRenderTreeNode::CreateShadowVolume(uint32 nShadowLOD)
{
	CTri cTemplate;
	ClearTriVerts(cTemplate);
	cTemplate.m_pPoly = &m_ShadowVolumePoly;
	cTemplate.m_nSection = AddSection(&m_ShadowVolumePoly, 0, nShadowLOD);

	COptData *pOptData = new COptData(this);

	std::vector<SShadowVertex> aVerts;
	std::vector<STriangle> aShadowTris;
	aShadowTris.reserve(m_aTris.size());

	std::vector<uint32> aTriIndices;
	aTriIndices.reserve(m_aTris.size());

	for (uint32 nCurTri = 0; nCurTri < m_aTris.size(); ++nCurTri)
	{
		const CTri &cTri = m_aTris[nCurTri];
		uint32 nFlags = cTri.m_pPoly->GetSurface()->m_nSurfaceFlags;
		if (!(nFlags & 0x40))
			continue;
		if (((nFlags >> 16) & 3) != nShadowLOD)
			continue;
		if (m_aSections[cTri.m_nSection].m_pMaterial == m_pShadowVolumeMaterial)
			continue;

		aShadowTris.push_back(STriangle(
			FindVertIndex(pOptData, SShadowVertex(cTri.m_Vert0), aVerts),
			FindVertIndex(pOptData, SShadowVertex(cTri.m_Vert1), aVerts),
			FindVertIndex(pOptData, SShadowVertex(cTri.m_Vert2), aVerts)));
		aTriIndices.push_back(nCurTri);
	}

	delete pOptData;

	if (aShadowTris.empty())
		return;

	std::vector<bool> aDuplicateEdge[3];
	aDuplicateEdge[0].resize(aShadowTris.size(), false);
	aDuplicateEdge[1].resize(aShadowTris.size(), false);
	aDuplicateEdge[2].resize(aShadowTris.size(), false);

	typedef SEdge TEdgeKey;
	typedef std::map<TEdgeKey, uint32> TEdgeMap;
	TEdgeMap cEdgeMap;

	for (uint32 nCurTri = 0; nCurTri < aShadowTris.size(); ++nCurTri)
	{
		const STriangle &cTri = aShadowTris[nCurTri];

		if (cEdgeMap.find(TEdgeKey(cTri.m_nIndex[0], cTri.m_nIndex[1])) != cEdgeMap.end())
			aDuplicateEdge[0][nCurTri] = true;
		else
			cEdgeMap[TEdgeKey(cTri.m_nIndex[0], cTri.m_nIndex[1])] = nCurTri;

		if (cEdgeMap.find(TEdgeKey(cTri.m_nIndex[1], cTri.m_nIndex[2])) != cEdgeMap.end())
			aDuplicateEdge[1][nCurTri] = true;
		else
			cEdgeMap[TEdgeKey(cTri.m_nIndex[1], cTri.m_nIndex[2])] = nCurTri;

		if (cEdgeMap.find(TEdgeKey(cTri.m_nIndex[2], cTri.m_nIndex[0])) != cEdgeMap.end())
			aDuplicateEdge[2][nCurTri] = true;
		else
			cEdgeMap[TEdgeKey(cTri.m_nIndex[2], cTri.m_nIndex[0])] = nCurTri;
	}

	std::vector<STriangle> aAdjacent;
	aAdjacent.reserve(aShadowTris.size());

	for (std::vector<STriangle>::const_iterator iTri = aShadowTris.begin(); iTri != aShadowTris.end(); ++iTri)
	{
		uint32 nTriIdx = iTri - aShadowTris.begin();
		STriangle cAdj;

		if (aDuplicateEdge[0][nTriIdx])
			cAdj.m_nIndex[0] = (uint32)-1;
		else
		{
			TEdgeMap::const_iterator iFound = cEdgeMap.find(TEdgeKey(iTri->m_nIndex[1], iTri->m_nIndex[0]));
			cAdj.m_nIndex[0] = (iFound != cEdgeMap.end()) ? iFound->second : (uint32)-1;
		}

		if (aDuplicateEdge[1][nTriIdx])
			cAdj.m_nIndex[1] = (uint32)-1;
		else
		{
			TEdgeMap::const_iterator iFound = cEdgeMap.find(TEdgeKey(iTri->m_nIndex[2], iTri->m_nIndex[1]));
			cAdj.m_nIndex[1] = (iFound != cEdgeMap.end()) ? iFound->second : (uint32)-1;
		}

		if (aDuplicateEdge[2][nTriIdx])
			cAdj.m_nIndex[2] = (uint32)-1;
		else
		{
			TEdgeMap::const_iterator iFound = cEdgeMap.find(TEdgeKey(iTri->m_nIndex[0], iTri->m_nIndex[2]));
			cAdj.m_nIndex[2] = (iFound != cEdgeMap.end()) ? iFound->second : (uint32)-1;
		}

		aAdjacent.push_back(cAdj);
	}

	for (std::vector<STriangle>::iterator iAdj = aAdjacent.begin(); iAdj != aAdjacent.end(); ++iAdj)
	{
		uint32 nIdx = iAdj - aAdjacent.begin();
		if (iAdj->m_nIndex[0] != (uint32)-1)
		{
			const STriangle &cOther = aAdjacent[iAdj->m_nIndex[0]];
			if ((nIdx != cOther.m_nIndex[0]) && (nIdx != cOther.m_nIndex[1]) && (nIdx != cOther.m_nIndex[2]))
				iAdj->m_nIndex[0] = (uint32)-1;
		}
		if (iAdj->m_nIndex[1] != (uint32)-1)
		{
			const STriangle &cOther = aAdjacent[iAdj->m_nIndex[1]];
			if ((nIdx != cOther.m_nIndex[0]) && (nIdx != cOther.m_nIndex[1]) && (nIdx != cOther.m_nIndex[2]))
				iAdj->m_nIndex[1] = (uint32)-1;
		}
		if (iAdj->m_nIndex[2] != (uint32)-1)
		{
			const STriangle &cOther = aAdjacent[iAdj->m_nIndex[2]];
			if ((nIdx != cOther.m_nIndex[0]) && (nIdx != cOther.m_nIndex[1]) && (nIdx != cOther.m_nIndex[2]))
				iAdj->m_nIndex[2] = (uint32)-1;
		}
	}

	std::vector<bool> aClosedHulls;
	std::vector<bool> aOutwardHulls;
	FindClosedHulls(aAdjacent, aTriIndices, aOutwardHulls, aClosedHulls);

	uint32 nShadowOnlyTris = 0;
	TTriList aNewTris;

	for (uint32 nCurTri = 0; nCurTri < aShadowTris.size(); ++nCurTri)
	{
		const CTri &cTri = m_aTris[aTriIndices[nCurTri]];
		uint32 nFlags = cTri.m_pPoly->GetSurface()->m_nSurfaceFlags;
		if (((nFlags & 0x22) == 0) && ((nFlags & 0x40) != 0))
			++nShadowOnlyTris;

		cTemplate.m_Vert0.m_vPos = cTri.m_Vert0.m_vPos;
		cTemplate.m_Vert0.m_vNormal = cTri.m_pPoly->Normal();
		cTemplate.m_Vert1.m_vPos = cTri.m_Vert1.m_vPos;
		cTemplate.m_Vert1.m_vNormal = cTri.m_pPoly->Normal();
		cTemplate.m_Vert2.m_vPos = cTri.m_Vert2.m_vPos;
		cTemplate.m_Vert2.m_vNormal = cTri.m_pPoly->Normal();
		aNewTris.push_back(cTemplate);

		if (!aOutwardHulls[nCurTri])
		{
			cTemplate.m_Vert0.m_vPos = cTri.m_Vert0.m_vPos;
			cTemplate.m_Vert0.m_vNormal = -cTri.m_pPoly->Normal();
			cTemplate.m_Vert1.m_vPos = cTri.m_Vert2.m_vPos;
			cTemplate.m_Vert1.m_vNormal = -cTri.m_pPoly->Normal();
			cTemplate.m_Vert2.m_vPos = cTri.m_Vert1.m_vPos;
			cTemplate.m_Vert2.m_vNormal = -cTri.m_pPoly->Normal();
			aNewTris.push_back(cTemplate);
		}

		const STriangle &cAdj = aAdjacent[nCurTri];
		if (cAdj.m_nIndex[0] != (uint32)-1)
			StitchAdjacentTris(cTri, m_aTris[aTriIndices[cAdj.m_nIndex[0]]], 0, 1, !aOutwardHulls[nCurTri], cTemplate, aNewTris);
		else
			CapOpenEdge(cTri, cTemplate, 0, 1, aNewTris);

		if (cAdj.m_nIndex[1] != (uint32)-1)
			StitchAdjacentTris(cTri, m_aTris[aTriIndices[cAdj.m_nIndex[1]]], 1, 2, !aOutwardHulls[nCurTri], cTemplate, aNewTris);
		else
			CapOpenEdge(cTri, cTemplate, 1, 2, aNewTris);

		if (cAdj.m_nIndex[2] != (uint32)-1)
			StitchAdjacentTris(cTri, m_aTris[aTriIndices[cAdj.m_nIndex[2]]], 2, 0, !aOutwardHulls[nCurTri], cTemplate, aNewTris);
		else
			CapOpenEdge(cTri, cTemplate, 2, 0, aNewTris);
	}

	AddSection(&m_ShadowVolumePoly, aNewTris.size(), nShadowLOD);

	m_pTree->AddShadowCounts(m_aTris.size() - nShadowOnlyTris, aNewTris.size());

	m_aTris.insert(m_aTris.end(), aNewTris.begin(), aNewTris.end());
}

//////////////////////////////////////////////////////////////////////////////
// Optimization & cache reordering



void CPCRenderTreeNode::Optimize()
{
	CreateShadowVolume(0);
	CreateShadowVolume(1);
	CreateShadowVolume(2);

	RemoveInvisibleTris();
	UpdateSectionList();

	COptData *pOptData = new COptData(this);

	for (uint32 nSectionIndex = 0; nSectionIndex < m_aSections.size(); ++nSectionIndex)
		m_aSections[nSectionIndex].m_nOriginalIndex = nSectionIndex;

	std::sort(m_aSections.begin(), m_aSections.end());

	m_Verts.resize(0);

	for (uint32 nCurSection = 0; nCurSection < m_aSections.size(); ++nCurSection)
	{
		SSection &cCurSection = m_aSections[nCurSection];

		pOptData->Clear();

		cCurSection.m_nStartVert = m_Verts.size();

		uint32 nSectionAdded = 0;
		for (TTriList::const_iterator iCurTri = m_aTris.begin(); iCurTri != m_aTris.end(); ++iCurTri)
		{
			if (iCurTri->m_nSection != cCurSection.m_nOriginalIndex)
				continue;

			uint32 aIndices[3];
			for (uint32 nVert = 0; nVert < 3; ++nVert)
			{
				SVertex cVert(iCurTri->Vert(nVert));
				aIndices[nVert] = FindVertIndex(pOptData, cVert, m_Verts);
			}

			++nSectionAdded;
			m_Tris.push_back(STriangle(aIndices[0], aIndices[1], aIndices[2]));
		}

#line 984
		LTASSERT(nSectionAdded == cCurSection.m_nCount, "Section sort mismatch encountered!");
		cCurSection.m_nCount = nSectionAdded;
		cCurSection.m_nNumVerts = m_Verts.size() - cCurSection.m_nStartVert;
	}

	delete pOptData;

	std::vector<uint32> aReorder;
	aReorder.resize(m_aSections.size(), m_aSections.size());
	for (uint32 nReorderSection = 0; nReorderSection < m_aSections.size(); ++nReorderSection)
	{




		ASSERT(m_aSections[nReorderSection].m_nOriginalIndex < aReorder.size());
		aReorder[m_aSections[nReorderSection].m_nOriginalIndex] = nReorderSection;
		m_aSections[nReorderSection].m_nOriginalIndex = nReorderSection;
	}

	for (uint32 nCurTri = 0; nCurTri < m_aTris.size(); ++nCurTri)
	{
		CTri &cCurTri = m_aTris[nCurTri];

		ASSERT(cCurTri.m_nSection < aReorder.size());
		ASSERT(aReorder[cCurTri.m_nSection] < m_aSections.size());
		cCurTri.m_nSection = aReorder[cCurTri.m_nSection];
	}

	if (g_pGlobs->m_bOptimizeVertices)
		CacheReOrder();
}

CPCRenderTreeNode::CPCRenderTreeNode(CPCRenderTree *pTree) :
	m_pTree(pTree),
	m_pSector(NULL),
	m_nReserved0(0)
{
	m_ShadowVolumeSurface.m_pMaterialName = "engine\\shadowvolume.Mat00";
	m_ShadowVolumePoly.m_pSurface = &m_ShadowVolumeSurface;

	CMaterialFile *pMatFile = CPackMaterialMgr::GetSingleton().GetMaterial("engine\\shadowvolume.Mat00");
	if (pMatFile)
	{
		m_pShadowVolumeMaterial = pMatFile->GetMaterialInfo();
	}
	else
	{
		static bool s_bFirstError = true;
		if (s_bFirstError)
		{
			ReportError("Unable to load shadow volume material %s", m_ShadowVolumeSurface.m_pMaterialName);
			s_bFirstError = false;
		}
		m_pShadowVolumeMaterial = NULL;
	}
}

CPCRenderTreeNode::~CPCRenderTreeNode()
{
}

void CPCRenderTreeNode::AddPoly(const CPrePoly *pPoly, const CPreSectorList *pSectors)
{
	uint32 nFlags = pPoly->GetSurface()->m_nSurfaceFlags;
	uint32 nPolyType;
	if (nFlags & 0x02)
		nPolyType = 2;
	else if (nFlags & 0x20)
		nPolyType = 1;
	else if (nFlags & 0x40)
		nPolyType = 3;
	else
		return;

	static std::vector<CPolyVert> aPolyVerts;
	static std::vector<uint32> aPolySizes;
	static std::vector<CSector*> aPolySectors;

	if (pSectors)
	{
		aPolyVerts.resize(0);
		aPolySizes.resize(0);
		aPolySectors.resize(0);
		FilterWorldPolyIntoSectors(pPoly, pSectors, aPolyVerts, aPolySizes, aPolySectors);
	}
	else
	{
		uint32 nNumVerts = pPoly->NumVerts();
		aPolyVerts.resize(nNumVerts);
		aPolySizes.resize(1);
		aPolySectors.resize(1);
		for (uint32 nCurVert = 0; nCurVert < nNumVerts; ++nCurVert)
			aPolyVerts[nCurVert] = pPoly->Vert(nCurVert);
		aPolySizes[0] = nNumVerts;
		aPolySectors[0] = NULL;
	}

#line 504
	LTASSERT(aPolySizes.size() == aPolySectors.size(), "Error: Mismatch in the vertex counts and sectors when subdividing a triangle into sectors");

	if (nPolyType == 2)
	{
		uint32 nStartVert = 0;
		for (uint32 nCurPoly = 0; nCurPoly < aPolySizes.size(); ++nCurPoly)
		{
			uint32 nPolySize = aPolySizes[nCurPoly];
			if (nPolySize >= 3)
			{
				m_SkyPortals.push_back(CRawPoly(aPolySectors[nCurPoly], aPolyVerts, nStartVert, nPolySize, LTPlane(pPoly->Normal(), pPoly->Dist())));
			}
			nStartVert += nPolySize;
		}
	}
	else
	{
		uint32 nTotalTris = 0;
		for (std::vector<uint32>::const_iterator iSize = aPolySizes.begin(); iSize != aPolySizes.end(); ++iSize)
		{
			if (aPolySizes.size() >= 3)
				nTotalTris += *iSize - 2;
		}

		uint32 nSection = AddSection(pPoly, nTotalTris, 3);

		uint32 nStartVert = 0;
		for (uint32 nCurPoly = 0; nCurPoly < aPolySizes.size(); ++nCurPoly)
		{
			uint32 nPolySize = aPolySizes[nCurPoly];
			if (nPolySize >= 3)
			{
				SVertex v0(aPolyVerts[nStartVert], pPoly);

				for (uint32 nAddLoop = 2; nAddLoop < nPolySize; ++nAddLoop)
				{
					CTri cTri(v0,
						SVertex((&aPolyVerts[0])[nStartVert + nAddLoop - 1], pPoly),
						SVertex((&aPolyVerts[0])[nStartVert + nAddLoop], pPoly),
						pPoly, nSection,
						((nAddLoop == 2) ? CTri::k_nExterior0 : 0) | CTri::k_nExterior1 | ((nAddLoop == nPolySize - 1) ? CTri::k_nExterior2 : 0),
						aPolySectors[nCurPoly]);

					LTVector vE1 = cTri.Vert(1).m_vPos - cTri.Vert(0).m_vPos;
					LTVector vE2 = cTri.Vert(2).m_vPos - cTri.Vert(0).m_vPos;
					float fLen1Sqr = vE1.MagSqr();
					float fLen2Sqr = vE2.MagSqr();
					static const float kfMinDistSqr = LTSqr(0.1f);
					if ((fLen1Sqr >= kfMinDistSqr) && (fLen2Sqr >= kfMinDistSqr))
					{
						LTVector vLong = (fLen1Sqr >= fLen2Sqr) ? vE1 : vE2;
						LTVector vShort = (fLen1Sqr >= fLen2Sqr) ? vE2 : vE1;
						LTVector vUnit = vLong.GetUnit();
						float fDot = vUnit.Dot(vShort);
						LTVector vPerp = vShort - vUnit * fDot;
						float fPerpDistSqr = vPerp.MagSqr();
						if (fPerpDistSqr >= kfMinDistSqr)
							m_aTris.push_back(cTri);
					}
				}
			}
			nStartVert += nPolySize;
		}
	}
}

// Vertex declaration of the packed world vertex (D3DVERTEXELEMENT9 layout), retail data at 0x1009C0F0.
// stream, offset, type, method, usage, usage index
SVertexDeclElement g_WorldVertexDecl[] =
{
	{ 0,    0,    2,  0, 0,  0 },	// FLOAT3   POSITION
	{ 0,    12,   1,  0, 5,  0 },	// FLOAT2   TEXCOORD0
	{ 0,    20,   1,  0, 5,  1 },	// FLOAT2   TEXCOORD1
	{ 0,    28,   1,  0, 5,  2 },	// FLOAT2   TEXCOORD2
	{ 0,    36,   1,  0, 5,  3 },	// FLOAT2   TEXCOORD3
	{ 0,    44,   4,  0, 10, 0 },	// D3DCOLOR COLOR
	{ 0,    48,   2,  0, 3,  0 },	// FLOAT3   NORMAL
	{ 0,    60,   2,  0, 6,  0 },	// FLOAT3   TANGENT
	{ 0,    72,   2,  0, 7,  0 },	// FLOAT3   BINORMAL
	{ 0xFF, 0,    17, 0, 0,  0 }	// D3DDECL_END
};
