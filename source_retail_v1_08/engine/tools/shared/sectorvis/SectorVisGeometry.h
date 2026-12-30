#ifndef __SECTORVISGEOMETRY_H__
#define __SECTORVISGEOMETRY_H__

#include "convexutil.h"
#include <vector>

class CSector;
class CSectorTreeNode;
class ILTOutConverter;
struct SSectorVisHeader;

class CSectorPortal : public CConvexRegionPoly
{
public:
	CSectorPortal();
	~CSectorPortal();
	void Save(ILTOutConverter& OutFile) const;
	BOOL LinksTo(const CSector* pSector) const;
	const CSector* GetOtherSector(const CSector* pSector) const;
	CSector* GetOtherSector(const CSector* pSector);

	CSector* m_pConnects[2];
	uint32 m_nSaveIndex;
};

class CSector : public CConvexRegion
{
public:
	CSector();
	~CSector();
	void Save(ILTOutConverter& OutFile) const;
	bool AddVisibleSector(const CSector* pSector);
	const char* GetName() const { return m_sName.c_str(); }
#ifdef DIRECTEDITOR_BUILD
	BOOL HasRenderNode() const;
	void ClearVisibility();
#endif

	CMoArray<CSectorPortal*> m_Portals;
	CMoArray<const CSector*> m_VisibleSectors;
	uint32 m_nRenderNodeIndex;
	bool m_bAxisAligned;
};

class CPreSectorList
{
public:
	CPreSectorList();
	~CPreSectorList();
	void SetSaveIndices();
	void Save(ILTOutConverter& OutFile) const;
	uint32 GetNumSectors() const { return m_Sectors.GetSize(); }
	CSector*& GetSector(uint32 nIndex) const { return m_Sectors.Get(nIndex); }

	void GetVisibilityHeader(SSectorVisHeader& Header) const;

	CSectorTreeNode* m_pTree;
	CMoArray<CSector*> m_Sectors;
	CMoArray<CSectorPortal*> m_Portals;
};

#endif
