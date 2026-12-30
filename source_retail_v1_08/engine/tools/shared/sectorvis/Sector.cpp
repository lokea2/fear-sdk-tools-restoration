
#include "bdefs.h"
#include "SectorVisGeometry.h"
#include "iltoutconverter.h"

#ifdef DIRECTEDITOR_BUILD
BOOL CSector::HasRenderNode() const
{
	return m_nRenderNodeIndex != uint32(-1);
}
#endif

void CSector::Save(ILTOutConverter& OutFile) const
{
	OutFile.WriteString(GetName());
	OutFile << m_vMin;
	OutFile << m_vMax;

	if( m_bAxisAligned )
	{
		OutFile << (uint32)0;
	}
	else
	{
		OutFile << m_Polies.GetSize();
		for( uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly )
		{
			OutFile << m_Polies[nPoly]->m_Plane.m_Normal;
			const CConvexRegionPoly* pPoly = m_Polies[nPoly];
			const float fDist = pPoly->m_Plane.Dist();
			OutFile << fDist;
		}
	}

	const uint32 nPortals = m_Portals.GetSize();
	OutFile << nPortals;
	for( uint32 nPortal = 0; nPortal < m_Portals.GetSize(); ++nPortal )
	{
		OutFile << m_Portals[nPortal]->m_nSaveIndex;
	}

	OutFile << m_nRenderNodeIndex;
}

#ifdef DIRECTEDITOR_BUILD
void CSector::ClearVisibility()
{
	m_Portals.Term();
	m_VisibleSectors.Term();
}
#endif

bool CSector::AddVisibleSector(const CSector* pSector)
{
	for( uint32 nSector = 0; nSector < m_VisibleSectors.GetSize(); ++nSector )
	{
		if( m_VisibleSectors[nSector] == pSector )
			return false;
	}

	m_VisibleSectors.Append(pSector);
	return true;
}

CSector::CSector()
{
	m_bAxisAligned = false;
	m_nRenderNodeIndex = (uint32)-1;
}

CSector::~CSector()
{
	m_Portals.Term();
	m_VisibleSectors.Term();
}
