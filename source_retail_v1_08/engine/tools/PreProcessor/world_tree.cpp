#include "bdefs.h"
#include "world_tree.h"

// -------------------------------------------------------------------------------- //
// WorldTreeNode.
// -------------------------------------------------------------------------------- //

WorldTreeNode::WorldTreeNode()
{
	Clear();
}


WorldTreeNode::~WorldTreeNode()
{
	Term();
}


void WorldTreeNode::Clear()
{
	uint32 i;

	for(i=0; i < MAX_WTNODE_CHILDREN; i++)
	{
		m_ChildrenA[i] = NULL;
	}

	m_vCenter.Init();
	m_BBoxMin.Init();
	m_BBoxMax.Init();
}


void WorldTreeNode::SetBBox(const LTVector& boxMin, const LTVector& boxMax)
{
	LTVector halfBox;

	m_BBoxMin = boxMin;
	m_BBoxMax = boxMax;
	halfBox = (boxMax - boxMin) * 0.5f;
	m_vCenter = boxMin + halfBox;
	m_MinSize = LTMIN(boxMax.x - boxMin.x, boxMax.z - boxMin.z);
}


void WorldTreeNode::Term()
{
	// Free child nodes.
	TermChildren();

	Clear();
}


void WorldTreeNode::TermChildren()
{
	uint32 i;

	for(i=0; i < MAX_WTNODE_CHILDREN; i++)
	{
		if(m_ChildrenA[i])
		{
			delete m_ChildrenA[i];
			m_ChildrenA[i] = NULL;
		}
	}
}


LTPlane WorldTreeNode::SetupPlane(uint32 iPlane) const
{
	if(iPlane == WTPLANE_LEFT)
	{
		return LTPlane(LTVector(1.0f, 0.0f, 0.0f), m_BBoxMin.x);
	}
	else if(iPlane == WTPLANE_RIGHT)
	{
		return LTPlane(LTVector(-1.0f, 0.0f, 0.0f), -m_BBoxMax.x);
	}
	else if(iPlane == WTPLANE_BACK)
	{
		return LTPlane(LTVector(0.0f, 0.0f, 1.0f), m_BBoxMin.z);
	}
	else if(iPlane == WTPLANE_FRONT)
	{
		return LTPlane(LTVector(0.0f, 0.0f, -1.0f), -m_BBoxMax.z);
	}




	LTERROR("Invalid plane index provided");
	return LTPlane(LTVector(0.0f, 0.0f, 0.0f), 0.0f);
}


uint32 WorldTreeNode::NumSubtreeNodes() const
{
	uint32 i, nChildren;

	nChildren = 1;

	if(HasChildren())
	{
		for(i=0; i < MAX_WTNODE_CHILDREN; i++)
		{
			nChildren += m_ChildrenA[i]->NumSubtreeNodes();
		}
	}

	return nChildren;
}


void WorldTreeNode::SaveLayout(ILTOutConverter &OutFile, uint8 &curByte, uint8 &curBit) const
{
	uint32 i;

	if(HasChildren())
	{
		curByte |= (1<<curBit);
	}

	curBit++;
	if(curBit == 8)
	{
		OutFile << curByte;
		curByte = curBit = 0;
	}

	if(HasChildren())
	{
		for(i=0; i < MAX_WTNODE_CHILDREN; i++)
		{
			m_ChildrenA[i]->SaveLayout(OutFile, curByte, curBit);
		}
	}
}


bool WorldTreeNode::Subdivide()
{
	uint32 i;
	LTVector vSubSize;

	// Allocate..
	for(i=0; i < MAX_WTNODE_CHILDREN; i++)
	{
		m_ChildrenA[i] = new WorldTreeNode;
		if(!m_ChildrenA[i])
		{
			Term();
			return false;
		}
	}

	vSubSize = (m_BBoxMax - m_BBoxMin) * 0.5f;

	// -x -z
	m_Children[0][0]->SetBBox(
		LTVector(m_vCenter.x - vSubSize.x, m_BBoxMin.y, m_vCenter.z - vSubSize.z),
		LTVector(m_vCenter.x, m_BBoxMax.y, m_vCenter.z));

	// -x +z
	m_Children[0][1]->SetBBox(
		LTVector(m_vCenter.x - vSubSize.x, m_BBoxMin.y, m_vCenter.z),
		LTVector(m_vCenter.x, m_BBoxMax.y, m_vCenter.z + vSubSize.z));

	// +x -z
	m_Children[1][0]->SetBBox(
		LTVector(m_vCenter.x, m_BBoxMin.y, m_vCenter.z - vSubSize.z),
		LTVector(m_vCenter.x + vSubSize.x, m_BBoxMax.y, m_vCenter.z));

	// +x +z
	m_Children[1][1]->SetBBox(
		LTVector(m_vCenter.x, m_BBoxMin.y, m_vCenter.z),
		LTVector(m_vCenter.x + vSubSize.x, m_BBoxMax.y, m_vCenter.z + vSubSize.z));

	return true;
}


// -------------------------------------------------------------------------------- //
// WorldTree.
// -------------------------------------------------------------------------------- //

WorldTree::WorldTree()
{
	m_nNodes = 0;
	m_nDepth = 0;
}


void WorldTree::Term()
{
	m_RootNode.Term();
	m_nNodes = 0;
	m_nDepth = 0;
}


bool WorldTree::SaveLayout(ILTOutConverter &OutFile) const
{
	uint8 curByte, curBit;

	OutFile << m_RootNode.m_BBoxMin << m_RootNode.m_BBoxMax;
	OutFile << m_RootNode.NumSubtreeNodes();
	OutFile << (uint32)0;

	curByte = 0;
	curBit = 0;
	m_RootNode.SaveLayout(OutFile, curByte, curBit);
	if(curBit != 0)
	{
		OutFile << curByte;
	}

	return true;
}
