// @flags /O2 /GL-
// Havok (third-party physics library): building a convex hull from aligned
// vertices, retried with looser tolerances until it checks out, and starting
// a hull from a single vertex or from one edge (two twin half-edges).
#include "hkgeomhull.h"
#include "hksort.h"

// @retail 0x10065280: the vertex order of the hull builder, by x, then y, then z
static hkBool __cdecl lessHullVertex(const hkVector4 &a, const hkVector4 &b)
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

// @retail 0x1006a4c0: the vertices are copied into the geometry, normalised,
// sorted and welded; the hull is merged and checked until a pass is valid or
// two passes in a row fail
void hkGeomConvexHullBuilder::buildConvexHull(const hkGeomConvexHullTolerances &tolerances, const hkVector4 *vertices, int numVertices, hkGeomHull &hullOut, hkGeometry &geometryOut)
{
	hkArray<hkVector4> &points = geometryOut.m_vertices;
	points.m_size = 0;
	for (int i = 0; i < numVertices; i++)
	{
		points.pushBack(vertices[i]);
	}
	hkVector4 offset;
	hkVector4 scale;
	convertToUnitCube(points, scale, offset);
	hkAlgorithm::quickSort(points.m_data, points.getSize(), lessHullVertex);
	{
		int numWelded;
		weldXsortedVertices(tolerances.m_weld_tolerance, points, numWelded);
	}
	hkBool valid = true;
	hkBool failedBefore = false;
	while (!(failedBefore && !valid))
	{
		failedBefore = !valid;
		for (int j = 0; j < points.getSize(); j++)
		{
			points[j](3) = 0.0f;
		}
		hullOut.m_edges.m_size = 0;
		buildConvexSubHull(tolerances, points, 0, points.getSize() - 1, hullOut);
		removeUnusedVertices(hullOut, points);
		removeFlaggedVertices(points);
		postFilterVertices(hullOut, 0, points.getSize() - 1, tolerances, valid);
		removeFlaggedVertices(points);
	}
	convertFromUnitCube(points, scale, offset);
}

// @retail 0x1006a620
void __cdecl hkGeometryUtility::buildHull(const hkVector4 *vertices, int numVertices, hkGeomHull &hullOut, hkGeometry &geometryOut)
{
	hkGeomConvexHullTolerances tolerances;
	tolerances.m_postFilter = false;
	tolerances.m_degenerate_tolerance = 4e-6f;
	hkGeomConvexHullBuilder::buildConvexHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	hkBool valid = hkGeomConvexHullTester::isValidHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	if (valid)
	{
		return;
	}
	tolerances.m_postFilter = true;
	hkGeomConvexHullBuilder::buildConvexHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	valid = hkGeomConvexHullTester::isValidHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	if (valid)
	{
		return;
	}
	tolerances.m_degenerate_tolerance = 2e-7f;
	hkGeomConvexHullBuilder::buildConvexHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	valid = hkGeomConvexHullTester::isValidHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	if (valid)
	{
		return;
	}
	tolerances.m__tol3 = 1e-6f;
	hkGeomConvexHullBuilder::buildConvexHull(tolerances, vertices, numVertices, hullOut, geometryOut);
	hkGeomConvexHullTester::isValidHull(tolerances, vertices, numVertices, hullOut, geometryOut);
}

// @retail 0x1006a770
void hkGeomHull::initializeWithVertex(int vertex)
{
	m_edges.m_size = 0;
	m_edges.pushBack(hkGeomEdge(vertex, 0, 0));
}

// @retail 0x1006a7d0
void hkGeomHull::initializeWithEdge(int a, int b)
{
	m_edges.m_size = 0;
	hkGeomEdge first(a, 1, 1);
	hkGeomEdge second(b, 0, 0);
	m_edges.pushBack(first);
	m_edges.pushBack(second);
}

// @retail 0x1006a880: three vertices on one line give an edge between the two
// farthest apart, otherwise the two faces of the triangle
void hkGeomHull::initializeWithTriangle(int a, int b, int c)
{
	m_edges.m_size = 0;
	hkVector4 ab = m_vertexBase[b];
	ab.sub4(m_vertexBase[a]);
	const hkReal lenAB = ab.lengthSquared4();
	hkVector4 bc = m_vertexBase[c];
	bc.sub4(m_vertexBase[b]);
	const hkReal lenBC = bc.lengthSquared4();
	hkVector4 ca = m_vertexBase[a];
	ca.sub4(m_vertexBase[c]);
	const hkReal lenCA = ca.lengthSquared4();
	ab.setMul4(ab.lengthInverse3(), ab);
	bc.setMul4(bc.lengthInverse3(), bc);
	bc.sub4(ab);
	if (bc.lengthSquared3() < 1e-6f)
	{
		const hkReal longest = hkMath::max2(lenAB, hkMath::max2(lenBC, lenCA));
		if (lenAB == longest)
		{
			initializeWithEdge(a, b);
		}
		else if (lenBC == longest)
		{
			initializeWithEdge(b, c);
		}
		else if (lenCA == longest)
		{
			initializeWithEdge(c, a);
		}
	}
	else
	{
		hkGeomEdge e0(a, 1, 2);
		hkGeomEdge e1(b, 0, 5);
		hkGeomEdge e2(b, 3, 4);
		hkGeomEdge e3(c, 2, 1);
		hkGeomEdge e4(c, 5, 0);
		hkGeomEdge e5(a, 4, 3);
		m_edges.pushBack(e0);
		m_edges.pushBack(e1);
		m_edges.pushBack(e2);
		m_edges.pushBack(e3);
		m_edges.pushBack(e4);
		m_edges.pushBack(e5);
	}
}

// @retail 0x1006ad00
hkGeomHull::hkGeomHull() : m_vertexBase(0)
{
	m_edges.setSize(0);
}
