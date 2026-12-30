// Havok (PC build): hkMeshShape, a collection of triangles over user vertex
// and index arrays, split into subparts. A shape key holds the subpart index
// in its top bits and the triangle index below.
#include <new>
#include "hkMeshShape.h"
#include "hkClass.h"
#include "hkgeomhull.h"
#include "hktriangleshape_pc.h"

// a part given no materials points at the shared zero vector (retail
// 0x1009f420), which reads as material 0

hkReal hkMeshShape::m_triangleDengeneracyTolerance = 1e-9f;

// @retail 0x1006b930
static void addVertexToAabb(const float *vertex, const hkTransform &localToWorld, hkAabb &aabb, const hkVector4 &scaling)
{
	hkVector4 v; v.set(vertex[0] * scaling(0), vertex[1] * scaling(1), vertex[2] * scaling(2));
	hkVector4 transformed; transformed.setTransformedPos(localToWorld, v);
	aabb.m_min.setMin4(aabb.m_min, transformed);
	aabb.m_max.setMax4(aabb.m_max, transformed);
}

// @retail 0x1006ba50
void hkMeshShape::getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const
{
	out.m_min.set(HK_REAL_MAX, HK_REAL_MAX, HK_REAL_MAX);
	out.m_max.set(-HK_REAL_MAX, -HK_REAL_MAX, -HK_REAL_MAX);

	for (int s = 0; s < m_subparts.getSize(); s++)
	{
		const Subpart &part = m_subparts[s];
		for (int i = 0; i < part.m_numTriangles; i++)
		{
			const float *v0, *v1, *v2;
			if (part.m_stridingType == INDICES_INT16)
			{
				const hkUint16 *triIndices = (const hkUint16 *)((const char *)part.m_indexBase + i * part.m_indexStriding);
				v0 = (const float *)((const char *)part.m_vertexBase + triIndices[0] * part.m_vertexStriding);
				v1 = (const float *)((const char *)part.m_vertexBase + triIndices[1] * part.m_vertexStriding);
				v2 = (const float *)((const char *)part.m_vertexBase + triIndices[2] * part.m_vertexStriding);
			}
			else
			{
				const int *triIndices = (const int *)((const char *)part.m_indexBase + i * part.m_indexStriding);
				v0 = (const float *)((const char *)part.m_vertexBase + triIndices[0] * part.m_vertexStriding);
				v1 = (const float *)((const char *)part.m_vertexBase + triIndices[1] * part.m_vertexStriding);
				v2 = (const float *)((const char *)part.m_vertexBase + triIndices[2] * part.m_vertexStriding);
			}
			addVertexToAabb(v0, localToWorld, out, m_scaling);
			addVertexToAabb(v1, localToWorld, out, m_scaling);
			addVertexToAabb(v2, localToWorld, out, m_scaling);
		}
	}

	hkVector4 tol4;
	tol4.setAll(tolerance + m_radius);
	out.m_min.sub4(tol4);
	out.m_max.add4(tol4);
}

// @retail 0x1006c3b0
hkMeshShape::hkMeshShape(int numBitsForSubpartIndex)
{
	m_scaling.setAll(1.0f);
	m_radius = 0.05f;
	m_numBitsForSubpartIndex = numBitsForSubpartIndex;
}

// @retail 0x1006c250
hkMeshShape::hkMeshShape(const hkMeshShapeCinfo &info)
	: hkShapeCollection(info)
{
	m_radius = info.m_radius;
	m_scaling = info.m_scaling;

	const int numSubparts = info.m_numTriangles.getSize();
	m_subparts.setSize(numSubparts);
	for (int i = 0; i < numSubparts; i++)
	{
		Subpart &part = m_subparts[i];
		part.m_vertexBase = info.m_vertexBase[i];
		part.m_vertexStriding = info.m_vertexStriding[i];
		part.m_numVertices = info.m_numVertices[i];
		part.m_indexBase = info.m_indexBase[i];
		part.m_stridingType = static_cast<IndexStridingType>(info.m_stridingType[i]);
		part.m_indexStriding = info.m_indexStriding[i];
		part.m_numTriangles = info.m_numTriangles[i];
		part.m_materialIndexBase = info.m_materialIndexBase[i];
		part.m_materialIndexStriding = info.m_materialIndexStriding[i];
		part.m_materialBase = info.m_materialBase[i];
		part.m_materialStriding = info.m_materialStriding[i];
		part.m_numMaterials = info.m_numMaterials[i];
		if (part.m_materialIndexBase == 0)
		{
			part.m_numMaterials = 1;
			part.m_materialBase = reinterpret_cast<const hkMeshMaterial *>(&hkVector4Zero);
			part.m_materialIndexBase = reinterpret_cast<const hkMeshMaterial *>(&hkVector4Zero);
		}
	}

	m_numBitsForSubpartIndex = info.m_numBitsForSubpartIndex;
}

// @retail 0x1006bf20: the construction info that rebuilds this shape; the
// default material goes back to none
void hkMeshShape::getCinfo(hkMeshShapeCinfo &info) const
{
	hkShape::getCinfo(info);
	info.m_radius = m_radius;
	info.m_scaling = m_scaling;
	info.m_numBitsForSubpartIndex = m_numBitsForSubpartIndex;

	const int numSubparts = m_subparts.getSize();
	info.m_vertexBase.setSize(numSubparts);
	info.m_vertexStriding.setSize(numSubparts);
	info.m_numVertices.setSize(numSubparts);
	info.m_indexBase.setSize(numSubparts);
	info.m_stridingType.setSize(numSubparts);
	info.m_indexStriding.setSize(numSubparts);
	info.m_numTriangles.setSize(numSubparts);
	info.m_materialIndexBase.setSize(numSubparts);
	info.m_materialIndexStriding.setSize(numSubparts);
	info.m_materialBase.setSize(numSubparts);
	info.m_materialStriding.setSize(numSubparts);
	info.m_numMaterials.setSize(numSubparts);
	for (int i = 0; i < numSubparts; i++)
	{
		const Subpart &part = m_subparts[i];
		info.m_vertexBase[i] = part.m_vertexBase;
		info.m_vertexStriding[i] = part.m_vertexStriding;
		info.m_numVertices[i] = part.m_numVertices;
		info.m_indexBase[i] = part.m_indexBase;
		info.m_stridingType[i] = part.m_stridingType;
		info.m_indexStriding[i] = part.m_indexStriding;
		info.m_numTriangles[i] = part.m_numTriangles;
		info.m_materialIndexBase[i] = part.m_materialIndexBase;
		info.m_materialIndexStriding[i] = part.m_materialIndexStriding;
		info.m_materialBase[i] = part.m_materialBase;
		info.m_materialStriding[i] = part.m_materialStriding;
		info.m_numMaterials[i] = part.m_numMaterials;
		if (info.m_materialIndexBase[i] == reinterpret_cast<const hkMeshMaterial *>(&hkVector4Zero))
		{
			info.m_materialIndexBase[i] = 0;
			info.m_materialBase[i] = 0;
		}
	}
}

// @retail 0x1006bec0
void hkMeshShape::addSubpart(const Subpart &part)
{
	Subpart &p = m_subparts.expandOne();
	p = part;
	if (p.m_materialIndexBase == 0)
	{
		p.m_numMaterials = 1;
		p.m_materialBase = reinterpret_cast<const hkMeshMaterial *>(&hkVector4Zero);
		p.m_materialIndexBase = reinterpret_cast<const hkMeshMaterial *>(&hkVector4Zero);
	}
}

// @retail 0x1006b8e0
hkUint32 hkMeshShape::getCollisionFilterInfo(hkShapeKey key) const
{
	const Subpart &part = m_subparts[key >> (32 - m_numBitsForSubpartIndex)];
	const unsigned triangleIndex = key & (~0U >> m_numBitsForSubpartIndex);
	const int materialId = *((const hkUint8 *)part.m_materialIndexBase + triangleIndex * part.m_materialIndexStriding);
	const hkMeshMaterial *material = (const hkMeshMaterial *)((const char *)part.m_materialBase + part.m_materialStriding * materialId);
	return material->m_filterInfo;
}

// @retail 0x1006bd80
const hkShape *hkMeshShape::getChildShape(hkShapeKey key, ShapeBuffer &buffer) const
{
	const unsigned triangleIndex = key & (~0U >> m_numBitsForSubpartIndex);
	const int subPartIndex = key >> (32 - m_numBitsForSubpartIndex);
	const Subpart &part = m_subparts[subPartIndex];

	const float *v0 = 0;
	const float *v1 = 0;
	const float *v2 = 0;
	if (part.m_stridingType == INDICES_INT16)
	{
		const hkUint16 *triIndices = (const hkUint16 *)((const char *)part.m_indexBase + part.m_indexStriding * triangleIndex);
		v0 = (const float *)((const char *)part.m_vertexBase + triIndices[0] * part.m_vertexStriding);
		v1 = (const float *)((const char *)part.m_vertexBase + triIndices[1] * part.m_vertexStriding);
		v2 = (const float *)((const char *)part.m_vertexBase + triIndices[2] * part.m_vertexStriding);
	}
	else
	{
		const hkUint32 *triIndices = (const hkUint32 *)((const char *)part.m_indexBase + part.m_indexStriding * triangleIndex);
		v0 = (const float *)((const char *)part.m_vertexBase + part.m_vertexStriding * triIndices[0]);
		v1 = (const float *)((const char *)part.m_vertexBase + part.m_vertexStriding * triIndices[1]);
		v2 = (const float *)((const char *)part.m_vertexBase + part.m_vertexStriding * triIndices[2]);
	}

	hkVector4 a; a.set(m_scaling(0) * v0[0], m_scaling(1) * v0[1], m_scaling(2) * v0[2]);
	hkVector4 b; b.set(m_scaling(0) * v1[0], m_scaling(1) * v1[1], m_scaling(2) * v1[2]);
	hkVector4 c; c.set(m_scaling(0) * v2[0], m_scaling(1) * v2[1], m_scaling(2) * v2[2]);

	hkTriangleShape *triangle = new (buffer) hkTriangleShape(m_radius);
	triangle->m_vertexA = a;
	triangle->m_vertexB = b;
	triangle->m_vertexC = c;
	return triangle;
}

// @retail 0x1006bc30
hkBool isDegenerate(const hkTriangleShape *triangle)
{
	hkVector4 e0; e0.setSub4(triangle->m_vertexA, triangle->m_vertexB);
	hkVector4 e1; e1.setSub4(triangle->m_vertexA, triangle->m_vertexC);
	hkVector4 normal; normal.setCross(e0, e1);
	if (normal.lengthSquared3() < hkMeshShape::m_triangleDengeneracyTolerance)
	{
		return true;
	}
	return false;
}

// @retail 0x1006bcd0
hkShapeKey hkMeshShape::getNextKey(hkShapeKey oldKey) const
{
	ShapeBuffer buffer;
	for (;;)
	{
		oldKey++;
		int subPart = oldKey >> (32 - m_numBitsForSubpartIndex);
		if ((int)(oldKey & (~0U >> m_numBitsForSubpartIndex)) >= m_subparts[subPart].m_numTriangles)
		{
			subPart++;
			oldKey = subPart << (32 - m_numBitsForSubpartIndex);
		}
		if ((oldKey >> (32 - m_numBitsForSubpartIndex)) >= (unsigned)m_subparts.getSize())
		{
			return HK_INVALID_SHAPE_KEY;
		}
		const hkTriangleShape *triangle = (const hkTriangleShape *)getChildShape(oldKey, buffer);
		if (!isDegenerate(triangle))
		{
			return oldKey;
		}
	}
}
