#include "bdefs.h"
#include "aabspnode.h"

CAABSPNode::CAABSPNode() : m_nSaveIndex(uint32(-1))
{
	m_nAxis = 0;
	m_fSplit = 0.0f;
	m_pChildren[0] = NULL;
	m_pChildren[1] = NULL;
}

uint32 CAABSPNode::GetNodeCount() const
{
	const uint32 nLeft = m_pChildren[0] ? m_pChildren[0]->GetNodeCount() : 0;
	const uint32 nRight = m_pChildren[1] ? m_pChildren[1]->GetNodeCount() : 0;
	return nLeft + nRight + 1;
}

uint32 CAABSPNode::SetSaveIndices(uint32 nNext)
{
	m_nSaveIndex = nNext++;
	if (m_pChildren[0])
		nNext = m_pChildren[0]->SetSaveIndices(nNext);
	if (m_pChildren[1])
		nNext = m_pChildren[1]->SetSaveIndices(nNext);
	return nNext;
}

CAABSPNode::~CAABSPNode()
{
	FreeChildren();
}

void CAABSPNode::FreeChildren()
{
	delete m_pChildren[0];
	delete m_pChildren[1];
	m_pChildren[0] = NULL;
	m_pChildren[1] = NULL;
}
