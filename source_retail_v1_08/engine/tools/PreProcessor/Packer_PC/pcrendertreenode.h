//////////////////////////////////////////////////////////////////////////////
// Render tree node representation of the PC world

#ifndef __PCRENDERTREENODE_H__
#define __PCRENDERTREENODE_H__

class ILTOutConverter;
class CPreWorld;
class CPrePoly;
class CPolyVert;
class CPCRenderTree;
class CSector;
class CPreSectorList;
class CStreamingRegion;

#include "prepoly.h"
#include "presurface.h"

#include <string>
#include <vector>

#include "VertexFormatMgr.h"

extern SVertexDeclElement g_WorldVertexDecl[];

#include "PackMaterial.h"

class CPCRenderTreeNode
{
public:
	CPCRenderTreeNode(CPCRenderTree *pTree);
	~CPCRenderTreeNode();

	struct SSection
	{
		SSection(const char *pszMaterial, uint32 nNumTris, uint32 nFlags);

		bool operator==(const SSection &cOther) const
		{
			return LTStrIEquals(m_pszMaterial, cOther.m_pszMaterial) &&
				(m_nFlags == cOther.m_nFlags);
		}

		bool operator<(const SSection &cOther) const
		{
			int32 nCmp = LTStrICmp(m_pszMaterial, cOther.m_pszMaterial);
			if (nCmp != 0)
				return nCmp < 0;
			return (int32)m_nFlags < (int32)cOther.m_nFlags;
		}

		const char *m_pszMaterial;
		const CMaterialInfo *m_pMaterial;
		uint32 m_nOrderKey;
		uint32 m_nGlobalMeshIndex;
		uint32 m_nGlobalSectionIndex;
		uint32 m_nFlags;
		uint32 m_nCount;
		uint32 m_nOriginalIndex;
		uint32 m_nStartVert;
		uint32 m_nNumVerts;
	};

	struct STriangle
	{
		STriangle() {}
		STriangle(uint32 n0, uint32 n1, uint32 n2)
		{
			m_nIndex[0] = n0;
			m_nIndex[1] = n1;
			m_nIndex[2] = n2;
		}
		~STriangle() {}

		uint32 m_nIndex[3];
	};

	struct SVertex
	{
		SVertex() {}
		SVertex(const CPolyVert &cVert, const CPrePoly *pPoly);
		SVertex(const SVertex &cOther) :
			m_vPos(cOther.m_vPos),
			m_nColor(cOther.m_nColor),
			m_vNormal(cOther.m_vNormal),
			m_vTangent(cOther.m_vTangent),
			m_vBinormal(cOther.m_vBinormal)
		{
			for (uint32 i = 0; i < 4; ++i)
				m_vUV[i] = cOther.m_vUV[i];
		}

		SVertex &operator=(const SVertex &cOther)
		{
			m_vPos = cOther.m_vPos;
			m_nColor = cOther.m_nColor;
			m_vNormal = cOther.m_vNormal;
			m_vTangent = cOther.m_vTangent;
			m_vBinormal = cOther.m_vBinormal;
			for (uint32 i = 0; i < 4; ++i)
				m_vUV[i] = cOther.m_vUV[i];
			return *this;
		}

		void Init()
		{
			m_vPos.Init();
			m_nColor = 0;
			m_vNormal.Init();
			m_vTangent.Init();
			m_vBinormal.Init();
			for (uint32 i = 0; i < 4; ++i)
				m_vUV[i].Init();
		}

		void CalcUVs(const LTVector &vPos, const CPrePoly *pPoly)
		{
			for (uint32 nCurTex = 0; nCurTex < CPreSurface::NUM_TEXTURES; ++nCurTex)
			{
				LTVector vOfs = vPos - pPoly->GetSurface()->m_Texture[nCurTex].m_TextureO;
				LTVector2 &vUV = m_vUV[nCurTex];
				vUV.x = vOfs.Dot(pPoly->GetSurface()->m_Texture[nCurTex].m_TextureP);
				vUV.y = vOfs.Dot(pPoly->GetSurface()->m_Texture[nCurTex].m_TextureQ);
			}
		}
		bool operator==(const SVertex &cOther) const;
		static SVertex Lerp(const SVertex &v1, const SVertex &v2, float fPercent);

		LTVector m_vPos;
		LTVector2 m_vUV[4];
		uint32 m_nColor;
		LTVector m_vNormal;
		LTVector m_vTangent;
		LTVector m_vBinormal;
	};

	struct CPCRenderTri
	{
		CPCRenderTri() {}
		CPCRenderTri(const SVertex &v0, const SVertex &v1, const SVertex &v2, const LTVector &vNormal) :
			m_Vert0(v0),
			m_Vert1(v1),
			m_Vert2(v2),
			m_vNormal(vNormal)
		{
		}
		CPCRenderTri(const CPCRenderTri &cOther) :
			m_Vert0(cOther.m_Vert0),
			m_Vert1(cOther.m_Vert1),
			m_Vert2(cOther.m_Vert2),
			m_vNormal(cOther.m_vNormal)
		{
		}
		CPCRenderTri &operator=(const CPCRenderTri &cOther)
		{
			m_Vert0 = cOther.m_Vert0;
			m_Vert1 = cOther.m_Vert1;
			m_Vert2 = cOther.m_Vert2;
			m_vNormal = cOther.m_vNormal;
			return *this;
		}

		SVertex &Vert(uint32 nIndex) { return ((SVertex *)(&m_Vert0))[nIndex]; }
		const SVertex &Vert(uint32 nIndex) const { return ((const SVertex *)(&m_Vert0))[nIndex]; }

		SVertex m_Vert0, m_Vert1, m_Vert2;
		LTVector m_vNormal;
	};

	struct CTri : public CPCRenderTri
	{
		enum { k_nExterior0 = 1, k_nExterior1 = 2, k_nExterior2 = 4, k_nExteriorAll = 1 | 2 | 4 };

		CTri() :
			m_pPoly(0),
			m_nSection(0),
			m_nExteriorEdges(k_nExteriorAll),
			m_pSector(0)
		{
		}
		CTri(const CTri &cOther) :
			CPCRenderTri(cOther),
			m_pPoly(cOther.m_pPoly),
			m_nSection(cOther.m_nSection),
			m_nExteriorEdges(cOther.m_nExteriorEdges),
			m_pSector(cOther.m_pSector)
		{
		}
		CTri(const SVertex &v0, const SVertex &v1, const SVertex &v2, const CPrePoly *pPoly, uint32 nSection, uint32 nExteriorEdges, const CSector *pSector) :
			CPCRenderTri(v0, v1, v2, pPoly->Normal()),
			m_pPoly(pPoly),
			m_nSection(nSection),
			m_nExteriorEdges(nExteriorEdges),
			m_pSector(pSector)
		{
		}
		~CTri() {}
		CTri &operator=(const CTri &cOther)
		{
			if (&cOther == this)
				return *this;

			CPCRenderTri::operator=(cOther);
			m_pPoly = cOther.m_pPoly;
			m_nSection = cOther.m_nSection;
			m_pSector = cOther.m_pSector;
			m_nExteriorEdges = cOther.m_nExteriorEdges;
			return *this;
		}

		bool IsExteriorEdge(uint32 nIndex) const { return (m_nExteriorEdges & GetExteriorEdgeMask(nIndex)) != 0; }
		void SetExteriorEdge(uint32 nIndex, bool bExterior)
		{
			uint32 nMask = GetExteriorEdgeMask(nIndex);
			m_nExteriorEdges = (m_nExteriorEdges & ~nMask) | (bExterior ? nMask : 0);
		}
		static uint32 GetExteriorEdgeMask(uint32 nIndex)
		{
			switch (nIndex)
			{
				case 0: return k_nExterior0;
				case 1: return k_nExterior1;
				case 2: return k_nExterior2;
				default:
#line 152
					ASSERT(!"Invalid exterior edge request encountered");
					return GetExteriorEdgeMask(nIndex % 3);
			}
		}

		void Flip()
		{
			std::swap(m_Vert1, m_Vert2);
			bool bExt2 = (m_nExteriorEdges & k_nExterior2) != 0;
			bool bExt1 = (m_nExteriorEdges & k_nExterior1) != 0;
			m_nExteriorEdges = (m_nExteriorEdges & k_nExterior0) |
				(bExt2 ? k_nExterior1 : 0) |
				(bExt1 ? k_nExterior2 : 0);
		}

		bool FindVert(const LTVector &vPos, float fEpsilon, uint32 *pIndex) const
		{
			if (vPos.NearlyEquals(m_Vert0.m_vPos, fEpsilon))
			{
				*pIndex = 0;
				return true;
			}
			else if (vPos.NearlyEquals(m_Vert1.m_vPos, fEpsilon))
			{
				*pIndex = 1;
				return true;
			}
			else if (vPos.NearlyEquals(m_Vert2.m_vPos, fEpsilon))
			{
				*pIndex = 2;
				return true;
			}
			else
			{
				return false;
			}
		}

		const CPrePoly *m_pPoly;
		uint32 m_nSection;
		uint32 m_nExteriorEdges;
		const CSector *m_pSector;
	};

	// Polygon in raw form, as it is filtered into the sectors
	struct CRawPoly
	{
		CRawPoly() {}
		CRawPoly(const CRawPoly &cOther) :
			m_aVerts(cOther.m_aVerts),
			m_cPlane(cOther.m_cPlane),
			m_vMin(cOther.m_vMin),
			m_vMax(cOther.m_vMax),
			m_pSector(cOther.m_pSector)
		{
		}
		CRawPoly(const CSector *pSector, const std::vector<CPolyVert> &aVerts, uint32 nStartVert, uint32 nNumVerts, const LTPlane &cPlane)
		{
#line 276
			ASSERT(nNumVerts > 2);
			m_vMin = aVerts[nStartVert].m_Vec;
			m_vMax = m_vMin;
			m_aVerts.reserve(nNumVerts);
			m_aVerts.push_back(m_vMin);
			for (uint32 nCurVert = 1; nCurVert < nNumVerts; ++nCurVert)
			{
				LTVector vPos = aVerts[nStartVert + nCurVert].m_Vec;
				m_aVerts.push_back(vPos);
				m_vMin.Min(vPos);
				m_vMax.Max(vPos);
			}
			m_cPlane = cPlane;
			m_pSector = pSector;
		}

		CRawPoly &operator=(const CRawPoly &cOther)
		{
			m_aVerts = cOther.m_aVerts;
			m_vMin = cOther.m_vMin;
			m_vMax = cOther.m_vMax;
			m_cPlane = cOther.m_cPlane;
			m_pSector = cOther.m_pSector;
			return *this;
		}

		std::vector<LTVector> m_aVerts;
		LTPlane m_cPlane;
		LTVector m_vMin, m_vMax;
		const CSector *m_pSector;
	};

	typedef std::vector<SSection> TSectionList;
	typedef std::vector<STriangle> TIndexTriList;
	typedef std::vector<SVertex> TVertexList;
	typedef std::vector<CRawPoly> TRawPolyList;
	typedef std::vector<CTri> TTriList;

	// Vertex hash used while optimizing
	struct COptData;

	uint32 GetNumSkyPortalVerts() const;
	bool Write(ILTOutConverter &OutFile);
	void AddPoly(const CPrePoly *pPoly, const CPreSectorList *pSectors);
	void CalcTangentSpace();
	void FixTJunctions();
	void UpdateBounds();
	void UpdateSectionList();
	void Optimize();

	// Add triangles of a polygon's material to the section list, returns the section index
	uint32 AddSection(const CPrePoly *pPoly, uint32 nNumTris, uint32 nFlags);

private:
	bool FilterWorldPolyIntoSector(
		const std::vector<CPolyVert> &aInput,
		const CSector *pSector,
		const LTVector &vNormal,
		float fEpsilon,
		std::vector<CPolyVert> *pIntersecting,
		std::vector<CPolyVert> *pDisjoint,
		std::vector<uint32> *pDisjointSizes);

	void RemoveCollinearVerts(std::vector<CPolyVert> &aVerts);

	bool FilterWorldPolyIntoSectors(
		const CPrePoly *pPoly,
		const CPreSectorList *pSectors,
		std::vector<CPolyVert> &aOutVerts,
		std::vector<uint32> &aOutSizes,
		std::vector<CSector*> &aOutSectors);

	bool FixTJuncOnTri(const CTri &cMainTri, const LTVector &vSplitPt, CTri *pLeftResult, CTri *pRightResult, uint32 nIgnoreEdgeMask);
	void RemoveInvisibleTris();
	void CacheReOrder();
	void CreateShadowVolume(uint32 nShadowLOD);
	bool TraceConnectedTris(uint32 nStartTri, const std::vector<STriangle> &aAdjacent, std::vector<bool> &aVisited);
	void FindClosedHulls(const std::vector<STriangle> &aAdjacent, const std::vector<uint32> &aTriIndices, std::vector<bool> &aOutwardHulls, std::vector<bool> &aClosedHulls);
	bool IsClosedHullOutward(uint32 nStartTri, const std::vector<uint32> &aTriIndices, const std::vector<bool> &aHullTris);
	void StitchAdjacentTris(const CTri &cTri1, const CTri &cTri2, uint32 nEdgeV0, uint32 nEdgeV1, bool bDoubleSided, const CTri &cTemplate, TTriList &aOutTris);
	void CapOpenEdge(const CTri &cTri, const CTri &cTemplate, uint32 nEdgeV0, uint32 nEdgeV1, TTriList &aOutTris);

public:
	TSectionList m_aSections;                    // 0x00
	TIndexTriList m_Tris;                       // 0x10
	TVertexList m_Verts;                        // 0x20
	CPCRenderTree *m_pTree;                     // 0x30
	LTVector m_vCenter;                         // 0x34
	LTVector m_vHalfDims;                       // 0x40
	uint32 m_nIndex;                            // 0x4C
	const CSector *m_pSector;                   // 0x50
	TRawPolyList m_SkyPortals;                  // 0x54
	TTriList m_aTris;                           // 0x64
	std::string m_sName;                        // 0x74
	uint32 m_nReserved0;                        // 0x90
	CPrePoly m_ShadowVolumePoly;                // 0x94
	CPreSurface m_ShadowVolumeSurface;          // 0x17C (m_pMaterialName at 0x214)
	const CMaterialInfo *m_pShadowVolumeMaterial; // 0x230
};

#endif //__PCRENDERTREENODE_H__
