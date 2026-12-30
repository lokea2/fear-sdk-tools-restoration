// Havok (PC build): hkShape, x87 vector math.
#include "hkshape_pc.h"

// @retail 0x1006d3a0
void hkConvexShape::castRayWithCollector(const hkShapeRayCastInput &input, const hkCdBody &cdBody, hkRayHitCollector &collector) const
{
	hkShapeRayCastOutput output;
	output.m_hitFraction = collector.m_earlyOutHitFraction;
	if (castRay(input, output))
	{
		output.m_extraInfo = cdBody.getShapeKey();
		hkVector4 localNormal = output.m_normal;
		output.m_normal._setRotatedDir(cdBody.getTransform().getRotation(), localNormal);
		collector.addRayHit(cdBody, output);
	}
}

// @retail 0x1006ce00: the support of the shape's local AABB along direction
hkReal hkShape::getMaximumProjection(const hkVector4 &direction) const
{
	hkTransform localToWorld;
	localToWorld.setIdentity();
	hkAabb aabb;
	getAabb(localToWorld, 0.0f, aabb);

	const hkVector4 &minPoint = aabb.m_min;
	hkVector4 halfExtents;
	halfExtents.setSub4(aabb.m_max, minPoint);
	halfExtents.mul4(0.5f);
	hkVector4 center;
	center.setAdd4(minPoint, aabb.m_max);
	center.mul4(0.5f);

	halfExtents.setFlipSign4(halfExtents, direction);
	halfExtents.add4(center);
	const hkReal xy = halfExtents.x * direction.x + halfExtents.y * direction.y;
	return xy + halfExtents.z * direction.z;
}
