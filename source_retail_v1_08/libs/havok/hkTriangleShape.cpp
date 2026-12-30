// Havok (PC build): hkTriangleShape, x87 vector math.
#include "hktriangleshape_pc.h"

// @retail 0x1006d640
void hkTriangleShape::getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const
{
	hkReal tol = tolerance + m_radius;

	hkVector4 v0;
	v0.setTransformedPos(localToWorld, m_vertexA);
	hkVector4 v1;
	v1.setTransformedPos(localToWorld, m_vertexB);
	hkVector4 v2;
	v2.setTransformedPos(localToWorld, m_vertexC);

	out.m_min.setMin4(v0, v1);
	out.m_max.setMax4(v0, v1);
	out.m_min.setMin4(out.m_min, v2);
	out.m_max.setMax4(out.m_max, v2);

	hkVector4 tol4;
	tol4.setAll(tol);
	out.m_min.sub4(tol4);
	out.m_max.add4(tol4);
}

// @retail 0x1006d890
const hkSphere *hkTriangleShape::getCollisionSpheres(hkSphere *sphereBuffer) const
{
	hkSphere *s = sphereBuffer;
	s->m_pos = getVertex(0);
	s->setRadius(m_radius);
	s++;
	s->m_pos = getVertex(1);
	s->setRadius(m_radius);
	s++;
	s->m_pos = getVertex(2);
	s->setRadius(m_radius);
	return sphereBuffer;
}

// @retail 0x1006d900
void hkTriangleShape::getSupportingVertex(const hkVector4 &direction, hkCdVertex &supportingVertexOut) const
{
	const hkReal dx = direction(0);
	const hkReal dy = direction(1);
	const hkReal dz = direction(2);
	hkVector4 dots;
	dots(0) = dx * m_vertexA(0) + dy * m_vertexA(1) + dz * m_vertexA(2);
	dots(1) = dx * m_vertexB(0) + dy * m_vertexB(1) + dz * m_vertexB(2);
	dots(2) = dx * m_vertexC(0) + dy * m_vertexC(1) + dz * m_vertexC(2);

	int offset;
	hkReal maxDot;
	if (dots(2) > dots(1))
	{
		offset = 2 * sizeof(hkVector4);
		maxDot = dots(2);
	}
	else
	{
		offset = sizeof(hkVector4);
		maxDot = dots(1);
	}
	if (dots(0) > maxDot)
	{
		offset = 0;
	}

	// the vertex id of a triangle vertex is its byte offset from vertex A
	supportingVertexOut = *(const hkVector4 *)((const char *)&m_vertexA + offset);
	supportingVertexOut.setInt24W(offset);
}

// @retail 0x1006d500
void hkTriangleShape::convertVertexIdsToVertices(const hkVertexId *ids, int numIds, hkCdVertex *verticesOut) const
{
	for (int i = numIds - 1; i >= 0; i--)
	{
		*verticesOut = *(const hkVector4 *)((const char *)&m_vertexA + *ids);
		verticesOut->setInt24W(*ids);
		ids++;
		verticesOut++;
	}
}

// @retail 0x1006b8a0
void hkTriangleShape::getFirstVertex(hkVector4 &v) const
{
	v = m_vertexA;
}

// @retail 0x1006d9d0
hkBool hkTriangleShape::castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &results) const
{
	const hkVector4 &vert0 = getVertex(0);
	const hkVector4 &vert1 = getVertex(1);
	const hkVector4 &vert2 = getVertex(2);

	hkVector4 e0; e0.setSub4(vert1, vert0);
	hkVector4 e1; e1.setSub4(vert2, vert0);
	hkVector4 normal; normal.setCross(e0, e1);

	const hkVector4 &from = input.m_from;
	const hkReal planeDist = vert0.x * normal.x + vert0.y * normal.y + vert0.z * normal.z;
	const hkReal distFrom = normal.x * from.x + normal.y * from.y + normal.z * from.z - planeDist;
	const hkReal distTo = normal.dot3(input.m_to) - planeDist;

	// both end points on the same side of the plane
	if (distFrom * distTo >= 0.0f && (distFrom != 0.0f || distTo == 0.0f))
	{
		return false;
	}

	const hkReal hitFraction = distFrom / (distFrom - distTo);
	if (hitFraction < results.m_hitFraction)
	{
		const hkReal tolerance = (normal(2) * normal(2) + normal(1) * normal(1) + normal(0) * normal(0)) * -0.0001f;

		hkVector4 hitPoint; hitPoint.setInterpolate4(from, input.m_to, hitFraction);
		hkVector4 a; a.setSub4(vert0, hitPoint);
		hkVector4 b; b.setSub4(vert1, hitPoint);

		hkVector4 cross; cross.setCross(a, b);
		if (cross.dot3(normal) >= tolerance)
		{
			hkVector4 c; c.setSub4(vert2, hitPoint);
			cross.setCross(b, c);
			if (cross.dot3(normal) >= tolerance)
			{
				cross.setCross(c, a);
				if (cross.dot3(normal) >= tolerance)
				{
					results.m_hitFraction = hitFraction;
					if (distFrom > 0.0f)
					{
						results.m_normal = normal;
					}
					else
					{
						results.m_normal.setNeg4(normal);
					}
					results.m_normal.normalize3();
					results.m_extraInfo = -1;
					return true;
				}
			}
		}
	}
	return false;
}

// a sphere at each corner, written into the caller's buffer
// @retail 0x1006d480
hkCollisionSpheresInfo hkTriangleShape::getCollisionSpheresInfo() const
{
	return hkCollisionSpheresInfo(3, sizeof(hkSphere), true);
}

// @retail 0x1006d4a0
void hkTriangleShape::getCinfo(hkTriangleShapeCinfo &info) const
{
	hkConvexShape::getCinfo(info);
	info.m_vertexA = m_vertexA;
	info.m_vertexB = m_vertexB;
	info.m_vertexC = m_vertexC;
}
