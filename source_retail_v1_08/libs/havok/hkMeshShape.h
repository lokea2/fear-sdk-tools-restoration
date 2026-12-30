#ifndef HKMESHSHAPE_H
#define HKMESHSHAPE_H
// Havok (PC build): hkMeshShape, a collection of triangles over user vertex
// and index arrays, split into subparts; and its construction info.
#include "hkshape_pc.h"
#include "hkarray_pc.h"

struct hkMeshMaterial
{
	hkUint32 m_filterInfo;
};

// Construction info: per-subpart values in parallel arrays.
struct hkMeshShapeCinfo : public hkShapeCollectionCinfo
{
	hkMeshShapeCinfo();
	~hkMeshShapeCinfo();

	hkReal m_radius;
	hkVector4 m_scaling;
	int m_numBitsForSubpartIndex;
	hkArray<const float *> m_vertexBase;
	hkArray<int> m_vertexStriding;
	hkArray<int> m_numVertices;
	hkArray<const void *> m_indexBase;
	hkArray<hkInt8> m_stridingType;
	hkArray<int> m_indexStriding;
	hkArray<int> m_numTriangles;
	hkArray<const void *> m_materialIndexBase;
	hkArray<int> m_materialIndexStriding;
	hkArray<const hkMeshMaterial *> m_materialBase;
	hkArray<int> m_materialStriding;
	hkArray<int> m_numMaterials;
};

class hkMeshShape : public hkShapeCollection
{
public:
	enum IndexStridingType
	{
		INDICES_INVALID,
		INDICES_INT16,
		INDICES_INT32,
		INDICES_MAX_ID
	};

	struct Subpart
	{
		inline Subpart()
		{
			m_materialIndexStriding = 0;
			m_materialStriding = 0;
			m_numMaterials = 1;
			m_materialBase = 0;
			m_materialIndexBase = 0;
		}

		const float *m_vertexBase;
		int m_vertexStriding;
		int m_numVertices;
		const void *m_indexBase;
		IndexStridingType m_stridingType : 8;
		int m_indexStriding;
		int m_numTriangles;
		const void *m_materialIndexBase;
		int m_materialIndexStriding;
		const hkMeshMaterial *m_materialBase;
		int m_materialStriding;
		int m_numMaterials;
	};

	hkMeshShape(int numBitsForSubpartIndex);
	hkMeshShape(const hkMeshShapeCinfo &info);
	// the destructor is compiler-generated (@retail 0x1006c440)

	virtual void *getClass();
	virtual int getType() const { return 11; }
	virtual void getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const;
	virtual hkShapeKey getFirstKey() const { return 0; }
	virtual hkShapeKey getNextKey(hkShapeKey oldKey) const;
	virtual const hkShape *getChildShape(hkShapeKey key, ShapeBuffer &buffer) const;
	virtual hkUint32 getCollisionFilterInfo(hkShapeKey key) const;

	void addSubpart(const Subpart &part);
	void getCinfo(hkMeshShapeCinfo &info) const;

	static void *operator new(unsigned int nbytes)
	{
		return hkMemoryInstance->allocateChunk(nbytes, 0x22);
	}

	static void operator delete(void *p)
	{
		hkMemoryInstance->deallocateChunk(p, sizeof(hkMeshShape), 0x22);
	}

	static hkReal m_triangleDengeneracyTolerance;

	hkVector4 m_scaling;
	hkReal m_radius;
	int m_numBitsForSubpartIndex;
	hkInplaceArray<Subpart, 1> m_subparts;
};

#endif
