#include "bdefs.h"
#include "SectorVisGeometry.h"
#include "iltoutconverter.h"

CSectorPortal::CSectorPortal() :
	m_nSaveIndex(0)
{
	m_pConnects[0] = NULL;
	m_pConnects[1] = NULL;
}

CSectorPortal::~CSectorPortal()
{
}

BOOL CSectorPortal::LinksTo(const CSector* pSector) const
{
	return (m_pConnects[0] == pSector) || (m_pConnects[1] == pSector);
}






const CSector* CSectorPortal::GetOtherSector(const CSector* pSector) const
{
	LTASSERT(LinksTo(pSector), "");
	return (m_pConnects[0] != pSector) ? m_pConnects[0] : m_pConnects[1];
}

CSector* CSectorPortal::GetOtherSector(const CSector* pSector)
{
	LTASSERT(LinksTo(pSector), "");
	return (m_pConnects[0] != pSector) ? m_pConnects[0] : m_pConnects[1];
}

void CSectorPortal::Save(ILTOutConverter& OutFile) const
{
	OutFile << (uint16)m_Vertices.GetSize();
	for( uint32 nCurrVert = 0; nCurrVert < m_Vertices.GetSize(); ++nCurrVert )
	{
		OutFile << m_Vertices[nCurrVert];
	}

	OutFile << m_Plane;

	LTVector vCenter(0.0f, 0.0f, 0.0f);
	float fRadius = 0.0f;

	if( m_Vertices.GetSize() > 0 )
	{
		const LTVector& vFirst = m_Vertices[0];
		LTVector vMin = vFirst;
		LTVector vMax = vFirst;
		for( uint32 nCurrVert = 1; nCurrVert < m_Vertices.GetSize(); ++nCurrVert )
		{
			vMin.Min(m_Vertices[nCurrVert]);
			vMax.Max(m_Vertices[nCurrVert]);
		}

		vCenter = (vMin + vMax) * 0.5f;

		for( uint32 nCurrVert = 0; nCurrVert < m_Vertices.GetSize(); ++nCurrVert )
		{
			float fDist = vCenter.Dist(m_Vertices[nCurrVert]);
			fRadius = LTMAX(fRadius, fDist);
		}
	}

	OutFile << vCenter;
	OutFile << fRadius;
}
