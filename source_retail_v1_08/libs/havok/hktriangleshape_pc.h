/* HKTRIANGLESHAPE_PC.H (WorldPacker Havok, PC build): a single triangle. */

#ifndef HKTRIANGLESHAPE_PC_H
#define HKTRIANGLESHAPE_PC_H

#include <new>
#include "hkshape_pc.h"
#include "hkReferencedObject.h"

struct hkTriangleShapeCinfo : public hkConvexShapeCinfo
{
	hkVector4 m_vertexA;
	hkVector4 m_vertexB;
	hkVector4 m_vertexC;

	hkTriangleShapeCinfo()
	{
		m_vertexA.setZero4();
		m_vertexB.setZero4();
		m_vertexC.setZero4();
	}
};

class hkTriangleShape : public hkConvexShape
{
public:
	hkVector4 m_vertexA;
	hkVector4 m_vertexB;
	hkVector4 m_vertexC;

	virtual void *getClass();
	virtual int getType() const { return 5; }
	virtual void getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const;
	virtual hkBool castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &results) const;
	virtual hkCollisionSpheresInfo getCollisionSpheresInfo() const;
	virtual const hkSphere *getCollisionSpheres(hkSphere *sphereBuffer) const;
	virtual void getSupportingVertex(const hkVector4 &direction, hkCdVertex &supportingVertexOut) const;
	virtual void convertVertexIdsToVertices(const hkVertexId *ids, int numIds, hkCdVertex *verticesOut) const;
	virtual void getFirstVertex(hkVector4 &v) const;

	hkTriangleShape(hkReal radius) : hkConvexShape(radius) {}
	HK_FORCE_INLINE hkTriangleShape(const hkTriangleShapeCinfo &info) : hkConvexShape(info)
	{
		m_vertexA = info.m_vertexA;
		m_vertexB = info.m_vertexB;
		m_vertexC = info.m_vertexC;
	}

	HK_DECLARE_CLASS_ALLOCATOR(0x22)
	static void *operator new(unsigned int, void *p) { return p; }
	static void operator delete(void *, void *) {}

	void getCinfo(hkTriangleShapeCinfo &info) const;

	inline const hkVector4 &getVertex(int i) const { return (&m_vertexA)[i]; }
};

#endif
