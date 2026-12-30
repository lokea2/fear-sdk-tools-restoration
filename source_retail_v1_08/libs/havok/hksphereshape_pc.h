/* HKSPHERESHAPE_PC.H (WorldPacker Havok, PC build): a sphere around the origin. */

#ifndef HKSPHERESHAPE_PC_H
#define HKSPHERESHAPE_PC_H

#include "hkshape_pc.h"
#include "hkReferencedObject.h"

class hkSphereShape : public hkConvexShape
{
public:
	hkSphereShape(const hkConvexShapeCinfo &info);

	HK_DECLARE_CLASS_ALLOCATOR(0x22)

	void getCinfo(hkConvexShapeCinfo &info) const;

	virtual void *getClass();
	virtual int getType() const { return 4; }
	virtual void getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const;
	virtual hkCollisionSpheresInfo getCollisionSpheresInfo() const;
	virtual const hkSphere *getCollisionSpheres(hkSphere *sphereBuffer) const;
	virtual void getSupportingVertex(const hkVector4 &direction, hkCdVertex &supportingVertexOut) const;
	virtual void convertVertexIdsToVertices(const hkVertexId *ids, int numIds, hkCdVertex *verticesOut) const;
	virtual void getFirstVertex(hkVector4 &v) const;
	virtual hkBool castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &results) const;
};

#endif
