// @flags /O2 /GL-
// Havok (PC build): hkClass's own cinfo functions (getting a class's cinfo,
// clearing a cinfo, building an hkClass from one) and the reflection of hkClass
// and of its cinfo functions table, as the DLL's data has them.
#include "hkClass.h"

// @retail 0x10075260
void __cdecl hkGetClassCinfo(const hkClass *object, hkClassCinfo &info)
{
	object->getCinfo(info);
}

// @retail 0x10075270
void __cdecl hkInitClassCinfo(hkClassCinfo *cinfo)
{
	if (cinfo)
	{
		cinfo->name = 0;
		cinfo->cinfoFunctions = 0;
		cinfo->parent = 0;
		cinfo->sizeCinfo = 0;
		cinfo->declaredEnums = 0;
		cinfo->numDeclaredEnums = 0;
		cinfo->declaredMembers = 0;
		cinfo->numDeclaredMembers = 0;
	}
}

// @retail 0x100752b0
hkClass *hkCreateClass(const hkClassCinfo &info)
{
	return new hkClass(info);
}

// a cinfo needs no teardown and nothing is updated from one (retail: one empty
// function serves both)
void __cdecl hkDestroyClassCinfo(void *)
{
}

void __cdecl hkUpdateClassFromCinfo(void *, const hkClassCinfo &)
{
}

static const hkClassMember CinfoFunctionsClass_Members[] =
{
	{ "createFunc", 0, 18, 0, 0, 0, 0 },
	{ "initCinfoFunc", 0, 18, 0, 0, 0, 4 },
	{ "destroyCinfoFunc", 0, 18, 0, 0, 0, 8 },
	{ "getCinfoFunc", 0, 18, 0, 0, 0, 12 },
	{ "updateFromCinfoFunc", 0, 18, 0, 0, 0, 16 },
	{ "getOwnedFunc", 0, 18, 0, 0, 0, 20 },
};
hkClass CinfoFunctionsClass("CinfoFunctions", 0, 0, 0x18, 0, 0, CinfoFunctionsClass_Members, 6);

static const hkClassMember hkClassClass_Members[] =
{
	{ "name", 0, 18, 0, 0, 0, 0 },
	{ "cinfoFunctions", &CinfoFunctionsClass, 18, 0, 0, 0, 4 },
	{ "parent", &hkClassClass, 18, 0, 0, 0, 8 },
	{ "sizeCinfo", 0, 7, 0, 0, 0, 12 },
	{ "declaredEnums", 0, 18, 0, 0, 0, 16 },
	{ "numDeclaredEnums", 0, 7, 0, 0, 0, 20 },
	{ "declaredMembers", 0, 18, 0, 0, 0, 24 },
	{ "numDeclaredMembers", 0, 7, 0, 0, 0, 28 },
};

static const hkClass::CinfoFunction hkClassCinfoFunctions[] =
{
	(hkClass::CinfoFunction)hkCreateClass,
	(hkClass::CinfoFunction)hkInitClassCinfo,
	(hkClass::CinfoFunction)hkDestroyClassCinfo,
	(hkClass::CinfoFunction)hkGetClassCinfo,
	(hkClass::CinfoFunction)hkUpdateClassFromCinfo,
	0,
};

hkClass hkClassClass("hkClass", &hkSerializableClass, hkClassCinfoFunctions, 0x20, 0, 0, hkClassClass_Members, 8);
