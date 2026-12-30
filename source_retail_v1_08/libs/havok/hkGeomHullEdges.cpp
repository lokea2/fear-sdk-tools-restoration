// @flags /O2 /GL-
// Havok (third-party physics library): copies the marked half-edges of one
// hull onto the end of another and renumbers their links.
#include "hkgeomhull.h"

// @retail 0x100682a0: edges whose flag is 1 or 2 are appended to hull; remap
// gives each source edge its new index (0xffff when it was dropped)
void hkGeomConvexHullBuilder::appendAndReindexEdges(const hkGeomHull &source, hkBool unused, hkGeomHull &hull, hkArray<unsigned short> &remap)
{
	remap.setSize(source.m_edges.getSize());
	const int firstEdge = hull.m_edges.getSize();
	int i;
	for (i = 0; i < source.m_edges.getSize(); i++)
	{
		const hkGeomEdge &edge = source.m_edges[i];
		if (edge.m_info == 1 || edge.m_info == 2)
		{
			remap[i] = (unsigned short)hull.m_edges.getSize();
			hull.m_edges.pushBack(edge);
		}
		else
		{
			remap[i] = 0xffff;
		}
	}
	for (i = firstEdge; i < hull.m_edges.getSize(); i++)
	{
		hkGeomEdge &edge = hull.m_edges[i];
		edge.m_mirror = remap[edge.m_mirror];
		edge.m_next = remap[edge.m_next];
	}
}
