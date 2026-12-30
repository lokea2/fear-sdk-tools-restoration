// Havok (PC build): the MOPP shape mediator.
#include "hkmoppshapemediator.h"

// @retail 0x1006c8d0
hkMoppShapeMediator::hkMoppShapeMediator(const hkShapeCollection *collection)
{
	m_collection = collection;
	m_numChildShapes = collection->getNumChildShapes();
}

// @retail 0x1006caa0 (deleting destructor)
hkMoppShapeMediator::~hkMoppShapeMediator()
{
	m_collection = 0;
}

// @retail 0x100796f0 (folded with an identical accessor)
int hkMoppShapeMediator::getNumPrimitives()
{
	return m_numChildShapes;
}

// @retail 0x1006c860
void hkMoppShapeMediator::getPrimitives(hkMoppCompilerPrimitive *arrayOut)
{
	const int numKeys = m_numChildShapes;
	hkShapeKey key = m_collection->getFirstKey();
	for (int i = 0; i < numKeys; i++)
	{
		arrayOut->m_primitiveID = key;
		arrayOut->m_primitiveID2 = 0;
		arrayOut++;
		key = m_collection->getNextKey(key);
	}
}

// @retail 0x1006c980
void hkMoppShapeMediator::projectPrimitives(const hkVector4 &direction, hkMoppCompilerPrimitive *primitives, int numPrimitives, hkReal *absMinOut, hkReal *absMaxOut)
{
	*absMinOut = HK_REAL_MAX;
	*absMaxOut = -HK_REAL_MAX;
	for (int i = 0; i < numPrimitives; i++)
	{
		hkReal min, max;
		projectPrimitive(primitives[i], direction, &min, &max);
		primitives[i].m_extent[0] = min;
		primitives[i].m_extent[1] = max;
		if (min < *absMinOut)
		{
			*absMinOut = min;
		}
		if (max > *absMaxOut)
		{
			*absMaxOut = max;
		}
	}
}

// @retail 0x1006ca10
void hkMoppShapeMediator::findExtents(const hkVector4 &direction, hkMoppCompilerPrimitive *primitives, int numPrimitives, hkReal *absMinOut, hkReal *absMaxOut)
{
	*absMinOut = HK_REAL_MAX;
	*absMaxOut = -HK_REAL_MAX;
	for (int i = 0; i < numPrimitives; i++)
	{
		hkReal min, max;
		projectPrimitive(primitives[i], direction, &min, &max);
		if (min < *absMinOut)
		{
			*absMinOut = min;
		}
		if (max > *absMaxOut)
		{
			*absMaxOut = max;
		}
	}
}

// @retail 0x1006c8a0
void hkMoppShapeMediator::splitPrimitive(const hkMoppCompilerPrimitive &primitiveIn, const hkVector4 &direction, hkReal planeOffset, int depth, hkMoppCompilerPrimitive *primitiveOut)
{
	*primitiveOut = primitiveIn;
}

// @retail 0x1006c840
int hkMoppShapeMediator::getPrimitiveProperties(const hkMoppCompilerPrimitive &primitiveIn, hkPrimitiveProperty propertiesOut[])
{
	propertiesOut[0] = primitiveIn.m_primitiveID2;
	return 1;
}

// @retail 0x1006c8f0
void hkMoppShapeMediator::projectPrimitive(const hkMoppCompilerPrimitive &primitive, const hkVector4 &direction, hkReal *minOut, hkReal *maxOut)
{
	const hkShapeKey key = primitive.m_primitiveID;
	hkShapeCollection::ShapeBuffer buffer;
	const hkShape *shape = m_collection->getChildShape(key, buffer);
	if (shape)
	{
		*maxOut = shape->getMaximumProjection(direction);
		hkVector4 negDir;
		negDir.setNeg4(direction);
		*minOut = -shape->getMaximumProjection(negDir);
	}
	else
	{
		*minOut = 0.0f;
		*maxOut = 0.0f;
	}
}
