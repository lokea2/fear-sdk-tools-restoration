/* HKSHAPE_PC.H (WorldPacker Havok, PC build): the collision shape base classes.
 * Layout from the DLL: vtable, the hkReferencedObject words (hkSerializable), m_userData at +8, a convex radius at +0xc.
 * Virtual slots from the shape vtables (hkSphereShape 0x10091590, hkTriangleShape 0x10091520 + 8 bytes):
 * 0-4 hkSerializable, 5 unknown, 6 getAabb, 7 getMaximumProjection, 8 castRay, 9 castRay with collector, 10 type
 * descriptor, 11 getCollisionSpheres, 12 getSupportingVertex, 13 convertVertexIdsToVertices, 14 getFirstVertex.
 * Names of slots 5 and 8-10 are not known yet. */
#ifndef HKSHAPE_PC_H
#define HKSHAPE_PC_H

#include "hkmath_fpu.h"
#include "hkSerializable.h"

typedef unsigned short hkVertexId;

class hkCdVertex : public hkVector4
{
public:
	inline void operator=(const hkVector4 &v) { hkVector4::operator=(v); }
	int getId() const { return getInt24W(); }
};

class hkSphere
{
public:
	hkVector4 m_pos;

	inline hkSphere() {}
	inline hkSphere(const hkVector4 &pt, hkReal radius) { m_pos = pt; m_pos(3) = radius; }
	inline hkReal getRadius() const { return m_pos(3); }
	inline void setRadius(hkReal newRadius) { m_pos(3) = newRadius; }
	inline const hkVector4 &getPosition() const { return m_pos; }
	inline void setPosition(const hkVector4 &newPos) { m_pos.setXYZ(newPos); }
};

typedef hkUint32 hkShapeKey;
#define HK_INVALID_SHAPE_KEY 0xffffffff

/* Havok 2 keeps the transform 0x20 bytes into the motion state a hkCdBody points at. */
class hkMotionState
{
public:
	hkVector4 m_unknown0[2];
	hkTransform m_transform;
};

class hkCdBody
{
public:
	const void *m_shape;
	hkShapeKey m_shapeKey;
	const hkMotionState *m_motion;
	const hkCdBody *m_parent;

	HK_FORCE_INLINE const hkTransform &getTransform() const { return m_motion->m_transform; }
	HK_FORCE_INLINE hkShapeKey getShapeKey() const { return m_shapeKey; }
};

class hkRayShapeCollectionFilter;

struct hkShapeRayCastInput
{
	hkVector4 m_from;
	hkVector4 m_to;
	hkUint32 m_filterInfo;
	const hkRayShapeCollectionFilter *m_rayShapeCollectionFilter;
};

struct hkShapeRayCastOutput
{
	hkVector4 m_normal;
	int m_extraInfo;
	hkReal m_hitFraction;
};

class hkRayHitCollector
{
public:
	virtual void addRayHit(const hkCdBody &cdBody, const hkShapeRayCastOutput &hitInfo) = 0;

	hkReal m_earlyOutHitFraction;
};

// construction info common to all shapes (user data 0)
struct hkShapeCinfo
{
	void *m_userData;

	hkShapeCinfo();
};

// construction info of sphere-rep shapes: nothing of its own (0x1006d330)
struct hkSphereRepShapeCinfo : public hkShapeCinfo
{
	hkSphereRepShapeCinfo();
};

// construction info of shape collections: nothing of its own
struct hkShapeCollectionCinfo : public hkShapeCinfo
{
	hkShapeCollectionCinfo();
};

// construction info of convex shapes: the radius defaults to 0.05 (0x1006d450)
struct hkConvexShapeCinfo : public hkSphereRepShapeCinfo
{
	hkReal m_radius;

	hkConvexShapeCinfo();
};

// the reflection of the shapes (hkShapeCinfo.cpp, hkConvexShapeCinfo.cpp and
// the shapes' class files)
class hkClass;
extern hkClass hkShapeClass;
extern hkClass hkShapeCollectionClass;
extern hkClass hkSphereRepShapeClass;
extern hkClass hkConvexShapeClass;
extern hkClass hkTriangleShapeClass;
extern hkClass hkMeshShapeClass;
extern hkClass hkSphereShapeClass;

class hkShape : public hkSerializable
{
public:
	void *m_userData;

	hkShape() : hkSerializable(1), m_userData(0) {}
	hkShape(const hkShapeCinfo &info) : hkSerializable(1), m_userData(info.m_userData) {}

	/* shapes give their blocks back with the shape memory class */
	static HK_FORCE_INLINE void __cdecl operator delete(void *block)
	{
		hkMemoryInstance->deallocateChunk(block, ((hkShape *)block)->m_memSizeAndFlags, 0x22);
	}

	void getCinfo(hkShapeCinfo &info) const;
	void setCinfo(const hkShapeCinfo &info);

	virtual void *getClass();
	virtual int getType() const = 0;
	virtual void getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const = 0;
	virtual hkReal getMaximumProjection(const hkVector4 &direction) const;
	virtual hkBool castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &output) const = 0;
	virtual void castRayWithCollector(const hkShapeRayCastInput &input, const hkCdBody &cdBody, hkRayHitCollector &collector) const = 0;
};

// how many collision spheres a sphere-rep shape gives, whether it writes them
// into the caller's buffer, and the size of one
struct hkCollisionSpheresInfo
{
	int m_numSpheres;
	hkBool m_useBuffer;
	int m_sphereSize;

	hkCollisionSpheresInfo(int numSpheres, int sphereSize, hkBool useBuffer)
	{
		m_numSpheres = numSpheres;
		m_sphereSize = sphereSize;
		m_useBuffer = useBuffer;
	}
};

class hkSphereRepShape : public hkShape
{
public:
	hkSphereRepShape() {}
	hkSphereRepShape(const hkShapeCinfo &info) : hkShape(info) {}

	virtual hkCollisionSpheresInfo getCollisionSpheresInfo() const = 0;
	virtual const hkSphere *getCollisionSpheres(hkSphere *sphereBuffer) const = 0;
};

class hkConvexShape : public hkSphereRepShape
{
public:
	hkReal m_radius;

	hkConvexShape() {}
	hkConvexShape(hkReal radius) : m_radius(radius) {}
	hkConvexShape(const hkConvexShapeCinfo &info) : hkSphereRepShape(info), m_radius(info.m_radius) {}

	void getCinfo(hkConvexShapeCinfo &info) const;

	virtual void *getClass();
	// retail 0x100796b0, folded with an identical game function
	virtual int getType() const { return 1; }
	virtual hkReal getMaximumProjection(const hkVector4 &direction) const;
	virtual void castRayWithCollector(const hkShapeRayCastInput &input, const hkCdBody &cdBody, hkRayHitCollector &collector) const;
	virtual void getSupportingVertex(const hkVector4 &direction, hkCdVertex &supportingVertexOut) const = 0;
	virtual void convertVertexIdsToVertices(const hkVertexId *ids, int numIds, hkCdVertex *verticesOut) const = 0;
	virtual void getFirstVertex(hkVector4 &v) const = 0;
};

class hkShapeCollection : public hkShape
{
public:
	enum { HK_SHAPE_BUFFER_SIZE = 256 };
	typedef HK_ALIGN16(char ShapeBuffer[HK_SHAPE_BUFFER_SIZE]);

	hkShapeCollection() {}
	hkShapeCollection(const hkShapeCinfo &info) : hkShape(info) {}

	virtual int getNumChildShapes() const;
	virtual hkShapeKey getFirstKey() const = 0;
	virtual hkShapeKey getNextKey(hkShapeKey oldKey) const = 0;
	virtual const hkShape *getChildShape(hkShapeKey key, ShapeBuffer &buffer) const = 0;
	virtual hkUint32 getCollisionFilterInfo(hkShapeKey key) const = 0;

	virtual hkReal getMaximumProjection(const hkVector4 &direction) const;
	virtual hkBool castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &output) const;
	virtual void castRayWithCollector(const hkShapeRayCastInput &input, const hkCdBody &cdBody, hkRayHitCollector &collector) const;
};

// decides which children of a collection a ray is cast against
class hkRayShapeCollectionFilter
{
public:
	virtual hkBool isCollisionEnabled(const hkShapeRayCastInput &input, const hkShapeCollection &collection, hkShapeKey key) const = 0;
};

#endif
