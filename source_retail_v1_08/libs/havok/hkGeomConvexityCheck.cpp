// @flags /O2 /GL-
// Havok (third-party physics library): the plane equations of a hull, and
// whether it is planar (flat, with every triangle facing an opposite one).
#include "hkgeomhull.h"
#include "hksort.h"

// @retail 0x10065060: whether the edge pair p11/p12 of one face lies on the
// edge pair p21/p22 of another face
hkBool hkGeomConvexHullBuilder::PlaneAndPoints::findPair(const hkGeomEdge *edgeBase, const hkGeomEdge *p11, const hkGeomEdge *p21, const hkGeomEdge *p12, const hkGeomEdge *p22, const PlaneAndPoints &p1, const PlaneAndPoints &p2)
{
	const hkBool firstPairOk = p11 != p21 && p11->m_vertex == p21->m_vertex
		&& p11->getMirror(edgeBase)->m_vertex != p21->getMirror(edgeBase)->m_vertex;
	const hkBool secondPairOk = p12 != p22 && p12->m_vertex == p22->m_vertex
		&& p12->getMirror(edgeBase)->m_vertex != p22->getMirror(edgeBase)->m_vertex;
	hkBool isOk = firstPairOk && secondPairOk;
	if (isOk)
	{
		// Check the two edges in the same direction, then in reverse.
		// A failed test skips the next comparison and resets the flag.
		hkBool p22ok = true;
		p22ok = (p22ok && p11 != p22 && p11->m_vertex == p22->m_vertex)
			? p11->getMirror(edgeBase)->m_vertex != p22->getMirror(edgeBase)->m_vertex : true;
		p22ok = (p22ok && p12 != p22 && p12->m_vertex == p22->m_vertex)
			? p12->getMirror(edgeBase)->m_vertex != p22->getMirror(edgeBase)->m_vertex : true;
		p22ok = (p22ok && p11->getMirror(edgeBase)->m_vertex == p22->m_vertex
			&& p22->getMirror(edgeBase)->m_vertex == p11->m_vertex)
			? p11->getMirror(edgeBase) == p22 : true;
		p22ok = (p22ok && p12->getMirror(edgeBase)->m_vertex == p22->m_vertex
			&& p22->getMirror(edgeBase)->m_vertex == p12->m_vertex)
			? p12->getMirror(edgeBase) == p22 : true;

		hkBool p21ok = true;
		p21ok = (p21ok && p11 != p21 && p11->m_vertex == p21->m_vertex)
			? p11->getMirror(edgeBase)->m_vertex != p21->getMirror(edgeBase)->m_vertex : true;
		p21ok = (p21ok && p12 != p21 && p12->m_vertex == p21->m_vertex)
			? p12->getMirror(edgeBase)->m_vertex != p21->getMirror(edgeBase)->m_vertex : true;
		p21ok = (p21ok && p11->getMirror(edgeBase)->m_vertex == p21->m_vertex
			&& p21->getMirror(edgeBase)->m_vertex == p11->m_vertex)
			? p11->getMirror(edgeBase) == p21 : true;
		p21ok = (p21ok && p12->getMirror(edgeBase)->m_vertex == p21->m_vertex
			&& p21->getMirror(edgeBase)->m_vertex == p12->m_vertex)
			? p12->getMirror(edgeBase) == p21 : true;

		isOk = p22ok && p21ok;
	}
	return isOk;
}

// @retail 0x10066a40: the plane through the edge that contains normal,
// turned away from the opposite vertex; dropped when the edge is parallel
// to normal
void hkGeomConvexHullBuilder::createBevelPlane(const hkVector4 &normal, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, const hkVector4 &opposite, hkArray<hkVector4> &planes)
{
	hkVector4 &plane = *planes.expandBy(1);
	hkVector4 edge;
	edge.setSub4(edgeStart, edgeEnd);
	plane.setCross(normal, edge);
	hkVector4 toOpposite;
	toOpposite.setSub4(opposite, edgeEnd);
	const hkReal awayValue = plane.dot3fpu(toOpposite);
	if (awayValue > 1e-6f)
	{
		plane.setNeg4(plane);
	}
	if (plane.dot3fpu(plane) > 1e-4f)
	{
		plane.normalize3();
		plane(3) = -(plane.z * edgeStart.z + (plane.x * edgeStart.x + plane.y * edgeStart.y));
	}
	else
	{
		planes.setSize(planes.getSize() - 1);
	}
}

// the order the planes are sorted in before they are welded: by x, then y,
// then z (the linker folds it with the vertex order of the hull builder)
static hkBool __cdecl lessPlane(const hkVector4 &a, const hkVector4 &b)
{
	if (a(0) < b(0))
	{
		return true;
	}
	else if (a(0) == b(0) && a(1) < b(1))
	{
		return true;
	}
	else if (a(0) == b(0) && a(1) == b(1) && a(2) < b(2))
	{
		return true;
	}
	else
	{
		return false;
	}
}

// @retail 0x10067a90: a plane for every triangle of the hull; for a pair of
// faces that are flat against each other and share edges, an extra plane
// through the shared edge. isPlanar is set when such planes were needed or
// none was found
hkBool hkGeomConvexHullBuilder::buildPlaneEquations(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkArray<PlaneAndPoints> &faces, hkBool &isPlanar)
{
	const hkGeomEdge *edges = hull.m_edges.begin();
	const hkVector4 *vertices = hull.m_vertexBase;
	for (int i = 0; i < hull.m_edges.getSize(); i++)
	{
		const hkGeomEdge edge = hull.m_edges[i];
		const int next = edge.m_next;
		const int last = edge.getNext(edges)->m_next;
		if (i < next && i < last)
		{
			hkVector4 &plane = *planeEquations.expandBy(1);
			hkVector4 p0 = hull.m_vertexBase[edge.m_vertex];
			hkVector4 p1 = hull.m_vertexBase[edges[next].m_vertex];
			hkVector4 p2 = hull.m_vertexBase[edges[last].m_vertex];
			hkVector4 e0;
			e0.setSub4(p0, p1);
			e0.normalize3();
			hkVector4 e1;
			for (int j = 0; j < 4; ++j)
				e1(j) = p2(j) - p1(j);
			e1.normalize3();
			plane.setCross(e0, e1);
			if (plane.lengthSquared3() < tolerances.m_degenerate_tolerance)
			{
				planeEquations.setSize(planeEquations.getSize() - 1);
			}
			else
			{
				const hkReal lenSq = plane.lengthSquared3();
				plane.mul4(lenSq ? 1.0f / sqrtf(lenSq) : 0.0f);
				plane(3) = -plane.dot3(p0);
				PlaneAndPoints &face = *faces.expandBy(1);
				face.m_planeEquation = plane;
				face.m_v0 = &hull.m_edges[i];
				face.m_v1 = &edges[next];
				face.m_v2 = &edges[last];
				face.sort();
			}
		}
	}

	isPlanar = planeEquations.getSize() == 0;
	for (int i = 0; i < faces.getSize(); i++)
	{
		for (int j = i + 1; j < faces.getSize(); j++)
		{
			PlaneAndPoints a = faces[i];
			PlaneAndPoints b = faces[j];
			hkVector4 sum;
			sum.setAdd4(b.m_planeEquation, a.m_planeEquation);
			const hkReal tolerance = tolerances.m_oppositeNormal_tolerance;
			if (sum.lengthSquared3() < tolerance * tolerance)
			{
				hkVector4 &normal = a.m_planeEquation;
				normal(0) = -b.m_planeEquation(0);
				normal(1) = -b.m_planeEquation(1);
				normal(2) = -b.m_planeEquation(2);
				const hkGeomEdge *a0 = a.m_v0;
				const hkGeomEdge *a1 = a.m_v1;
				const hkGeomEdge *a2 = a.m_v2;
				const hkGeomEdge *b0 = b.m_v0;
				const hkGeomEdge *b1 = b.m_v1;
				const hkGeomEdge *b2 = b.m_v2;
				if (PlaneAndPoints::findPair(edges, a0, b0, a1, b1, a, b) || PlaneAndPoints::findPair(edges, a0, b0, a1, b2, a, b))
				{
					isPlanar = true;
					createBevelPlane(normal, vertices[a0->m_vertex], vertices[a1->m_vertex], vertices[a2->m_vertex], planeEquations);
				}
				if (PlaneAndPoints::findPair(edges, a0, b0, a2, b1, a, b) || PlaneAndPoints::findPair(edges, a0, b0, a2, b2, a, b))
				{
					isPlanar = true;
					createBevelPlane(normal, vertices[a0->m_vertex], vertices[a2->m_vertex], vertices[a1->m_vertex], planeEquations);
				}
				if (PlaneAndPoints::findPair(edges, a1, b0, a2, b1, a, b) || PlaneAndPoints::findPair(edges, a1, b0, a2, b2, a, b) || PlaneAndPoints::findPair(edges, a1, b1, a2, b2, a, b))
				{
					isPlanar = true;
					createBevelPlane(normal, vertices[a1->m_vertex], vertices[a2->m_vertex], vertices[a0->m_vertex], planeEquations);
				}
			}
		}
	}

	if (planeEquations.getSize() > 1)
	{
		hkAlgorithm::quickSort(planeEquations.m_data, planeEquations.getSize(), lessPlane);
	}
	{
		int numPlanes;
		hkGeomConvexHullBuilder::weldXsortedVertices(tolerances.m_coplanar_plane_tolerance, planeEquations, numPlanes);
	}
	return true;
}

// @retail 0x100684d0
hkBool hkGeomConvexHullBuilder::buildPlaneEquations(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkGeometry &geometry, hkArray<hkVector4> &planeEquations)
{
	hkArray<PlaneAndPoints> faces;
	hkBool isPlanar;
	buildPlaneEquations(tolerances, hull, geometry, planeEquations, faces, isPlanar);
	return isPlanar;
}
