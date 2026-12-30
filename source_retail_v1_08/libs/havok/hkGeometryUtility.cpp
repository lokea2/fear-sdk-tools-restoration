// @flags /O2 /GL-
// Havok (third-party physics library): hkGeometryUtility: the smallest sphere
// around strided vertices, and the convex hull geometry of them.
#include "hkshape_pc.h"
#include "hkgeomhull.h"
#include "hkReferencedObject.h"

// The smallest enclosing sphere is Welzl's algorithm in the form of
// N. Capens' "Smallest Enclosing Spheres" (flipCode, 2003): spheres through
// one to four boundary points, and a recursion that moves every point outside
// the current sphere to the front.

// @retail 0x100644e0: the sphere with the segment O-A as diameter
static hkSphere hkSphereThrough(const hkVector4 &O, const hkVector4 &A, hkReal radiusEpsilon)
{
	hkVector4 d; d.setSub4(A, O);
	hkVector4 o = d;
	o.mul4(0.5f);
	const hkReal radius = sqrtf(o.lengthSquared3()) + radiusEpsilon;
	hkVector4 center; center.setAdd4(O, o);
	return hkSphere(center, radius);
}

// @retail 0x10064590: the circumsphere of the triangle O, A, B
static hkSphere hkSphereThrough(const hkVector4 &O, const hkVector4 &A, const hkVector4 &B, hkReal radiusEpsilon)
{
	hkVector4 a; a.setSub4(A, O);
	hkVector4 b; b.setSub4(B, O);
	hkVector4 axb; axb.setCross(a, b);
	hkVector4 t0; t0.setCross(axb, a);
	hkVector4 o; o.setMul4(b.dot3(b), t0);
	hkVector4 t1; t1.setCross(b, axb);
	o.addMul4(a.dot3(a), t1);
	hkVector4 center = O;
	o.mul4(0.5f / axb.dot3(axb));
	const hkReal radius = sqrtf(o.lengthSquared3()) + radiusEpsilon;
	center.add4(o);
	return hkSphere(center, radius);
}

// the determinant of the 3x3 matrix with rows (m11 m12 m13), (m21 m22 m23), (m31 m32 m33)
static inline hkReal det3(hkReal m11, hkReal m12, hkReal m13,
                          hkReal m21, hkReal m22, hkReal m23,
                          hkReal m31, hkReal m32, hkReal m33)
{
	return m11 * (m22 * m33 - m32 * m23) -
	       m12 * (m21 * m33 - m31 * m23) +
	       m13 * (m21 * m32 - m31 * m22);
}

// @retail 0x100647a0: the circumsphere of the tetrahedron O, A, B, C
static hkSphere hkSphereThrough(const hkVector4 &O, const hkVector4 &A, const hkVector4 &B, const hkVector4 &C, hkReal radiusEpsilon)
{
	hkVector4 a; a.setSub4(A, O);
	hkVector4 b; b.setSub4(B, O);
	hkVector4 c; c.setSub4(C, O);
	hkVector4 xrs; xrs.setCross(a, b);
	hkVector4 o; o.setMul4(c.lengthSquared3(), xrs);
	xrs.setCross(c, a);
	o.addMul4(b.lengthSquared3(), xrs);
	xrs.setCross(b, c);
	o.addMul4(a.lengthSquared3(), xrs);
	o.mul4(0.5f / det3(a(0), a(1), a(2), b(0), b(1), b(2), c(0), c(1), c(2)));
	hkVector4 center; center.setAdd4(o, O);
	return hkSphere(center, sqrtf(o.lengthSquared3()) + radiusEpsilon);
}

// @retail 0x10064a20: the smallest sphere around `numPoints` points that has
// the `numBoundary` points before them on its surface
hkSphere __cdecl hkMinSphere(hkVector4 *P, int numPoints, int numBoundary, hkReal radiusEpsilon)
{
	hkSphere MB;
	switch (numBoundary)
	{
	case 0:
		MB = hkSphere(hkVector4(0.0f, 0.0f, 0.0f), -1.0f);
		break;
	case 1:
		MB = hkSphere(P[-1], radiusEpsilon);
		break;
	case 2:
		MB = hkSphereThrough(P[-1], P[-2], radiusEpsilon);
		break;
	case 3:
		MB = hkSphereThrough(P[-1], P[-2], P[-3], radiusEpsilon);
		break;
	default:
		MB = hkSphereThrough(P[-1], P[-2], P[-3], P[-4], radiusEpsilon);
		return MB;
	}

	for (int i = 0; i < numPoints; i++)
	{
		hkVector4 d; d.setSub4(P[i], MB.getPosition());
		if (sqrtf(d.lengthSquared3()) > MB.getRadius())
		{
			for (int j = i; j > 0; j--)
			{
				hkVector4 T = P[j];
				P[j] = P[j - 1];
				P[j - 1] = T;
			}
			MB = hkMinSphere(P + 1, i, numBoundary + 1, radiusEpsilon);
		}
	}
	return MB;
}


// @retail 0x10064d80
hkSphere __cdecl hkGeometryUtility::createMinBoundingSphere(const hkStridedVertices &stridedVertsIn, hkReal radiusEpsilon)
{
	int numVertices = stridedVertsIn.m_numVertices;
	hkVector4 *points = (hkVector4 *)hkMemoryInstance->allocate(numVertices * sizeof(hkVector4), 7);
	int stride = stridedVertsIn.m_striding / 4;
	for (int i = 0; i < stridedVertsIn.m_numVertices; i++)
	{
		points[i](0) = stridedVertsIn.m_vertices[i * stride + 0];
		points[i](1) = stridedVertsIn.m_vertices[i * stride + 1];
		points[i](2) = stridedVertsIn.m_vertices[i * stride + 2];
	}
	hkSphere sphere = hkMinSphere(points, stridedVertsIn.m_numVertices, 0, radiusEpsilon);
	hkMemoryInstance->deallocate(points);
	return sphere;
}

// @retail 0x10064e50: aligned hkVector4 input is used as it is; anything
// else is copied into a temporary hkVector4 array first
void __cdecl hkGeometryUtility::buildHull(const hkStridedVertices &stridedVertsIn, hkGeomHull &hullOut, hkGeometry &geometryOut)
{
	if (stridedVertsIn.m_striding == sizeof(hkVector4) && ((int)stridedVertsIn.m_vertices & 15) == 0)
	{
		buildHull((const hkVector4 *)stridedVertsIn.m_vertices, stridedVertsIn.m_numVertices, hullOut, geometryOut);
		return;
	}
	hkArray<hkVector4> points;
	int stride = stridedVertsIn.m_striding / 4;
	for (int i = 0; i < stridedVertsIn.m_numVertices; i++)
	{
		hkVector4 *point = points.expandBy(1);
		(*point)(0) = stridedVertsIn.m_vertices[i * stride + 0];
		(*point)(1) = stridedVertsIn.m_vertices[i * stride + 1];
		(*point)(2) = stridedVertsIn.m_vertices[i * stride + 2];
	}
	buildHull(points.m_data, stridedVertsIn.m_numVertices, hullOut, geometryOut);
}

// @retail 0x10064f70
void __cdecl hkGeometryUtility::createConvexGeometry(const hkStridedVertices &stridedVertsIn, hkGeometry &geometryOut, hkArray<hkVector4> &planeEquationsOut)
{
	hkGeomHull hull;
	buildHull(stridedVertsIn, hull, geometryOut);
	hkGeomConvexHullBuilder::buildGeometry(hull, geometryOut);
	hkGeomConvexHullTolerances tolerances;
	hkGeomConvexHullBuilder::buildPlaneEquations(tolerances, hull, geometryOut, planeEquationsOut);
}
