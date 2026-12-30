// @flags /O2 /GL-
// Havok (PC build): the reflection of hkTriangleShape: its construction from
// a cinfo for the class registry, and its cinfo functions and members.
#include "hktriangleshape_pc.h"
#include "hkClass.h"

// @retail 0x1006ddb0
static void __cdecl hkGetTriangleShapeCinfo(const hkTriangleShape *shape, hkTriangleShapeCinfo &info)
{
	shape->getCinfo(info);
}

// the triangle keeps nothing beyond the shape's user data to update
// @retail 0x1006ddc0 (one function serves the three shape classes)
static void __cdecl hkUpdateTriangleShapeFromCinfo(hkTriangleShape *shape, const hkTriangleShapeCinfo &info)
{
	shape->setCinfo(info);
}

// @retail 0x1006ddd0
void *hkTriangleShape::getClass()
{
	return &hkTriangleShapeClass;
}

// @retail 0x1006dde0
void hkInitTriangleShapeCinfo(void *info)
{
	new (info) hkTriangleShapeCinfo;
}

// a cinfo needs no teardown (retail: the shared empty function)
static void __cdecl hkDestroyTriangleShapeCinfo(void *)
{
}

// @retail 0x1006de20
hkTriangleShape *hkCreateTriangleShape(const hkTriangleShapeCinfo &info)
{
	return new hkTriangleShape(info);
}

static const hkClass::CinfoFunction hkTriangleShapeCinfoFunctions[] =
{
	(hkClass::CinfoFunction)hkCreateTriangleShape,
	(hkClass::CinfoFunction)hkInitTriangleShapeCinfo,
	(hkClass::CinfoFunction)hkDestroyTriangleShapeCinfo,
	(hkClass::CinfoFunction)hkGetTriangleShapeCinfo,
	(hkClass::CinfoFunction)hkUpdateTriangleShapeFromCinfo,
	0,
};

static const hkClassMember hkTriangleShapeClass_Members[] =
{
	{ "vertexA", 0, 12, 0, 0, 0, 0x10 },
	{ "vertexB", 0, 12, 0, 0, 0, 0x20 },
	{ "vertexC", 0, 12, 0, 0, 0, 0x30 },
};
hkClass hkTriangleShapeClass("hkTriangleShape", &hkConvexShapeClass, hkTriangleShapeCinfoFunctions,
	sizeof(hkTriangleShapeCinfo), 0, 0, hkTriangleShapeClass_Members, 3);
