// Collects the navigation mesh nodes of a level and hands them to the packer. The file name is ours:
// the code stands between NavMeshData.obj and ApplyShadowOverrides.obj in WorldPacker.dll.
#ifndef __AINAVMESHBUILDER_H__
#define __AINAVMESHBUILDER_H__

#include "NavMeshData.h"

class CAINavMeshBuilder
{
public:
	CAINavMeshBuilder();
	~CAINavMeshBuilder();
	CNavMeshData* Collect(CEditRegion* pRegion, const LTVector& vWorldOffset);

private:
	uint8 HasBrushType(CWorldNode* pBrush, const char* pszType);
	bool IsValidBrush(CEditBrush* pBrush);
	bool IsValidNavMeshLink(CWorldNode* pNode);
	bool IsValidNavMeshCarver(CEditBrush* pBrush);
	bool IsValidNavMeshRegion(CWorldNode* pNode);
	void CollectNavMeshCarvers(CWorldNode* pNode, CNavMeshData* pData);
	void CollectNavMeshRegions(CWorldNode* pNode, CNavMeshData* pData);
	void CollectNavMeshCoverNodes(CWorldNode* pNode, CNavMeshData* pData);
	uint32 CollectNavMeshRoots(CWorldNode* pNode, TNavMeshNodes* pRoots);
	void DestroyNavMeshCarvers(CEditRegion* pRegion, CNavMeshData* pData);
	void DestroyNavMeshRegionBrushes(CEditRegion* pRegion, CNavMeshData* pData);
	void DetachNavMeshLinks(CEditRegion* pRegion, CNavMeshData* pData);
	void AttachNavMeshLinks(CEditRegion* pRegion, CNavMeshData* pData, CWorldNode* pRoot);
	void CollectBrushes(CWorldNode* pNode, uint32 nMeshIndex, CNavMeshData* pData);

	CEditRegion* m_pRegion;
	TNavMeshNodes m_Roots;
	CWorldNode* m_pPrimaryRoot;
	CNavMeshData* m_pData;
	LTVector m_vWorldOffset;
};

#endif
