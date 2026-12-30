#ifndef __WORLD_TREE_H__
#define __WORLD_TREE_H__

#include "jltlink.h"
#include "iltoutconverter.h"

#define MAX_WTNODE_CHILDREN		4
#define MAX_NODE_LEVEL			16

// Plane identifiers.
#define WTPLANE_LEFT	0	// +x
#define WTPLANE_RIGHT	1	// -x
#define WTPLANE_BACK	2	// +z
#define WTPLANE_FRONT	3	// -z
#define NUM_WTPLANES	4

class WorldTree;

class WorldTreeNode
{
friend class WorldTree;

public:

					WorldTreeNode();
					~WorldTreeNode();

	void			Clear();
	void			Term();
	void			TermChildren();

	// Sets m_BBoxMin, m_BBoxMax, m_vCenter, and m_MinSize.
	void			SetBBox(const LTVector& boxMin, const LTVector& boxMax);
	void			GetBBox(LTVector *pBoxMin, LTVector *pBoxMax);

	inline bool		HasChildren() const { return !!m_Children[0][0]; }

	// Sets up the specified bounding plane.  iPlane must be one of the
	// WTPLANE_ defines.  The planes point towards the INSIDE of the node.
	LTPlane			SetupPlane(uint32 iPlane) const;

	// Returns the number of nodes in this node's subtree (including the node itself).
	uint32			NumSubtreeNodes() const;

	// Save the tree layout.
	void			SaveLayout(ILTOutConverter &OutFile, uint8 &curByte, uint8 &curBit) const;

	// Create child nodes.
	bool			Subdivide();

public:

	// Bounding box.
	LTVector			m_BBoxMin;
	LTVector			m_BBoxMax;

	// Centerpoint of the bounding box.
	LTVector			m_vCenter;

	// Minimum size in X/Z dimension.
	float				m_MinSize;

	union
	{
		// Referenced as (+x, +z).  If m_Children[0][0] is set, then
		// all of them are set.  Use HasChildren() to determine this.
		WorldTreeNode	*m_Children[2][2];

		// For simpler loops..
		WorldTreeNode	*m_ChildrenA[MAX_WTNODE_CHILDREN];
	};
};


class WorldTree
{
public:

					WorldTree();

	void			Term();

	// Save the node layout.
	bool			SaveLayout(ILTOutConverter &OutFile) const;

	inline WorldTreeNode*	GetRootNode()	{ return &m_RootNode; }

public:

	// Root of tree (depth value 0).
	WorldTreeNode	m_RootNode;

	// These are maintained for debugging info..
	uint32			m_nNodes;
	uint32			m_nDepth;	// Max depth.
};


#endif
