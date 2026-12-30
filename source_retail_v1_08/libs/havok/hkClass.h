#ifndef HKCLASS_H
#define HKCLASS_H
// Havok (third-party physics library): hkClass, the reflection of a class:
// its name, parent, cinfo functions and size, its enums and its members, the
// enums and members of its parents counted before its own. The member names
// are the ones the hkClass reflection in WorldPacker.dll gives.
#include "hkSerializable.h"
#include "hkReferencedObject.h"

// one enum of a class's reflection: its name and its values with their names
struct hkClassEnum
{
	struct Item
	{
		int m_value;
		const char *m_name;
	};
	const char *m_name;
	const Item *m_items;
	int m_numItems;
	int m_flags;
};

class hkClass;

// one member of a class's reflection: its name, the class it points to (if
// any), its type (7 for the 32-bit integers here, 18 for the pointers) and
// its offset in the object
struct hkClassMember
{
	const char *m_name;
	const hkClass *m_class;
	hkUint8 m_type;
	hkUint8 m_subtype;
	hkUint16 m_cArraySize;
	hkUint16 m_flags;
	hkUint16 m_offset;
};

struct hkClassCinfo;

// the reflection of hkClass itself
extern hkClass hkClassClass;

// gives a placement-new's block back when the constructor throws
void __cdecl hkReleaseClassBlock(void *block);

class hkClass : public hkSerializable
{
public:
	HK_DECLARE_CLASS_ALLOCATOR_WITH_RELEASE(0x19, void, hkReleaseClassBlock)

	HK_FORCE_INLINE virtual ~hkClass() {}

	// the cinfo functions table: createFunc, initCinfoFunc, destroyCinfoFunc,
	// getCinfoFunc, updateFromCinfoFunc, getOwnedFunc
	typedef void (__cdecl *CinfoFunction)();
	typedef CinfoFunction CinfoFunctions;

	virtual unsigned int getName(char *buffer, unsigned int size) { return copyName(buffer, size); }
	virtual void setName(char const *) {}
	virtual void *getClass() { return &hkClassClass; }
	virtual void reserved(hkUint32) {}
	virtual const char *getName() const;
	virtual const hkClassEnum *getEnum(int index);
	virtual int getNumEnums();
	virtual const hkClassMember *getMember(int index);
	virtual int getNumMembers();
	virtual const hkClassMember *getDeclaredMember(int index);
	virtual int getNumDeclaredMembers();

	void getCinfo(hkClassCinfo &info) const;
	unsigned int copyName(char *buffer, unsigned int size) const;

	const char *m_name;
	hkClass *m_parent;
	const CinfoFunctions *m_cinfoFunctions;
	int m_sizeCinfo;
	const hkClassEnum *const *m_declaredEnums;
	int m_numDeclaredEnums;
	const hkClassMember *m_declaredMembers;
	int m_numDeclaredMembers;

	hkClass(hkClassCinfo const &cinfo);
	hkClass(const char *name, hkClass *parent, const CinfoFunctions *cinfoFunctions, int sizeCinfo,
		const hkClassEnum *const *declaredEnums, int numDeclaredEnums, const hkClassMember *declaredMembers, int numDeclaredMembers);
};

// the cinfo form of hkClass (its cinfoFunctions and parent in the other order)
struct hkClassCinfo
{
	const char *name;
	const hkClass::CinfoFunctions *cinfoFunctions;
	hkClass *parent;
	int sizeCinfo;
	const hkClassEnum *const *declaredEnums;
	int numDeclaredEnums;
	const hkClassMember *declaredMembers;
	int numDeclaredMembers;
};

#endif
