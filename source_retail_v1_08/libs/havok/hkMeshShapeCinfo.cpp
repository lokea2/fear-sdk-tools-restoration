// @flags /O2 /GL-
// Havok (third-party physics library): hkMeshShape's construction info and its
// reflection: the cinfo functions, the members and the IndexStridingType enum.
#include <new>
#include "hkMeshShape.h"
#include "hkClass.h"

// @retail 0x1006dee0
void hkGetMeshShapeCinfo(const hkMeshShape *shape, hkMeshShapeCinfo &info)
{
	shape->getCinfo(info);
}

// the mesh keeps nothing beyond the shape's user data to update (retail: the
// function the triangle's reflection uses)
static void __cdecl hkUpdateMeshShapeFromCinfo(hkMeshShape *shape, const hkMeshShapeCinfo &info)
{
	shape->setCinfo(info);
}

// @retail 0x1006def0
void *hkMeshShape::getClass()
{
	return &hkMeshShapeClass;
}

// the defaults: radius 0.05, unit scaling, 12 bits of the key for the subpart
// @retail 0x1006df00
hkMeshShapeCinfo::hkMeshShapeCinfo()
{
	m_radius = 0.05f;
	m_scaling.set(1.0f, 1.0f, 1.0f);
	m_numBitsForSubpartIndex = 12;
}

// @retail 0x1006dfd0
void hkInitMeshShapeCinfo(void *info)
{
	new (info) hkMeshShapeCinfo;
}

// @retail 0x1006dfe0
hkMeshShapeCinfo::~hkMeshShapeCinfo()
{
}

// @retail 0x1006e190
void hkDestroyMeshShapeCinfo(void *info)
{
	static_cast<hkMeshShapeCinfo *>(info)->~hkMeshShapeCinfo();
}

// @retail 0x1006deb0
hkMeshShape *hkCreateMeshShape(const hkMeshShapeCinfo &info)
{
	return new hkMeshShape(info);
}

static const hkClass::CinfoFunction hkMeshShapeCinfoFunctions[] =
{
	(hkClass::CinfoFunction)hkCreateMeshShape,
	(hkClass::CinfoFunction)hkInitMeshShapeCinfo,
	(hkClass::CinfoFunction)hkDestroyMeshShapeCinfo,
	(hkClass::CinfoFunction)hkGetMeshShapeCinfo,
	(hkClass::CinfoFunction)hkUpdateMeshShapeFromCinfo,
	0,
};

static const hkClassEnum::Item hkMeshShapeIndexStridingTypeItems[] =
{
	{ hkMeshShape::INDICES_INVALID, "INDICES_INVALID" },
	{ hkMeshShape::INDICES_INT16, "INDICES_INT16" },
	{ hkMeshShape::INDICES_INT32, "INDICES_INT32" },
	{ hkMeshShape::INDICES_MAX_ID, "INDICES_MAX_ID" },
};
static const hkClassEnum hkMeshShapeIndexStridingTypeEnum =
{
	"IndexStridingType", hkMeshShapeIndexStridingTypeItems, 4, 0
};
static const hkClassEnum *hkMeshShapeEnums[] =
{
	&hkMeshShapeIndexStridingTypeEnum,
};

// type 11 a real, 12 a vector, 7 an int, 19 an array (of 18 pointers, 7 ints,
// 4 bytes); flags 2 and 3 on the arrays of pointers into the caller's data
static const hkClassMember hkMeshShapeClass_Members[] =
{
	{ "radius", 0, 11, 0, 0, 0, 0x04 },
	{ "scaling", 0, 12, 0, 0, 0, 0x10 },
	{ "numBitsForSubpartIndex", 0, 7, 0, 0, 0, 0x20 },
	{ "vertexBaseArray", 0, 19, 18, 0, 2, 0x24 },
	{ "vertexStridingArray", 0, 19, 7, 0, 0, 0x30 },
	{ "numVerticesArray", 0, 19, 7, 0, 0, 0x3c },
	{ "index32BaseArray", 0, 19, 18, 0, 2, 0x48 },
	{ "stridingTypeArray", 0, 19, 4, 0, 0, 0x54 },
	{ "indexStridingArray", 0, 19, 7, 0, 0, 0x60 },
	{ "numTrianglesArray", 0, 19, 7, 0, 0, 0x6c },
	{ "materialIndexBaseArray", 0, 19, 18, 0, 3, 0x78 },
	{ "materialIndexStridingArray", 0, 19, 7, 0, 0, 0x84 },
	{ "materialBaseArray", 0, 19, 18, 0, 3, 0x90 },
	{ "materialStridingArray", 0, 19, 7, 0, 0, 0x9c },
	{ "numMaterialsArray", 0, 19, 7, 0, 0, 0xa8 },
};
hkClass hkMeshShapeClass("hkMeshShape", &hkShapeCollectionClass, hkMeshShapeCinfoFunctions,
	sizeof(hkMeshShapeCinfo), hkMeshShapeEnums, 1, hkMeshShapeClass_Members, 15);
