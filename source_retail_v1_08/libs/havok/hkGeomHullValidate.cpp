// @flags /O2 /GL-
// Havok (third-party physics library): the check of a finished hull against
// the points it was built from.
#include "hkgeomhull.h"

// @retail 0x1006b460: both the hull's geometry and a copy of the input points
// are moved into the unit box for the checks and back afterwards
hkBool hkGeomConvexHullTester::isValidHull(const hkGeomConvexHullTolerances &tolerances, const hkVector4 *vertices, int numVertices, hkGeomHull &hull, hkGeometry &geometry)
{
	hkBool isPlanar = false;
	hkArray<hkGeomConvexHullBuilder::PlaneAndPoints> faces;
	hkArray<hkVector4> planeEquations;
	hkReal tolerance = tolerances.m_coplanar_tolerance;
	hkArray<hkVector4> points;
	for (int i = 0; i < numVertices; i++)
	{
		points.pushBack(vertices[i]);
	}

	hkVector4 geometryOffset;
	hkVector4 geometryScale;
	hkGeomConvexHullBuilder::convertToUnitCube(geometry.m_vertices, geometryScale, geometryOffset);
	hkVector4 pointsOffset;
	hkVector4 pointsScale;
	hkGeomConvexHullBuilder::convertToUnitCube(points, pointsScale, pointsOffset);

	hkGeomConvexHullBuilder::buildPlaneEquations(tolerances, hull, geometry, planeEquations, faces, isPlanar);
	hkBool valid;
	if (isPlanar)
	{
		valid = isValidPlanarHull(points, hull, geometry, planeEquations, faces, tolerance);
	}
	else
	{
		valid = isValidNonPlanarHull(points, hull, geometry, planeEquations, faces, tolerance);
	}

	hkGeomConvexHullBuilder::convertFromUnitCube(geometry.m_vertices, geometryScale, geometryOffset);
	hkGeomConvexHullBuilder::convertFromUnitCube(points, pointsScale, pointsOffset);
	return valid;
}

// @retail 0x1006ad50: check which edges two sorted triangles share
hkBool hkGeomConvexHullTester::findSameEdges(const hkGeomConvexHullBuilder::PlaneAndPoints *a, const hkGeomConvexHullBuilder::PlaneAndPoints *b, hkBool *edge01, hkBool *edge02, hkBool *edge12)
{
	int a0 = a->m_v0->m_vertex;
	int a1 = a->m_v1->m_vertex;
	int a2 = a->m_v2->m_vertex;
	int b0 = b->m_v0->m_vertex;
	int b1 = b->m_v1->m_vertex;
	int b2 = b->m_v2->m_vertex;
	bool ok = true;
	if (a0 == b0)
	{
		if (a1 == b1 || a1 == b2)
		{
			if (*edge01)
			{
				ok = false;
			}
			*edge01 = true;
		}
		if (a2 == b1 || a2 == b2)
		{
			if (*edge02)
			{
				ok = false;
			}
			*edge02 = true;
		}
	}
	if (a0 == b1)
	{
		if (a1 == b2)
		{
			if (*edge01)
			{
				ok = false;
			}
			*edge01 = true;
		}
		if (a2 == b2)
		{
			if (*edge02)
			{
				ok = false;
			}
			*edge02 = true;
		}
	}
	if ((a1 == b0 && (a2 == b1 || a2 == b2)) || (a1 == b1 && a2 == b2))
	{
		if (*edge12)
		{
			ok = false;
		}
		*edge12 = true;
	}
	return ok;
}

// @retail 0x1006ae20: every input point and every hull vertex must lie below
// every plane, within the tolerance
hkBool hkGeomConvexHullTester::checkPlaneEquations(const hkArray<hkVector4> &points, hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkReal tolerance)
{
	hkBool inside = true;
	for (int i = 0; i < planeEquations.getSize(); i++)
	{
		int j;
		for (j = 0; j < points.getSize(); j++)
		{
			inside = inside && (planeEquations[i].x * points[j].x)
			                 + (planeEquations[i].y * points[j].y)
			                 + (planeEquations[i].z * points[j].z)
			                 + planeEquations[i].w < tolerance;
		}
		for (j = 0; j < geometry.m_vertices.getSize(); j++)
		{
			inside = inside && planeEquations[i].dot4xyz1(geometry.m_vertices[j]) < tolerance;
		}
	}
	return inside;
}

// @retail 0x1006b0f0: every point must lie inside the planes, and every edge of
// every face must be shared with another face
hkBool hkGeomConvexHullTester::isValidPlanarHull(const hkArray<hkVector4> &points, hkGeomHull &hull, hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkArray<hkGeomConvexHullBuilder::PlaneAndPoints> &faces, hkReal tolerance)
{
	hkBool valid = true;
	valid = valid && checkPlaneEquations(points, geometry, planeEquations, tolerance);
	for (int i = 0; i < faces.getSize(); i++)
	{
		hkBool edge01 = false;
		hkBool edge02 = false;
		hkBool edge12 = false;
		for (int j = 0; j < faces.getSize(); j++)
		{
			if (j != i)
			{
				findSameEdges(&faces[i], &faces[j], &edge01, &edge02, &edge12);
			}
		}
		valid = valid && edge01 && edge02 && edge12;
	}
	return valid;
}

// @retail 0x1006b1f0: as above for a hull that is not planar: no face may be
// degenerate or a copy of another, every edge must be shared, and the hull must
// satisfy Euler's formula (V - E + F = 2)
hkBool hkGeomConvexHullTester::isValidNonPlanarHull(const hkArray<hkVector4> &points, hkGeomHull &hull, hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkArray<hkGeomConvexHullBuilder::PlaneAndPoints> &faces, hkReal tolerance)
{
	hkBool valid = true;
	valid = valid && checkPlaneEquations(points, geometry, planeEquations, tolerance);
	for (int i = 0; i < faces.getSize(); i++)
	{
		valid = valid && faces[i].m_v0->m_vertex != faces[i].m_v1->m_vertex && faces[i].m_v1->m_vertex != faces[i].m_v2->m_vertex;
		hkBool edge01 = false;
		hkBool edge02 = false;
		hkBool edge12 = false;
		for (int j = 0; j < faces.getSize(); j++)
		{
			if (j != i)
			{
				valid = valid && !(faces[i].m_v0->m_vertex == faces[j].m_v0->m_vertex
				                && faces[i].m_v1->m_vertex == faces[j].m_v1->m_vertex
				                && faces[i].m_v2->m_vertex == faces[j].m_v2->m_vertex
				                && faces[i].m_planeEquation.equals4(faces[j].m_planeEquation, 0.001f));
				valid = valid && findSameEdges(&faces[i], &faces[j], &edge01, &edge02, &edge12);
			}
		}
		valid = valid && edge01 && edge02 && edge12;
	}
	const int numEdges = hull.m_edges.getSize() / 2;
	const int numFaces = faces.getSize();
	const int numVertices = geometry.m_vertices.getSize();
	if (numVertices > 2)
	{
		valid = valid && numVertices + numFaces - numEdges - 2 == 0;
	}
	return valid;
}
