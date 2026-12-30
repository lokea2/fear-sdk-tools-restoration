#include "bdefs.h"
#include "PreWorld.h"
#include "streamingtreenode.h"
#include "SectorVisGeometry.h"
#include "iltoutconverter.h"
#include "streamingregion.h"
#include "stringtable.h"
#include "SectorTreeNode.h"
#include "ltstrutils.h"
#include "streamingbuilder.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "PrefabRef.h"
#include "node_ops.h"
#include "resourceextensions.h"
#include <ctype.h>
#include <fstream>
#include <sys/stat.h>
CStreamingTreeLink::CStreamingTreeLink() : m_pOwner(NULL), m_pLink(NULL), m_pRegion(NULL)
{
}









CStreamingTreeNode* CStreamingTreeNode::GetChild(uint32 nIndex)
{
	LTASSERT(nIndex < 2, "Error: Invalid BSP node index");
	return static_cast<CStreamingTreeNode*>(m_pChildren[nIndex]);
}

const CStreamingTreeNode* CStreamingTreeNode::GetChild(uint32 nIndex) const
{
	LTASSERT(nIndex < 2, "Error: Invalid BSP node index");
	return static_cast<const CStreamingTreeNode*>(m_pChildren[nIndex]);
}

void CStreamingTreeNode::SetChild(uint32 nIndex, CStreamingTreeNode* pChild)
{
	LTASSERT(nIndex < 2, "Error: Invalid BSP node index");
	m_pChildren[nIndex] = pChild;
}


CStreamingTreeNode::CStreamingTreeNode()
{
}

CStreamingTreeNode::~CStreamingTreeNode()
{
	DeleteAndClearArray(m_Links);
}

void CStreamingTreeNode::Save(ILTOutConverter& OutFile) const
{
	OutFile << m_Links.GetSize();
	for (uint32 nLink = 0; nLink < m_Links.GetSize(); ++nLink)
		OutFile << m_Links.Get(nLink)->m_pRegion->m_nSaveIndex;
	OutFile << m_nAxis;
	OutFile << m_fSplit;
	OutFile << (m_pChildren[0] ? m_pChildren[0]->m_nSaveIndex : uint32(-1));
	OutFile << (m_pChildren[1] ? m_pChildren[1]->m_nSaveIndex : uint32(-1));
	if (m_pChildren[0])
		static_cast<const CStreamingTreeNode*>(m_pChildren[0])->Save(OutFile);
	if (m_pChildren[1])
		static_cast<const CStreamingTreeNode*>(m_pChildren[1])->Save(OutFile);
}

CStreamingRegion::CStreamingRegion() : m_bSkyPortal(false), m_nMemoryLimit(0),
	m_nSaveID(INVALID_STREAMING_REGION_SAVE_ID), m_nSourceID(uint32(-1))
{
}

CStreamingRegion::~CStreamingRegion()
{
	DeleteAndClearArray(m_Links);
	DeleteAndClearArray(m_Regions);
}

bool CStreamingRegion::Save(ILTOutConverter& OutFile, const CStreamingStringTable& Strings) const
{
	uint32 nName;
	if (!Strings.FindString(m_sName.c_str(), nName))
		return false;

	OutFile << nName;
	OutFile << m_nMemoryLimit;
	OutFile << m_Sectors.GetSize();
	for (uint32 nSector = 0; nSector < m_Sectors.GetSize(); ++nSector)
		OutFile << m_Sectors.Get(nSector)->m_nSaveIndex;

	if (m_Assets.Save(OutFile, Strings))
		return true;
	return false;
}

void CStreamingRegion::SaveRegions(ILTOutConverter& OutFile) const
{
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
		CLinkingRegion::SaveConvexRegion(OutFile, *m_Regions.Get(nRegion), *this, NULL);
	for (uint32 nLink = 0; nLink < m_Links.GetSize(); ++nLink)
		m_Links[nLink]->Save(OutFile, *this);
}

void CStreamingRegion::AddSurfaceType(uint32 nSurface)
{
	for (uint32 nIndex = 0; nIndex < m_SurfaceTypes.GetSize(); ++nIndex)
	{
		if (m_SurfaceTypes.Get(nIndex) == nSurface)
			return;
	}
	m_SurfaceTypes.Append(nSurface);
}

CStreamingData::CStreamingData() : m_nStreamingMemory(0), m_pTree(NULL)
{
}

CStreamingData::~CStreamingData()
{
	delete m_pTree;
	DeleteAndClearArray(m_Regions);
}

void CStreamingData::SetSaveIndices()
{
	uint32 nSaveIndex = 0;
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
	{
		CStreamingRegion* pRegion = m_Regions.Get(nRegion);
		pRegion->m_nSaveID = nRegion;
		for (uint32 nVolume = 0; nVolume < pRegion->m_Regions.GetSize(); ++nVolume)
			pRegion->m_Regions[nVolume]->m_nSaveIndex = nSaveIndex++;

		for (uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); ++nLink)
		{
			CLinkingRegion* pLink = pRegion->m_Links[nLink];
			for (uint32 nVolume = 0; nVolume < pLink->m_Regions.GetSize(); ++nVolume)
				pLink->m_Regions[nVolume]->m_nSaveIndex = nSaveIndex++;
		}
	}
	if (m_pTree)
		m_pTree->SetSaveIndices(0);
}

const CConvexRegion* CStreamingData::FindStartRegion(const LTVector& vStart) const
{
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
	{
		const CStreamingRegion* pRegion = m_Regions.Get(nRegion);
		for (uint32 nVolume = 0; nVolume < pRegion->m_Regions.GetSize(); ++nVolume)
		{
			if (pRegion->m_Regions.Get(nVolume)->Contains(vStart))
				return pRegion->m_Regions.Get(nVolume);
		}
		for (uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); ++nLink)
		{
			const CLinkingRegion* pLink = pRegion->m_Links[nLink];
			for (uint32 nVolume = 0; nVolume < pLink->m_Regions.GetSize(); ++nVolume)
			{
				if (pLink->m_Regions.Get(nVolume)->Contains(vStart))
					return pLink->m_Regions.Get(nVolume);
			}
		}
	}
	return NULL;
}

struct SStreamingHeader
{
	void Save(ILTOutConverter& OutFile) const;

	uint32 m_nStringBytes;
	uint32 m_nGlobalMemory;
	uint32 m_nStreamingMemory;
	uint32 m_nRegions;
	uint32 m_nAssets;
	uint32 m_nConvexRegions;
	uint32 m_nPolies;
	uint32 m_nVertices;
	uint32 m_nTreeNodes;
	uint32 m_nStartVolume;
	uint32 m_nSectors;
};

void SStreamingHeader::Save(ILTOutConverter& OutFile) const
{
	OutFile << m_nStringBytes;
	OutFile << m_nGlobalMemory;
	OutFile << m_nStreamingMemory;
	OutFile << m_nRegions;
	OutFile << m_nAssets;
	OutFile << m_nConvexRegions;
	OutFile << m_nPolies;
	OutFile << m_nVertices;
	OutFile << m_nTreeNodes;
	OutFile << m_nStartVolume;
	OutFile << m_nSectors;
}

static void CountGeometry(SStreamingHeader& Header, const CMoArray<CConvexRegion*>& Regions)
{
	Header.m_nConvexRegions += Regions.GetSize();
	for (uint32 nRegion = 0; nRegion < Regions.GetSize(); ++nRegion)
	{
		const CConvexRegion* pRegion = Regions.Get(nRegion);
		Header.m_nPolies += pRegion->m_Polies.GetSize();
		for (uint32 nPoly = 0; nPoly < pRegion->m_Polies.GetSize(); ++nPoly)
			Header.m_nVertices += pRegion->m_Polies[nPoly]->m_Vertices.GetSize();
	}
}

void CStreamingData::GetHeader(SStreamingHeader& Header, CStreamingStringTable& Strings) const
{
	Header.m_nRegions = m_Regions.GetSize();
	Header.m_nTreeNodes = m_pTree ? m_pTree->GetNodeCount() : 0;
	Header.m_nGlobalMemory = m_GlobalRegion.m_nMemoryLimit;
	Header.m_nStreamingMemory = m_nStreamingMemory;
	Header.m_nAssets = 0;
	Header.m_nConvexRegions = 0;
	Header.m_nPolies = 0;
	Header.m_nVertices = 0;
	Header.m_nSectors = 0;
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
	{
		const CStreamingRegion* pRegion = m_Regions.Get(nRegion);
		Strings.AddString(pRegion->m_sName.c_str());
		pRegion->m_Assets.AddStrings(Strings);
		Header.m_nAssets += pRegion->m_Assets.GetSize();
		Header.m_nSectors += pRegion->m_Sectors.GetSize();
		CountGeometry(Header, pRegion->m_Regions);
		for (uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); ++nLink)
			CountGeometry(Header, pRegion->m_Links.Get(nLink)->m_Regions);
	}
	m_GlobalRegion.m_Assets.AddStrings(Strings);
	Header.m_nAssets += m_GlobalRegion.m_Assets.GetSize();
	Header.m_nStringBytes = Strings.GetSize();
	const CConvexRegion* pStart = FindStartRegion(m_vStart);
	Header.m_nStartVolume = pStart ? pStart->m_nSaveIndex : uint32(-1);
}

bool CStreamingData::Save(ILTOutConverter& OutFile)
{
	SetSaveIndices();

	CStreamingStringTable Strings;
	SStreamingHeader Header;
	GetHeader(Header, Strings);
	Header.Save(OutFile);

	uint32 nStringBytes;
	const char* pStrings;
	Strings.GetData(nStringBytes, pStrings);
	for (uint32 nByte = 0; nByte < nStringBytes; ++nByte)
		OutFile << pStrings[nByte];

	m_GlobalRegion.m_Assets.Save(OutFile, Strings);
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
	{
		if (!m_Regions[nRegion]->Save(OutFile, Strings))
			return false;
	}
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
		m_Regions[nRegion]->SaveRegions(OutFile);
	if (m_pTree)
		m_pTree->Save(OutFile);
	return true;
}
