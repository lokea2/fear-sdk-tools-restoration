// @flags /O2 /GL-
// Havok (third-party physics library): hkShapeCollection's queries over its
// child shapes: their count, a ray cast (every child, or every child the
// ray's filter accepts; each hit records the child's key), their largest
// projection along a direction, and a ray cast handing each child to a
// collector as part of the body; the queries are bracketed by timer commands
// in the monitor stream.
#include "hkMonitorStreamTimers.h"
#include "hkbasedefs.h"
#include "hkshape_pc.h"

// @retail 0x1006cfa0
int hkShapeCollection::getNumChildShapes() const
{
	int count = 0;
	for (hkShapeKey key = getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = getNextKey(key))
	{
		count++;
	}
	return count;
}

// @retail 0x1006cfd0
hkBool hkShapeCollection::castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &output) const
{
	HK_TIMER_BEGIN("hkShapeCollection::castRay");
	ShapeBuffer buffer;
	hkBool result = false;
	if (input.m_rayShapeCollectionFilter == 0)
	{
		for (hkShapeKey key = getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = getNextKey(key))
		{
			if (getChildShape(key, buffer)->castRay(input, output))
			{
				result = true;
				output.m_extraInfo = key;
			}
		}
	}
	else
	{
		for (hkShapeKey key = getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = getNextKey(key))
		{
			if (input.m_rayShapeCollectionFilter->isCollisionEnabled(input, *this, key))
			{
				if (getChildShape(key, buffer)->castRay(input, output))
				{
					result = true;
					output.m_extraInfo = key;
				}
			}
		}
	}
	HK_TIMER_END();
	return result;
}

// the largest projection of any child
// @retail 0x1006d120
hkReal hkShapeCollection::getMaximumProjection(const hkVector4 &direction) const
{
	HK_TIMER_BEGIN("hkShapeCollection::getMaximumProjection");
	ShapeBuffer buffer;
	hkReal best = -3.40282347e+38f;
	for (hkShapeKey key = getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = getNextKey(key))
	{
		const hkReal projection = getChildShape(key, buffer)->getMaximumProjection(direction);
		best = best > projection ? best : projection;
	}
	HK_TIMER_END();
	return best;
}

// a ray cast against every child (or every child the ray's filter accepts),
// each described as a part of the body, hits going to the collector
// @retail 0x1006d1f0
void hkShapeCollection::castRayWithCollector(const hkShapeRayCastInput &input, const hkCdBody &cdBody, hkRayHitCollector &collector) const
{
	HK_TIMER_BEGIN("hkShapeCollection::castRay");
	ShapeBuffer buffer;
	hkCdBody childBody;
	if (input.m_rayShapeCollectionFilter == 0)
	{
		for (hkShapeKey key = getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = getNextKey(key))
		{
			const hkShape *child = getChildShape(key, buffer);
			childBody.m_parent = &cdBody;
			childBody.m_motion = cdBody.m_motion;
			childBody.m_shape = child;
			childBody.m_shapeKey = key;
			child->castRayWithCollector(input, childBody, collector);
		}
	}
	else
	{
		for (hkShapeKey key = getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = getNextKey(key))
		{
			if (input.m_rayShapeCollectionFilter->isCollisionEnabled(input, *this, key))
			{
				const hkShape *child = getChildShape(key, buffer);
				childBody.m_parent = &cdBody;
				childBody.m_motion = cdBody.m_motion;
				childBody.m_shape = child;
				childBody.m_shapeKey = key;
				child->castRayWithCollector(input, childBody, collector);
			}
		}
	}
	HK_TIMER_END();
}
