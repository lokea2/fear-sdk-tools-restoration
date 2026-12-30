#ifndef __STREAMINGTREENODE_H__
#define __STREAMINGTREENODE_H__

#include "bdefs.h"
#include "dynarray.h"
#include "aabspnode.h"

class CConvexRegion;
class CLinkingRegion;
class CStreamingRegion;
class ILTOutConverter;

class CStreamingTreeLink
{
public:
	CStreamingTreeLink();

	CStreamingRegion* m_pOwner;
	CLinkingRegion* m_pLink;
	CConvexRegion* m_pRegion;
};

class CStreamingTreeNode : public CAABSPNode
{
public:
	CStreamingTreeNode();
	virtual ~CStreamingTreeNode();

	CStreamingTreeNode* GetChild(uint32 nIndex);
	const CStreamingTreeNode* GetChild(uint32 nIndex) const;
	void SetChild(uint32 nIndex, CStreamingTreeNode* pChild);
	void Save(ILTOutConverter& OutFile) const;

	CMoArray<CStreamingTreeLink*> m_Links;
};

typedef CStreamingTreeNode CBaseStreamingTreeNode;

#endif
