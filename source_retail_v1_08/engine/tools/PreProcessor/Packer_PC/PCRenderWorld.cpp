//////////////////////////////////////////////////////////////////////////////
// PC-specific world geometry representation packer

#include "bdefs.h"
#include "streamingregion.h"
#include "preworld.h"
#include "prepoly.h"
#include "pcrenderworld.h"
#include "pcrendertree.h"
#include "pcrendertreenode.h"
#include "SectorVisGeometry.h"
#include "processing.h"
#include "iltoutconverter.h"
#include "iltoutstream.h"
#include "resourceextensions.h"
#include "memblockallocator.h"
#include "MaterialInfo.h"
#include <algorithm>
#include <stack>
#include <vector>
#include <string>

#define FEAR_WIF_MAINWORLD 0x0001

// External packer helpers
bool CheckFileWriteable(const char *pszFilename);
ILTOutStream *OpenOutFile(const char *pszFilename);
ILTOutConverter *CreateOutConverter(ILTOutStream *pStream);

class CPackerTask
{
public:
	CPackerTask(const char *pszName, bool bSetTask = true);
	~CPackerTask();
private:
	std::string m_sName;
	uint32 m_nStartTime;
};

struct SMeshSection
{
	CPCRenderTreeNode *m_pNode;
	CPCRenderTreeNode::SSection *m_pSection;

	bool operator<(const SMeshSection &cOther) const
	{
		if (m_pSection->m_pMaterial != cOther.m_pSection->m_pMaterial)
			return m_pSection->m_pMaterial < cOther.m_pSection->m_pMaterial;

		int32 nCmp = LTStrICmp(m_pSection->m_pszMaterial, cOther.m_pSection->m_pszMaterial);
		if (nCmp != 0)
			return nCmp < 0;

		return m_pSection->m_nOrderKey < cOther.m_pSection->m_nOrderKey;
	}
};

struct SGlobalMesh
{
	std::string m_sFilename;
	uint32 m_nMeshIndex;
	std::vector<SMeshSection> m_aSections;
};

typedef std::vector<SRegionNodeList*> TRegionNodeList;
typedef std::vector<SGlobalMesh*> TGlobalMeshList;
typedef std::vector<const char*> TMaterialNameList;
typedef std::vector<const SVertexDeclElement*> TVertexDeclList;

//////////////////////////////////////////////////////////////////////////////
// Material ordering helpers

static uint32 CountRemainingNeighbors(const CPCRenderTreeNode *pNode, const std::vector<bool> &aRemaining)
{
	uint32 nCount = 0;
	const CSector *pSector = pNode->m_pSector;
	for (uint32 nCurrPortal = 0; nCurrPortal < pSector->m_Portals.GetSize(); ++nCurrPortal)
	{
		const CSectorPortal *pPortal = pSector->m_Portals[nCurrPortal];
		uint32 nOtherIndex = pPortal->GetOtherSector(pSector)->m_nRenderNodeIndex;
		if ((nOtherIndex < aRemaining.size()) && aRemaining[nOtherIndex])
			++nCount;
	}

	return nCount;
}

static uint32 FindBestNeighbor(const CPCRenderTree *pTree, uint32 nSector, const std::vector<bool> &aRemaining)
{
	uint32 nBest = (uint32)-1;
	uint32 nBestCount = (uint32)-1;
	const CSector *pSector = pTree->m_Nodes[nSector]->m_pSector;
	for (uint32 nCurrPortal = 0; nCurrPortal < pSector->m_Portals.GetSize(); ++nCurrPortal)
	{
		const CSectorPortal *pPortal = pSector->m_Portals[nCurrPortal];
		uint32 nOtherIndex = pPortal->GetOtherSector(pSector)->m_nRenderNodeIndex;
		if (aRemaining[nOtherIndex])
		{
			uint32 nCount = CountRemainingNeighbors(pTree->m_Nodes[nOtherIndex], aRemaining);
			if (nCount < nBestCount)
			{
				nBestCount = nCount;
				nBest = nOtherIndex;
			}
		}
	}

	return nBest;
}

static uint32 FindNextBestSector(const CPCRenderTree *pTree, const std::vector<uint32> &aDistances, const std::vector<bool> &aRemaining)
{
	uint32 nBest = (uint32)-1;
	uint32 nBestScore = (uint32)-1;

	for (uint32 nCurr = 0; nCurr < aRemaining.size(); ++nCurr)
	{
		if (aRemaining[nCurr])
		{
			uint32 nWeight = CountRemainingNeighbors(pTree->m_Nodes[nCurr], aRemaining) + 1;
			uint32 nScore = (aDistances[nCurr] / 2) + nWeight * 4;
			if (nScore < nBestScore)
			{
				nBest = nCurr;
				nBestScore = nScore;
			}
		}
	}

	return nBest;
}

static uint32 FindStartingSector(const CPCRenderTree *pTree, const std::vector<bool> &aRemaining)
{
	uint32 nBest = (uint32)-1;
	uint32 nBestScore = (uint32)-1;

	for (uint32 nCurr = 0; nCurr < aRemaining.size(); ++nCurr)
	{
		if (aRemaining[nCurr])
		{
			uint32 nScore = CountRemainingNeighbors(pTree->m_Nodes[nCurr], aRemaining) + 1;
			if (nScore < nBestScore)
			{
				nBest = nCurr;
				nBestScore = nScore;
			}
		}
	}

	return nBest;
}

static void AssignGlobalMeshIndices(const TGlobalMeshList &aMeshes)
{
	for (uint32 nCurrMesh = 0; nCurrMesh < aMeshes.size(); ++nCurrMesh)
	{
		const SGlobalMesh *pMesh = aMeshes[nCurrMesh];
		for (uint32 nCurrSection = 0; nCurrSection < pMesh->m_aSections.size(); ++nCurrSection)
		{
			CPCRenderTreeNode::SSection *pSection = pMesh->m_aSections[nCurrSection].m_pSection;
			pSection->m_nGlobalSectionIndex = nCurrSection;
			pSection->m_nGlobalMeshIndex = nCurrMesh;
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
// CPCRenderWorld ctor/dtor

CPCRenderWorld::CPCRenderWorld() :
	m_nMainWorldIndex(0)
{
}

CPCRenderWorld::~CPCRenderWorld()
{
	for (TRenderTreeList::iterator iCurTree = m_Trees.begin(); iCurTree != m_Trees.end(); ++iCurTree)
	{
		delete *iCurTree;
	}
}

static void CalcSectorDistances(const CPCRenderTree *pTree, uint32 nStartSector, std::vector<uint32> &aDistances)
{
	for (uint32 i = 0; i < aDistances.size(); ++i)
		aDistances[i] = (uint32)-1;

	static std::stack<uint32> s_Queue;
	aDistances[nStartSector] = 0;
	s_Queue.push(nStartSector);

	while (!s_Queue.empty())
	{
		uint32 nCurr = s_Queue.top();
		s_Queue.pop();

		const CSector *pSector = pTree->m_Nodes[nCurr]->m_pSector;
		uint32 nNextDist = aDistances[nCurr] + 1;
		for (uint32 nCurrPortal = 0; nCurrPortal < pSector->m_Portals.GetSize(); ++nCurrPortal)
		{
			const CSectorPortal *pPortal = pSector->m_Portals[nCurrPortal];
			uint32 nOtherIndex = pPortal->GetOtherSector(pSector)->m_nRenderNodeIndex;
			if (nNextDist < aDistances[nOtherIndex])
			{
				aDistances[nOtherIndex] = nNextDist;
				s_Queue.push(nOtherIndex);
			}
		}
	}
}

static inline uint32 FindMaterialIndex(const char *pszMaterial, const TMaterialNameList &aMaterials)
{
	for (uint32 i = 0; i < aMaterials.size(); ++i)
	{
		if (LTStrIEquals(aMaterials[i], pszMaterial))
			return i;
	}
	return (uint32)-1;
}

static void BuildMaterialList(const SGlobalMesh *pMesh, TMaterialNameList &aMaterials)
{
	for (uint32 nCurrSection = 0; nCurrSection < pMesh->m_aSections.size(); ++nCurrSection)
	{
		const char *pszMaterial = pMesh->m_aSections[nCurrSection].m_pSection->m_pszMaterial;
		if (FindMaterialIndex(pszMaterial, aMaterials) != (uint32)-1)
			continue;
		aMaterials.push_back(pszMaterial);
	}
}

static uint32 AddVertexFormat(const SVertexDeclElement *pDecl, TVertexDeclList &aVertexDecls)
{
	for (uint32 i = 0; i < aVertexDecls.size(); ++i)
	{
		if (CVertexFormatMgr::CompareVertexDecls(pDecl, aVertexDecls[i]))
			return i;
	}

	aVertexDecls.push_back(pDecl);
	return aVertexDecls.size() - 1;
}

bool CPCRenderWorld::CollectStreamingRegionNodes(TRegionNodeList &aRegions, const CStreamingData *pStreamingTree)
{
	SRegionNodeList *pGlobalRegion = new SRegionNodeList;
	if (!pGlobalRegion)
	{
		ReportError("Unable to allocate memory for the global mesh list item");
		return false;
	}

	aRegions.push_back(pGlobalRegion);

	CPCRenderTree *pMainTree = NULL;
	uint32 nMainStartIndex = 0;

	for (uint32 nCurrTree = 0; nCurrTree < m_Trees.size(); ++nCurrTree)
	{
		CPCRenderTree *pTree = m_Trees[nCurrTree];
		if (nCurrTree == m_nMainWorldIndex)
		{
			pMainTree = pTree;
			nMainStartIndex = pGlobalRegion->m_Nodes.size();
		}

		for (uint32 nCurrNode = 0; nCurrNode < pTree->m_Nodes.size(); ++nCurrNode)
		{
			pGlobalRegion->m_Nodes.push_back(pTree->m_Nodes[nCurrNode]);
		}
	}

	if (pStreamingTree && pMainTree)
	{
		for (uint32 nCurrRegion = 0; nCurrRegion < pStreamingTree->m_Regions.GetSize(); ++nCurrRegion)
		{
			const CStreamingRegion *pStreamRegion = pStreamingTree->m_Regions[nCurrRegion];
			if (pStreamRegion->m_Sectors.GetSize() == 0)
				continue;

			SRegionNodeList *pRegionList = new SRegionNodeList;
			if (!pRegionList)
			{
				ReportError("Unable to allocate memory for the current region mesh list item");
				return false;
			}

			pRegionList->m_pRegion = pStreamRegion;
			aRegions.push_back(pRegionList);
			pRegionList->m_Nodes.reserve(pStreamRegion->m_Sectors.GetSize());

			for (uint32 nCurrSector = 0; nCurrSector < pStreamRegion->m_Sectors.GetSize(); ++nCurrSector)
			{
				uint32 nNodeIndex = pStreamRegion->m_Sectors[nCurrSector]->m_nRenderNodeIndex;
				if (nNodeIndex >= pMainTree->m_Nodes.size())
				{
					ReportError("Found a sector with an invalid render node index");
					continue;
				}

				pRegionList->m_Nodes.push_back(pGlobalRegion->m_Nodes[nMainStartIndex + nNodeIndex]);
				pGlobalRegion->m_Nodes[nMainStartIndex + nNodeIndex] = NULL;
			}

			pRegionList->Compact();
		}
	}

	pGlobalRegion->Compact();
	return true;
}

void SRegionNodeList::Compact()
{
	uint32 nCount = m_Nodes.size();
	uint32 nCurr = 0;
	while (nCurr < nCount)
	{
		if (m_Nodes[nCurr] == NULL)
		{
			m_Nodes[nCurr] = m_Nodes[nCount - 1];
			--nCount;
		}
		else
		{
			++nCurr;
		}
	}
	m_Nodes.resize(nCount);
}

static void SaveRenderWorldMesh(
	ILTOutConverter &OutFile,
	const SGlobalMesh *pMesh,
	uint32 &nNumVertexDecls,
	uint32 &nNumVertexDeclElements,
	uint32 &nGeomMemSize)
{
	TMaterialNameList aMaterials;
	BuildMaterialList(pMesh, aMaterials);

	OutFile << (uint32)pMesh->m_aSections.size();
	OutFile << (uint32)aMaterials.size();

	std::vector<uint32> aVertStart;
	aVertStart.resize(pMesh->m_aSections.size(), 0);
	std::vector<uint32> aIndexStart;
	aIndexStart.resize(pMesh->m_aSections.size(), 0);
	std::vector<uint32> aBaseVert;
	aBaseVert.resize(pMesh->m_aSections.size(), 0);
	std::vector<uint32> aVertDeclIndex;
	aVertDeclIndex.resize(pMesh->m_aSections.size(), 0);

	TVertexDeclList aVertexDecls;
	std::vector<uint8> aVertexData;
	std::vector<uint16> aIndexData;

	const char *pszLastMaterial = "";
	uint32 nBaseVertOffset = 0;
	uint32 nCurrVertOffset = 0;

	for (uint32 nCurrSection = 0; nCurrSection < pMesh->m_aSections.size(); ++nCurrSection)
	{
		const CPCRenderTreeNode *pNode = pMesh->m_aSections[nCurrSection].m_pNode;
		const CPCRenderTreeNode::SSection *pSection = pMesh->m_aSections[nCurrSection].m_pSection;

		const SVertexDeclElement *pDecl;
		if (pSection->m_pMaterial && pSection->m_pMaterial->GetVertexDecl())
			pDecl = pSection->m_pMaterial->GetVertexDecl();
		else
			pDecl = g_WorldVertexDecl;

		aVertDeclIndex[nCurrSection] = AddVertexFormat(pDecl, aVertexDecls);

		uint32 nStride = CVertexFormatMgr::GetMinVertexStride(pDecl);
		uint32 nRem = aVertexData.size() % nStride;
		uint32 nByteOffset = aVertexData.size();
		if (nRem > 0)
			nByteOffset += nStride - nRem;

		aVertStart[nCurrSection] = nByteOffset / nStride;
		aVertexData.resize(nByteOffset + nStride * pSection->m_nNumVerts, 0);

		CVertexFormatMgr::ConvertVertices(
			pSection->m_nNumVerts,
			g_WorldVertexDecl,
			&pNode->m_Verts[pSection->m_nStartVert],
			sizeof(CPCRenderTreeNode::SVertex),
			pDecl,
			&aVertexData[nByteOffset],
			nStride);

		if (!LTStrIEquals(pszLastMaterial, pSection->m_pszMaterial) ||
			((nCurrVertOffset + pSection->m_nNumVerts) > 0xFFFF))
		{
			nBaseVertOffset = aVertStart[nCurrSection];
			nCurrVertOffset = 0;
		}

		aBaseVert[nCurrSection] = nBaseVertOffset;
		aIndexStart[nCurrSection] = aIndexData.size();
		aIndexData.resize(aIndexStart[nCurrSection] + pSection->m_nCount * 3, 0);

		uint32 nStartTri = 0;
		for (uint32 i = 0; i < pNode->m_aSections.size() && &pNode->m_aSections[i] != pSection; ++i)
			nStartTri += pNode->m_aSections[i].m_nCount;

		uint16 *pDstIndex = &aIndexData[aIndexStart[nCurrSection]];
		for (uint32 nTri = 0; nTri < pSection->m_nCount; ++nTri)
		{
			const CPCRenderTreeNode::STriangle &Tri = pNode->m_Tris[nStartTri + nTri];
			pDstIndex[0] = (uint16)(nCurrVertOffset + Tri.m_nIndex[0] - pSection->m_nStartVert);
			pDstIndex[1] = (uint16)(nCurrVertOffset + Tri.m_nIndex[1] - pSection->m_nStartVert);
			pDstIndex[2] = (uint16)(nCurrVertOffset + Tri.m_nIndex[2] - pSection->m_nStartVert);
			pDstIndex += 3;
		}

		nCurrVertOffset += pSection->m_nNumVerts;
		pszLastMaterial = pSection->m_pszMaterial;
	}

	OutFile << (uint32)aVertexData.size();
	OutFile << (uint32)(aIndexData.size() * sizeof(uint16));

	nGeomMemSize = AlignAllocSize(aVertexData.size()) + AlignAllocSize(aIndexData.size() * sizeof(uint16));

#ifndef DISABLE_ASSERTS
	static bool bIgnoreAlways = false;
	if ((aVertexData.size() % 4) != 0 && !bIgnoreAlways)
	{
		HANDLE_LTASSERT_RESULT(LTAssert::RunAssert("aVertexData.size() % 4 == 0",
			"PCRenderWorld.cpp", 597, __FUNCTION__, LT_DISPLAY_ASSERT,
			"Error: Invalid vertex size. May need to rewrite endian swapping on vertex stream"));
	}
#endif

	uint32 nNumDwords = aVertexData.size() / 4;
	const uint32 *pVertDwords = (const uint32 *)&aVertexData[0];
	for (uint32 j = 0; j < nNumDwords; ++j)
		OutFile << pVertDwords[j];

	const std::vector<uint16>::const_iterator pIndices = aIndexData.begin();
	for (uint32 k = 0; pIndices != 0 && k < aIndexData.size(); ++k)
		OutFile << pIndices[k];

	OutFile << (uint32)aVertexDecls.size();

	nNumVertexDecls = aVertexDecls.size();
	nNumVertexDeclElements = 0;

	for (uint32 m = 0; m < aVertexDecls.size(); ++m)
	{
		const SVertexDeclElement *pDecl = aVertexDecls[m];
		uint32 nNumElems = CVertexFormatMgr::GetNumVertexElements(pDecl);
		nNumVertexDeclElements += nNumElems;

		OutFile << (uint32)(nNumElems * sizeof(SVertexDeclElement));
		for (uint32 e = 0; e < nNumElems; ++e)
		{
			OutFile << pDecl[e].m_nStream;
			OutFile << pDecl[e].m_nOffset;
			OutFile << pDecl[e].m_nType;
			OutFile << pDecl[e].m_nMethod;
			OutFile << pDecl[e].m_nUsage;
			OutFile << pDecl[e].m_nUsageIndex;
		}
	}

	OutFile << (uint32)pMesh->m_aSections.size();

	for (uint32 nCurrSection = 0; nCurrSection < pMesh->m_aSections.size(); ++nCurrSection)
	{
		struct SSectionOut
		{
			uint32 m_nVertStart;
			uint32 m_nNumVerts;
			uint32 m_nVertStride;
			uint32 m_nIndexStart;
			uint32 m_nBaseVert;
			uint32 m_nNumTris;
			uint32 m_nMaterial;
			uint32 m_nFlags;
			uint32 m_nVertDecl;
		} Sec;

		Sec.m_nVertDecl = aVertDeclIndex[nCurrSection];
		const CPCRenderTreeNode::SSection *pSection = pMesh->m_aSections[nCurrSection].m_pSection;
		const SVertexDeclElement *pDecl = aVertexDecls[aVertDeclIndex[nCurrSection]];
		uint32 nStride = CVertexFormatMgr::GetMinVertexStride(pDecl);
		Sec.m_nVertStart = aVertStart[nCurrSection];
		Sec.m_nNumVerts = pSection->m_nNumVerts;
		Sec.m_nVertStride = nStride;
		Sec.m_nIndexStart = aIndexStart[nCurrSection];
		Sec.m_nBaseVert = aBaseVert[nCurrSection];
		Sec.m_nNumTris = pSection->m_nCount;
		const char *pszMaterial = pSection->m_pszMaterial;
		uint32 nMaterial = 0;
		for (;; ++nMaterial)
		{
			if (nMaterial >= aMaterials.size())
			{
				nMaterial = (uint32)-1;
				break;
			}
			if (LTStrIEquals(aMaterials[nMaterial], pszMaterial))
				break;
		}
		Sec.m_nMaterial = nMaterial;
		Sec.m_nFlags = 0;


		OutFile << Sec.m_nVertStart;
		OutFile << Sec.m_nNumVerts;
		OutFile << Sec.m_nVertStride;
		OutFile << Sec.m_nIndexStart;
		OutFile << Sec.m_nBaseVert;
		OutFile << Sec.m_nNumTris;
		OutFile << Sec.m_nMaterial;
		OutFile << Sec.m_nFlags;
		OutFile << Sec.m_nVertDecl;
	}
}

static bool SaveExternalMeshFile(const char *pszFilename, const char *pszRegionName, const TGlobalMeshList &aMeshes)
{
	if (!CheckFileWriteable(pszFilename))
	{
		ReportError("Unable to open mesh file for writing: %s", pszFilename);
		return false;
	}

	ILTOutStream *pOutStream = OpenOutFile(pszFilename);
	if (!pOutStream)
	{
		ReportError("Unable to open mesh file for writing: %s", pszFilename);
		return false;
	}

	ILTOutConverter *pOutConverter = CreateOutConverter(pOutStream);
	if (!pOutConverter)
	{
		ReportError("Unable to create converter for stream: %s", pszFilename);
		return false;
	}

	*pOutConverter << (uint32)0x4853454D;
	*pOutConverter << (int32)1;

	uint32 nNumMeshes = aMeshes.size();
	uint32 nTotalSections = 0;
	for (uint32 i = 0; i < aMeshes.size(); ++i)
		nTotalSections += aMeshes[i]->m_aSections.size();

	*pOutConverter << nNumMeshes;
	*pOutConverter << nTotalSections;

	uint64 nHeaderPos = pOutConverter->GetPos();
	uint32 nNumDecls = 0;
	uint32 nNumDeclElems = 0;
	uint32 nGeomMemSize = 0;

	*pOutConverter << (uint32)0;
	*pOutConverter << (uint32)0;
	*pOutConverter << (uint32)0;

	for (uint32 i = 0; i < aMeshes.size(); ++i)
		SaveRenderWorldMesh(*pOutConverter, aMeshes[i], nNumDecls, nNumDeclElems, nGeomMemSize);

	uint64 nFileSize = pOutConverter->GetPos();
	pOutConverter->SeekTo(nHeaderPos);
	*pOutConverter << nNumDecls;
	*pOutConverter << nNumDeclElems;
	*pOutConverter << nGeomMemSize;

	float fSizeMB = (float)nFileSize / (1024.0f * 1024.0f);
	ReportMessage("Created %.2fMB mesh for %d sectors in region %s", fSizeMB, aMeshes.size(), pszRegionName);

	pOutConverter->Release();
	return true;
}

static bool SplitRegionIntoMeshes(const SRegionNodeList *pRegion, TGlobalMeshList &aOutMeshes)
{
	SGlobalMesh *pMesh = new SGlobalMesh;
	if (!pMesh)
		return false;

	for (uint32 nCurrNode = 0; nCurrNode < pRegion->m_Nodes.size(); ++nCurrNode)
	{
		CPCRenderTreeNode *pNode = pRegion->m_Nodes[nCurrNode];
		uint32 nOldSize = pMesh->m_aSections.size();
		pMesh->m_aSections.resize(nOldSize + pNode->m_aSections.size());

		for (uint32 nCurrSection = 0; nCurrSection < pNode->m_aSections.size(); ++nCurrSection)
		{
			pMesh->m_aSections[nOldSize + nCurrSection].m_pNode = pNode;
			pMesh->m_aSections[nOldSize + nCurrSection].m_pSection = &pNode->m_aSections[nCurrSection];
		}
	}

	std::sort(pMesh->m_aSections.begin(), pMesh->m_aSections.end());
	aOutMeshes.push_back(pMesh);
	return true;
}

static bool BuildGlobalMeshList(
	const TRegionNodeList &aRegions,
	const char *pszWorldFilename,
	const CProjectDirInfo &ProjectDir,
	TGlobalMeshList &aOutMeshes)
{
	for (uint32 nCurrRegion = 0; nCurrRegion < aRegions.size(); ++nCurrRegion)
	{
		SRegionNodeList *pRegion = aRegions[nCurrRegion];
		TGlobalMeshList aRegionMeshes;

		if (!SplitRegionIntoMeshes(pRegion, aRegionMeshes))
		{
			ReportError("Unable to split region into meshes");
			return false;
		}

		if (aRegionMeshes.empty())
			continue;

		for (uint32 i = 0; i < aRegionMeshes.size(); ++i)
			aOutMeshes.push_back(aRegionMeshes[i]);

		if (pRegion->m_pRegion)
		{
			std::string sFilename = pszWorldFilename;
			CResExtUtil::StripFileExtension(sFilename);
			sFilename += "_";
			sFilename += pRegion->m_pRegion->m_sName.c_str();
			CResExtUtil::SetFileExtension(sFilename, RESEXT_MESH_PACKED);

			char szRelPath[MAX_PATH];
			ProjectDir.MakeRelativePath(sFilename.c_str(), szRelPath, MAX_PATH);

			for (uint32 j = 0; j < aRegionMeshes.size(); ++j)
			{
				aRegionMeshes[j]->m_sFilename = szRelPath;
				aRegionMeshes[j]->m_nMeshIndex = j;
			}

			if (!SaveExternalMeshFile(sFilename.c_str(), pRegion->m_pRegion->m_sName.c_str(), aRegionMeshes))
			{
				ReportError("Unable to save mesh file %s", sFilename.c_str());
				return false;
			}
		}
	}

	return true;
}

void CPCRenderWorld::GenerateMaterialOrderingKeys(CPCRenderTree *pTree, const char *pszMaterial)
{
	std::vector<bool> aRemaining;
	aRemaining.resize(pTree->m_Nodes.size(), false);

	uint32 nRemaining = 0;
	for (uint32 nCurrNode = 0; nCurrNode < pTree->m_Nodes.size(); ++nCurrNode)
	{
		CPCRenderTreeNode *pNode = pTree->m_Nodes[nCurrNode];
		for (uint32 nCurrSection = 0; nCurrSection < pNode->m_aSections.size(); ++nCurrSection)
		{
			if (LTStrEmpty(pNode->m_aSections[nCurrSection].m_pszMaterial))
				continue;

			const char *pszSectionMaterial = pNode->m_aSections[nCurrSection].m_pszMaterial;
			if (LTStrICmp(pszSectionMaterial, pszMaterial) == 0)
			{
				aRemaining[nCurrNode] = true;
				++nRemaining;
				break;
			}
		}
	}

	if (nRemaining == 0)
		return;

	std::deque<uint32> Queue;
	uint32 nCurrKey = 0;

	uint32 nStartSector = FindStartingSector(pTree, aRemaining);
	Queue.push_back(nStartSector);

	std::vector<uint32> aDistances;
	aDistances.resize(pTree->m_Nodes.size(), 0);

	uint32 nLastSector = nStartSector;

	while (true)
	{
		while (!Queue.empty())
		{
			uint32 nCurrSector = Queue.back();
			Queue.pop_front();
			nLastSector = nCurrSector;

			if (!aRemaining[nCurrSector])
				continue;

			CPCRenderTreeNode *pNode = pTree->m_Nodes[nCurrSector];
			for (uint32 nCurrSection = 0; nCurrSection < pNode->m_aSections.size(); ++nCurrSection)
			{
				const char *pszSectionMaterial = pNode->m_aSections[nCurrSection].m_pszMaterial;
				if (LTStrICmp(pszSectionMaterial, pszMaterial) == 0)
					pNode->m_aSections[nCurrSection].m_nOrderKey = nCurrKey++;
			}

			aRemaining[nCurrSector] = false;
			--nRemaining;

			uint32 nNextSector = FindBestNeighbor(pTree, nStartSector, aRemaining);
			if (nNextSector != (uint32)-1)
				Queue.push_back(nNextSector);
		}

		if (nRemaining == 0)
			break;

		CalcSectorDistances(pTree, nLastSector, aDistances);
		uint32 nNext = FindNextBestSector(pTree, aDistances, aRemaining);
		nLastSector = nNext;
		Queue.push_back(nNext);
	}
}

void CPCRenderWorld::GenerateMaterialOrderingKeys()
{
	CPackerTask Task("Generating Material Ordering Keys", true);

	CPCRenderTree *pMainTree = m_Trees[m_nMainWorldIndex];
	if (!pMainTree)
		return;

	for (uint32 nCurrNode = 0; nCurrNode < pMainTree->m_Nodes.size(); ++nCurrNode)
	{
		CPCRenderTreeNode *pNode = pMainTree->m_Nodes[nCurrNode];
		for (uint32 nCurrSection = 0; nCurrSection < pNode->m_aSections.size(); ++nCurrSection)
		{
			const char *pszMaterial = pNode->m_aSections[nCurrSection].m_pszMaterial;
			if (!LTStrEmpty(pszMaterial) &&
				(pNode->m_aSections[nCurrSection].m_nOrderKey == (uint32)-1))
			{
				GenerateMaterialOrderingKeys(pMainTree, pszMaterial);
			}
		}
	}
}

bool CPCRenderWorld::Process(const CPreMainWorld *pWorld)
{
	m_Trees.resize(pWorld->m_WorldModels.GetSize(), 0);

	CPackerTask Task("Generating Rendering Data", true);

	bool bFoundMainWorld = false;
	for (uint32 nCurWorldModel = 0; nCurWorldModel < pWorld->m_WorldModels.GetSize(); ++nCurWorldModel)
	{
		m_Trees[nCurWorldModel] = new CPCRenderTree;
		if (!m_Trees[nCurWorldModel])
			return false;

		const CPreWorld *pCurWorld = pWorld->m_WorldModels[nCurWorldModel];
		if ((pCurWorld->m_WorldInfoFlags & FEAR_WIF_MAINWORLD) != 0)
		{
			bFoundMainWorld = true;
			m_nMainWorldIndex = nCurWorldModel;
		}

		if (!m_Trees[nCurWorldModel]->ReadWorld(pWorld, pCurWorld))
			return false;
	}

	if (!bFoundMainWorld)
	{
		ReportError("Unable to find a main world. This level does not have any geometry outside of world models");
		return false;
	}

	GenerateMaterialOrderingKeys();
	return true;
}

bool CPCRenderWorld::Write(
	ILTOutConverter &OutFile,
	const CStreamingData *pStreamingTree,
	const char *pszWorldFilename,
	const CProjectDirInfo &ProjectDir)
{
	TRegionNodeList aRegions;
	if (!CollectStreamingRegionNodes(aRegions, pStreamingTree))
	{
		ReportError("Unable to collect streaming region nodes for world");
		for (uint32 i = 0; i < aRegions.size(); ++i)
			delete aRegions[i];
		return false;
	}

	TGlobalMeshList aMeshes;
	if (!BuildGlobalMeshList(aRegions, pszWorldFilename, ProjectDir, aMeshes))
	{
		ReportError("Unable to build global mesh list for world");
		for (uint32 i = 0; i < aRegions.size(); ++i)
			delete aRegions[i];
		for (uint32 i = 0; i < aMeshes.size(); ++i)
			delete aMeshes[i];
		return false;
	}

	for (uint32 i = 0; i < aRegions.size(); ++i)
		delete aRegions[i];
	aRegions.clear();

	AssignGlobalMeshIndices(aMeshes);

	uint32 nNumTrees = m_Trees.size();
	uint32 nNumNodes = 0;
	uint32 nNumSections = 0;
	uint32 nNumMeshes = aMeshes.size();
	uint32 nTotalMaterials = 0;
	uint32 nNumInlineMeshes = 0;
	uint32 nNumInlineSections = 0;
	uint32 nNumSkyPortals = 0;
	uint32 nNumSkyPortalVerts = 0;

	for (TRenderTreeList::iterator itTree = m_Trees.begin(); itTree != m_Trees.end(); ++itTree)
	{
		CPCRenderTree *pTree = *itTree;
		nNumNodes += pTree->m_Nodes.size();
		for (CPCRenderTree::TNodeList::iterator itNode = pTree->m_Nodes.begin(); itNode != pTree->m_Nodes.end(); ++itNode)
		{
			CPCRenderTreeNode *pNode = *itNode;
			nNumSkyPortals += pNode->m_SkyPortals.size();
			nNumSkyPortalVerts += pNode->GetNumSkyPortalVerts();
			nNumSections += pNode->m_aSections.size();
		}
	}

	std::vector<TMaterialNameList> aMeshMaterials;
	aMeshMaterials.resize(aMeshes.size());

	for (uint32 i = 0; i < aMeshes.size(); ++i)
	{
		SGlobalMesh *pMesh = aMeshes[i];
		BuildMaterialList(pMesh, aMeshMaterials[i]);
		nTotalMaterials += aMeshMaterials[i].size();

		if (pMesh->m_sFilename.empty())
		{
			nNumInlineSections += pMesh->m_aSections.size();
			++nNumInlineMeshes;
		}
	}

	OutFile << nNumTrees;
	OutFile << nNumNodes;
	OutFile << nNumSections;
	OutFile << nNumMeshes;
	OutFile << nTotalMaterials;
	OutFile << nNumInlineMeshes;
	OutFile << nNumInlineSections;
	OutFile << nNumSkyPortals;
	OutFile << nNumSkyPortalVerts;
	OutFile << m_nMainWorldIndex;

	for (uint32 i = 0; i < aMeshes.size(); ++i)
	{
		if (!aMeshes[i]->m_sFilename.empty())
		{
			OutFile << (uint32)1;
			OutFile << (uint32)aMeshMaterials[i].size();
			OutFile.WriteString(aMeshes[i]->m_sFilename.c_str());
			OutFile << aMeshes[i]->m_nMeshIndex;
		}
		else
		{
			OutFile << (uint32)0;
			uint32 nDummy1, nDummy2, nDummy3;
			SaveRenderWorldMesh(OutFile, aMeshes[i], nDummy1, nDummy2, nDummy3);
		}

		for (uint32 k = 0; k < aMeshMaterials[i].size(); ++k)
			OutFile.WriteString(aMeshMaterials[i][k]);
	}

	for (uint32 i = 0; i < aMeshes.size(); ++i)
		delete aMeshes[i];
	aMeshes.clear();
	aMeshMaterials.clear();

	uint64 nMainWorldBytes = 0;
	uint64 nWorldModelBytes = 0;

	uint32 nCurrTree = 0;
	for (TRenderTreeList::iterator itTree = m_Trees.begin(); itTree != m_Trees.end(); ++itTree)
	{
		uint64 nStartPos = OutFile.GetPos();
		if (!(*itTree)->Write(OutFile))
			return false;

		uint64 nSize = OutFile.GetPos() - nStartPos;
		if (nCurrTree == m_nMainWorldIndex)
			nMainWorldBytes += nSize;
		else
			nWorldModelBytes += nSize;

		++nCurrTree;
	}

	ReportMessage("Main world mesh size: %.2fMB", (double)nMainWorldBytes / (1024.0 * 1024.0));
	ReportMessage("World model mesh size: %.2fMB", (double)nWorldModelBytes / (1024.0 * 1024.0));

	return true;
}
