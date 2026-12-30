#ifndef HKMOPPSHAPEMEDIATOR_H
#define HKMOPPSHAPEMEDIATOR_H
// Havok (PC build): the MOPP compiler's view of a shape collection. The
// compiler sees each child shape as a primitive and asks the mediator for the
// primitives' projections onto its splitting directions.
#include "hkshape_pc.h"

typedef hkUint32 hkPrimitiveProperty;

struct hkMoppCompilerPrimitive
{
	hkShapeKey m_primitiveID;
	hkUint32 m_primitiveID2;
	hkReal m_extent[2];
};

class hkMoppMediator : public hkReferencedObject
{
public:
	// the count is left as it is (retail stores none)
	hkMoppMediator() : hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED) {}
	virtual int getNumPrimitives() = 0;
	virtual void getPrimitives(hkMoppCompilerPrimitive *arrayOut) = 0;
	virtual void projectPrimitives(const hkVector4 &direction, hkMoppCompilerPrimitive *primitives, int numPrimitives, hkReal *absMinOut, hkReal *absMaxOut) = 0;
	virtual void findExtents(const hkVector4 &direction, hkMoppCompilerPrimitive *primitives, int numPrimitives, hkReal *absMinOut, hkReal *absMaxOut) = 0;
	virtual void splitPrimitive(const hkMoppCompilerPrimitive &primitiveIn, const hkVector4 &direction, hkReal planeOffset, int depth, hkMoppCompilerPrimitive *primitiveOut) = 0;
	virtual int getPrimitiveProperties(const hkMoppCompilerPrimitive &primitiveIn, hkPrimitiveProperty propertiesOut[]) = 0;
};

class hkMoppShapeMediator : public hkMoppMediator
{
public:
	hkMoppShapeMediator(const hkShapeCollection *collection);
	virtual ~hkMoppShapeMediator();

	virtual int getNumPrimitives();
	virtual void getPrimitives(hkMoppCompilerPrimitive *arrayOut);
	virtual void projectPrimitives(const hkVector4 &direction, hkMoppCompilerPrimitive *primitives, int numPrimitives, hkReal *absMinOut, hkReal *absMaxOut);
	virtual void findExtents(const hkVector4 &direction, hkMoppCompilerPrimitive *primitives, int numPrimitives, hkReal *absMinOut, hkReal *absMaxOut);
	virtual void splitPrimitive(const hkMoppCompilerPrimitive &primitiveIn, const hkVector4 &direction, hkReal planeOffset, int depth, hkMoppCompilerPrimitive *primitiveOut);
	virtual int getPrimitiveProperties(const hkMoppCompilerPrimitive &primitiveIn, hkPrimitiveProperty propertiesOut[]);

	static void operator delete(void *block)
	{
		hkMemoryInstance->deallocateChunk(block, ((hkReferencedObject *)block)->m_memSizeAndFlags, 0x23);
	}

protected:
	void projectPrimitive(const hkMoppCompilerPrimitive &primitive, const hkVector4 &direction, hkReal *minOut, hkReal *maxOut);

	const hkShapeCollection *m_collection;
	int m_numChildShapes;
};

#endif
