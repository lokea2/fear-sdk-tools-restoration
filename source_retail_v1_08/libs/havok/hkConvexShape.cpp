// Havok (PC build): hkConvexShape, x87 vector math.
#include "hkshape_pc.h"

// @retail 0x1006d360
hkReal hkConvexShape::getMaximumProjection(const hkVector4 &direction) const
{
	hkCdVertex support;
	getSupportingVertex(direction, support);
	return support.dot3(direction) + m_radius;
}
