#ifndef NAVMESHDATA_H
#define NAVMESHDATA_H

#include "BrushHull.h"
#include <string>
#include <vector>

class CEditBrush;
class CPreMainWorld;
class CWorldNode;
class ILTOutConverter;

struct SNavMeshBrush
{
	CEditBrush* m_pBrush;
	uint32 m_nMeshIndex;
	int32 m_nLinkIndex;
};

struct SNavMeshCarver
{
	CEditBrush* m_pBrush;
	CBrushHull m_Hull;

	~SNavMeshCarver() {}
};

struct SNavMeshRegion
{
	std::vector<SNavMeshCarver> m_Carvers;
};

struct SNavMeshCoverNode
{
	int32 m_nIndex;
	std::string m_sName;
	LTVector m_vPos;
};

struct SNavMeshRestriction
{
	uint32 m_nMeshIndex;
	bool m_bInclude;
	std::vector<std::string> m_Characters;
	std::string m_sType;
};

typedef std::vector<CWorldNode*> TNavMeshNodes;

class CNavMeshData
{
public:
	CNavMeshData();
	~CNavMeshData();

	bool Save(ILTOutConverter* pOut) const;
	bool AddBlindData(CPreMainWorld* pWorld, const std::vector<uint8>& bytes) const;
	void ReportStats() const;

	void LoadRestrictions(const TNavMeshNodes& roots);
	void AddBrush(CEditBrush* pBrush, uint32 nMeshIndex, int32 nLinkIndex);
	void AddCarver(CEditBrush* pBrush);
	void AddRegion(CWorldNode* pNode);
	void AddCoverNode(CWorldNode* pNode);
	int32 AddLink(CWorldNode* pNode);
	void CalculateBounds();

	uint32 GetNumCarvers() const { return m_Carvers.m_Carvers.size(); }
	uint32 GetNumLinks() const { return m_Links.size(); }
	uint32 GetNumRegions() const { return m_Regions.size(); }
	const SNavMeshCarver* GetCarver(uint32 nIndex) const;
	CWorldNode* GetLink(uint32 nIndex) const;
	SNavMeshRegion* GetRegion(uint32 nIndex) const;

	CWorldNode* m_pPrimaryRoot;
	uint32 m_nRootCount;

private:
	friend class CAINavMeshBuilder;
	void ReadRestrictions(const TNavMeshNodes& roots);
	void SaveRegion(ILTOutConverter* pOut, const SNavMeshRegion& region) const;
	void ProjectCarver(CEditBrush* pBrush, SNavMeshRegion& region);

	std::vector<SNavMeshBrush> m_Brushes;
	SNavMeshRegion m_Carvers;
	TNavMeshNodes m_Links;
	std::vector<SNavMeshRegion*> m_Regions;
	std::vector<SNavMeshCoverNode*> m_CoverNodes;
	std::vector<SNavMeshRestriction> m_Restrictions;
	LTVector m_vMin;
	LTVector m_vMax;
};

#endif
