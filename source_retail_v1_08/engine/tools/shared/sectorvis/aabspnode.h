#ifndef __AABSPNODE_H__
#define __AABSPNODE_H__

#include "bdefs.h"

class CAABSPNode
{
public:
	CAABSPNode();
	virtual ~CAABSPNode();

	void FreeChildren();
	uint32 GetNodeCount() const;
	uint32 SetSaveIndices(uint32 nNext);

	uint32 m_nAxis;
	float m_fSplit;
	uint32 m_nSaveIndex;
	CAABSPNode* m_pChildren[2];
};

#endif
