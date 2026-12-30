// CPreSectorList and SSectorVisHeader. Retail keeps them in their own object
// (0x1002CF00..0x1002D3BA, just before the CSectorVisBuilder code): Init calls
// the CPreSectorList constructor out of line.
#include "bdefs.h"
#include "SectorVisBuilder.h"
#include "SectorTreeNode.h"
#include "SectorVisGeometry.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "PrefabRef.h"
#include "geomroutines.h"
#include "node_ops.h"
#include "ltstrutils.h"
#include "iltoutconverter.h"
#include "polyclip.h"
#include <algorithm>
#include <float.h>
#include <stdarg.h>

CPreSectorList::CPreSectorList() : m_pTree(NULL)
{
}

CPreSectorList::~CPreSectorList()
{
	delete m_pTree;
	DeleteAndClearArray(m_Portals);
	DeleteAndClearArray(m_Sectors);
}

void CPreSectorList::SetSaveIndices()
{
	for (uint32 nSector = 0; nSector < m_Sectors.GetSize(); ++nSector)
		m_Sectors.Get(nSector)->m_nSaveIndex = nSector;
	for (uint32 nPortal = 0; nPortal < m_Portals.GetSize(); ++nPortal)
		m_Portals.Get(nPortal)->m_nSaveIndex = nPortal;
	if (m_pTree)
		m_pTree->SetSaveIndices(0);
}

struct SSectorVisHeader
{
	void Save(ILTOutConverter& OutFile) const;

	uint32 m_nSectors;
	uint32 m_nPortals;
	uint32 m_nTreeNodes;
	uint32 m_nTreeDepth;
	uint32 m_nPortalVertices;
	uint32 m_nSectorNameBytes;
	uint32 m_nSectorPlanes;
	uint32 m_nSectorPortals;
};

void SSectorVisHeader::Save(ILTOutConverter& OutFile) const
{
	OutFile << m_nSectors;
	OutFile << m_nPortals;
	OutFile << m_nTreeNodes;
	OutFile << m_nTreeDepth;
	OutFile << m_nPortalVertices;
	OutFile << m_nSectorNameBytes;
	OutFile << m_nSectorPlanes;
	OutFile << m_nSectorPortals;
}

static uint32 GetPaddedSize(uint32 nSize, uint32 nAlign)
{
	const uint32 nRem = nSize % nAlign;
	return nRem ? nSize - nRem + nAlign : nSize;
}


void CPreSectorList::GetVisibilityHeader(SSectorVisHeader& Header) const
{
	Header.m_nSectors = m_Sectors.GetSize();
	Header.m_nPortals = m_Portals.GetSize();
	if (m_pTree)
	{
		Header.m_nTreeNodes = m_pTree->GetNodeCount();
		Header.m_nTreeDepth = m_pTree->GetDepth();
	}
	else
	{
		Header.m_nTreeNodes = 0;
		Header.m_nTreeDepth = 0;
	}
	Header.m_nPortalVertices = 0;
	for (uint32 nPortal = 0; nPortal < m_Portals.GetSize(); ++nPortal)
		Header.m_nPortalVertices += m_Portals.Get(nPortal)->m_Vertices.GetSize();
	Header.m_nSectorNameBytes = 0;
	Header.m_nSectorPlanes = 0;
	Header.m_nSectorPortals = 0;
	for (uint32 nSector = 0; nSector < m_Sectors.GetSize(); ++nSector)
	{
		const CSector* pSector = m_Sectors.Get(nSector);
		const char* pszName = pSector->m_sName.c_str();
		const uint32 nLength = pszName ? strlen(pszName) : 0;
		Header.m_nSectorNameBytes += GetPaddedSize(nLength + 1, sizeof(uint32));
		Header.m_nSectorPortals += pSector->m_Portals.GetSize();
		if (!pSector->m_bAxisAligned)
			Header.m_nSectorPlanes += pSector->m_Polies.GetSize();
	}
}

void CPreSectorList::Save(ILTOutConverter& OutFile) const
{
	SSectorVisHeader Header;
	GetVisibilityHeader(Header);
	Header.Save(OutFile);
	for (uint32 nPortal = 0; nPortal < m_Portals.GetSize(); ++nPortal)
		m_Portals.Get(nPortal)->Save(OutFile);
	for (uint32 nSector = 0; nSector < m_Sectors.GetSize(); ++nSector)
		m_Sectors.Get(nSector)->Save(OutFile);
	if (m_pTree)
		m_pTree->Save(OutFile);
}
