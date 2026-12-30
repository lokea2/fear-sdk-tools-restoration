#ifndef __SECTORTREENODE_H__
#define __SECTORTREENODE_H__

#include "bdefs.h"
#include "dynarray.h"
#include "aabspnode.h"

class CConvexRegion;
class CSector;
class ILTOutConverter;

class CSectorTreeNode : public CAABSPNode
{
public:
	CSectorTreeNode();
	virtual ~CSectorTreeNode();

	uint32 GetDepth() const;

	const CSectorTreeNode* GetChild(uint32 nIndex) const;
	CSectorTreeNode* GetChild(uint32 nIndex);
	void SetChild(uint32 nIndex, CSectorTreeNode* pChild);
	void Save(ILTOutConverter& OutFile) const;

	CMoArray<CSector*> m_Sectors;
};

bool SplitSectors(const CMoArray<CConvexRegion*>& Regions, uint32& nAxis, float& fSplit,
	CMoArray<uint32>& Crossing, CMoArray<uint32>& Left, CMoArray<uint32>& Right);

#endif
