#ifndef __SECTORVISBUILDER_H__
#define __SECTORVISBUILDER_H__

#include "bdefs.h"
#include "ltmatrix.h"
#include "dynarray.h"
#include <vector>

class CConvexRegionPoly;
class CEditRegion;
class CPreSectorList;
class CSector;
class CSectorPortal;
class CSectorTreeNode;
class CWorldNode;

class CSectorVisBuilder
{
public:
	typedef void (*TMessageFn)(uint32 nSeverity, const CSector* pSector,
		const char* pszMessage, void* pUserData);

	CSectorVisBuilder();
	~CSectorVisBuilder();
	CPreSectorList* Build(CWorldNode* pRoot, bool bGenerateVisibleSets, bool bIncludePrefabs,
		TMessageFn pMessageFn, void* pUserData);
	bool RemoveSectorBrushes(CEditRegion* pRegion, CWorldNode* pNode);

private:

	typedef bool (CSectorVisBuilder::*TBrushFn)(CWorldNode*, CWorldNode*, const LTMatrix&);

	bool Init(TMessageFn pMessageFn, void* pUserData);
	void Term();
	void ClearMessageFn() { m_pMessageFn = NULL; m_pMessageData = NULL; }
	void Report(uint32 nSeverity, const CSector* pSector, const char* pszFormat, ...);
	bool VisitBrushes(CWorldNode* pNode, bool bIncludePrefabs, TBrushFn pFn,
		CWorldNode* pPrefab, const LTMatrix& mTransform);
	bool AddSector(CWorldNode* pNode, CWorldNode* pPrefab, const LTMatrix& mTransform);
	bool AddExtrusionSector(CWorldNode* pNode, CWorldNode* pPrefab, const LTMatrix& mTransform);
	bool CheckForIntersectingSectors();
	CSectorTreeNode* BuildSectorTree(const CMoArray<CSector*>& Sectors);
	bool GeneratePortals();
	CSectorPortal* CreatePortal(const CConvexRegionPoly& Subject, const CConvexRegionPoly& Clipper,
		const CSector* pOwner, const CSector* pOther);
	void VerifyPortalFacing(CSectorPortal* pPortal);
	bool GenerateInitialVisibleSets();
	bool GeneratePortalVisibleSet(const CSectorPortal* pPortal, CSector* pSector);
	bool IsOuterEdgePlane(const CConvexRegionPoly& Poly1, const CConvexRegionPoly& Poly2,
		const LTPlane& Plane, bool& bFlip);
	bool AddOuterEdgePlane(const CConvexRegionPoly& Poly1, const CConvexRegionPoly& Poly2,
		const LTVector& vPoint, const LTVector& vEdgeStart, const LTVector& vEdgeEnd,
		std::vector<LTPlane>& Planes);
	bool BuildPortalFrustum(const CConvexRegionPoly& Source, const CConvexRegionPoly& Target,
		std::vector<LTPlane>& Planes);
	bool ClipPortal(const CConvexRegionPoly& Poly, const std::vector<LTPlane>& Planes,
		CConvexRegionPoly& Result);

	TMessageFn m_pMessageFn;
	void* m_pMessageData;
	CPreSectorList* m_pVisSet;
};

#endif
