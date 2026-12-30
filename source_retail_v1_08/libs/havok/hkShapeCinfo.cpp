// @flags /O2 /GL-
// Havok (third-party physics library): hkShapeCinfo's constructor (no user
// data), hkShape's user data set from and copied into a construction info,
// and the reflection of hkShape and of its two abstract children.
#include "hkshape_pc.h"
#include "hkClass.h"

// @retail 0x2df1e0
hkShapeCinfo::hkShapeCinfo()
{
	m_userData = 0;
}

// @retail 0x2df200
void hkShape::setCinfo(const hkShapeCinfo &info)
{
	m_userData = info.m_userData;
}

// @retail 0x2df210
void hkShape::getCinfo(hkShapeCinfo &info) const
{
	info.m_userData = m_userData;
}

static const hkClassMember hkShapeClass_Members[] =
{
	{ "userData", 0, 7, 0, 0, 0, 0 },
};
hkClass hkShapeClass("hkShape", &hkSerializableClass, 0, 4, 0, 0, hkShapeClass_Members, 1);
hkClass hkShapeCollectionClass("hkShapeCollection", &hkShapeClass, 0, 4, 0, 0, 0, 0);
hkClass hkSphereRepShapeClass("hkSphereRepShape", &hkShapeClass, 0, 4, 0, 0, 0, 0);

// @retail 0x1006cf90
void *hkShape::getClass()
{
	return &hkShapeClass;
}
