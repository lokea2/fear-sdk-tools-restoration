// @flags /O2 /GL-
// Havok (third-party physics library): hkConvexShapeCinfo's constructor, the
// radius starting at the global default of 0.05, and the reflection of
// hkConvexShape.
#include "hkshape_pc.h"
#include "hkClass.h"

// the default 0.05 the constructor below copies
float hkConvexShapeDefaultRadius = 0.05f;

// @retail 0x2df1a0
hkConvexShapeCinfo::hkConvexShapeCinfo()
{
	m_radius = hkConvexShapeDefaultRadius;
}

static const hkClassMember hkConvexShapeClass_Members[] =
{
	{ "radius", 0, 11, 0, 0, 0, 4 },
};
hkClass hkConvexShapeClass("hkConvexShape", &hkSphereRepShapeClass, 0, 8, 0, 0, hkConvexShapeClass_Members, 1);

// @retail 0x1006d470
void *hkConvexShape::getClass()
{
	return &hkConvexShapeClass;
}
