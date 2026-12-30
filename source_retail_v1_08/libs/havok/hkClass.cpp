// @flags /O2 /GL-
// Havok (third-party physics library): hkClass: its name, its enums and
// members (a parent's first: indices below the parent's count go to the
// parent), its cinfo, and its two constructors.
#include "hkClass.h"
#include "hkString.h"

// the cinfo of the class (its enums are not given out)
// @retail 0x10073a60
void hkClass::getCinfo(hkClassCinfo &info) const
{
	info.name = m_name;
	info.parent = m_parent;
	info.cinfoFunctions = m_cinfoFunctions;
	info.sizeCinfo = m_sizeCinfo;
	info.declaredMembers = m_declaredMembers;
	info.numDeclaredMembers = m_numDeclaredMembers;
}

// @retail 0x10073a90
unsigned int hkClass::copyName(char *buffer, unsigned int size) const
{
	hkString::strNcpy(buffer, m_name, size);
	return hkString::strLen(m_name);
}

// @retail 0x10073ac0
const char *hkClass::getName() const
{
	return m_name;
}

// @retail 0x10073ad0
const hkClassEnum *hkClass::getEnum(int index)
{
	int parentCount = m_parent ? m_parent->getNumEnums() : 0;
	if (index < parentCount)
	{
		return m_parent->getEnum(index);
	}
	return m_declaredEnums[index - parentCount];
}

// @retail 0x10073b10
int hkClass::getNumEnums()
{
	return m_numDeclaredEnums + (m_parent ? m_parent->getNumEnums() : 0);
}

// @retail 0x10073b40
const hkClassMember *hkClass::getMember(int index)
{
	int parentCount = m_parent ? m_parent->getNumMembers() : 0;
	if (index < parentCount)
	{
		return m_parent->getMember(index);
	}
	return &m_declaredMembers[index - parentCount];
}

// @retail 0x10073b80
int hkClass::getNumMembers()
{
	return m_numDeclaredMembers + (m_parent ? m_parent->getNumMembers() : 0);
}

// @retail 0x10073bb0
int hkClass::getNumDeclaredMembers()
{
	return m_numDeclaredMembers;
}

// @retail 0x10073bc0
const hkClassMember *hkClass::getDeclaredMember(int index)
{
	return &m_declaredMembers[index];
}

// @retail 0x10073bd0
hkClass::hkClass(hkClassCinfo const &cinfo)
	: hkSerializable(1)
{
	m_name = cinfo.name;
	m_parent = cinfo.parent;
	m_cinfoFunctions = cinfo.cinfoFunctions;
	m_sizeCinfo = cinfo.sizeCinfo;
	m_declaredEnums = cinfo.declaredEnums;
	m_numDeclaredEnums = cinfo.numDeclaredEnums;
	m_declaredMembers = cinfo.declaredMembers;
	m_numDeclaredMembers = cinfo.numDeclaredMembers;
}

// @retail 0x10073c20
hkClass::hkClass(const char *name, hkClass *parent, const CinfoFunctions *cinfoFunctions, int sizeCinfo,
	const hkClassEnum *const *declaredEnums, int numDeclaredEnums, const hkClassMember *declaredMembers, int numDeclaredMembers)
	: hkSerializable(1), m_name(name), m_parent(parent), m_cinfoFunctions(cinfoFunctions), m_sizeCinfo(sizeCinfo),
	  m_declaredEnums(declaredEnums), m_numDeclaredEnums(numDeclaredEnums), m_declaredMembers(declaredMembers), m_numDeclaredMembers(numDeclaredMembers)
{
}
