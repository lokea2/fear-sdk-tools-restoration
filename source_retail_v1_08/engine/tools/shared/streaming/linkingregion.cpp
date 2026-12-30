#include "bdefs.h"
#include "linkingregion.h"
#include "streamingregion.h"
#include "SectorVisGeometry.h"
#include "iltoutconverter.h"

CLinkingRegion::CLinkingRegion() : m_nSourceID(uint32(-1)), m_pLink(NULL)
{
}

CLinkingRegion::~CLinkingRegion()
{
	DeleteAndClearArray(m_Regions);
}

void CLinkingRegion::Save(ILTOutConverter& OutFile, const CStreamingRegion& Owner) const
{
	for (uint32 nRegion = 0; nRegion < m_Regions.GetSize(); ++nRegion)
		SaveConvexRegion(OutFile, *m_Regions.Get(nRegion), Owner, m_pLink);
}



void CLinkingRegion::SaveConvexRegion(ILTOutConverter& OutFile, const CConvexRegion& Region,
	const CStreamingRegion& Owner, const CStreamingRegion* pLink)
{
	LTASSERT(Owner.m_nSaveID != INVALID_STREAMING_REGION_SAVE_ID, "Error: Owner did not have valid save ID setup");
	LTASSERT(!pLink || pLink->m_nSaveID != INVALID_STREAMING_REGION_SAVE_ID, "Error: Linked region did not have valid save ID setup");

	OutFile << Owner.m_nSaveID;
	OutFile << (pLink ? pLink->m_nSaveID : INVALID_STREAMING_REGION_SAVE_ID);
	const CMoArray<CConvexRegionPoly*>& Polies = Region.m_Polies;
	OutFile << Polies.GetSize();
	for (uint32 nPoly = 0; nPoly < Polies.GetSize(); ++nPoly)
	{
		const LTPlane& Plane = Polies.Get(nPoly)->m_Plane;
		OutFile << Plane;
	}

	for (uint32 nPoly = 0; nPoly < Polies.GetSize(); ++nPoly)
	{
		const CMoArray<LTVector>& Vertices = Polies.Get(nPoly)->m_Vertices;
		OutFile << Vertices.GetSize();
		for (uint32 nVert = 0; nVert < Vertices.GetSize(); ++nVert)
			OutFile << Vertices.Get(nVert);
	}
}
