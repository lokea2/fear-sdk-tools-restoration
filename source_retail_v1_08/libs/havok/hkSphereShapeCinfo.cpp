// @flags /O2 /GL-
// Havok (PC build): the reflection of hkSphereShape: its construction from a
// convex shape's cinfo for the class registry, and its cinfo functions.
#include <new>
#include "hksphereshape_pc.h"
#include "hkClass.h"

// @retail 0x1006e1a0
static void __cdecl hkGetSphereShapeCinfo(const hkSphereShape *shape, hkConvexShapeCinfo &info)
{
	shape->getCinfo(info);
}

static void __cdecl hkUpdateSphereShapeFromCinfo(hkSphereShape *shape, const hkConvexShapeCinfo &info)
{
	shape->setCinfo(info);
}

// @retail 0x1006e1b0
void *hkSphereShape::getClass()
{
	return &hkSphereShapeClass;
}

// @retail 0x1006e1c0
hkSphereShape *hkCreateSphereShape(const hkConvexShapeCinfo &info)
{
	return new hkSphereShape(info);
}

// @retail 0x1006e1f0
void hkInitSphereShapeCinfo(void *info)
{
	new (info) hkConvexShapeCinfo;
}

static void __cdecl hkDestroySphereShapeCinfo(void *)
{
}

static const hkClass::CinfoFunction hkSphereShapeCinfoFunctions[] =
{
	(hkClass::CinfoFunction)hkCreateSphereShape,
	(hkClass::CinfoFunction)hkInitSphereShapeCinfo,
	(hkClass::CinfoFunction)hkDestroySphereShapeCinfo,
	(hkClass::CinfoFunction)hkGetSphereShapeCinfo,
	(hkClass::CinfoFunction)hkUpdateSphereShapeFromCinfo,
	0,
};

hkClass hkSphereShapeClass("hkSphereShape", &hkConvexShapeClass, hkSphereShapeCinfoFunctions,
	sizeof(hkConvexShapeCinfo), 0, 0, 0, 0);
