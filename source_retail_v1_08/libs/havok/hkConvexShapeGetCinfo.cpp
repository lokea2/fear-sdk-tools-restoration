// @flags /O2 /GL-
// Havok (third-party physics library): hkSphereRepShapeCinfo's constructor
// (only hkShapeCinfo's), hkConvexShape::getCinfo (the shape's user data
// through hkShape's, then the radius).
#include "hkshape_pc.h"

// @retail 0x1006d330
hkSphereRepShapeCinfo::hkSphereRepShapeCinfo()
{
}

// retail: folded with the one above
hkShapeCollectionCinfo::hkShapeCollectionCinfo()
{
}

// @retail 0x2fc4e0
void hkConvexShape::getCinfo(hkConvexShapeCinfo &info) const
{
	hkShape::getCinfo(info);
	info.m_radius = m_radius;
}
