// @flags /O2 /GL-
// Havok (third-party physics library): turns the half-edges of a convex hull
// into its triangles, each found once from its lowest edge.
#include "hkgeomhull.h"

// @retail 0x10068410
void hkGeomConvexHullBuilder::buildGeometry(const hkGeomHull &hull, hkGeometry &geometry)
{
	const hkGeomEdge *edges = hull.m_edges.m_data;
	for (int i = 0; i < hull.m_edges.m_size; i++)
	{
		hkGeomEdge edge = hull.m_edges[i];
		int second = edge.m_next;
		if (i < second)
		{
			int third = edges[second].m_next;
			if (i < third)
			{
				int a = edge.m_vertex;
				int c = edges[second].m_vertex;
				int b = edges[third].m_vertex;
				hkGeometry::Triangle *triangle = geometry.m_triangles.expandBy(1);
				triangle->m_a = a;
				triangle->m_b = b;
				triangle->m_c = c;
			}
		}
	}
}
