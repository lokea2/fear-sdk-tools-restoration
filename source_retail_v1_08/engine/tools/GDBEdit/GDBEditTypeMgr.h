// The list of the value types and their factories. (File, RegisterType and "CGDEditTypeMgr" are the authors'.)
#ifndef __GDBEDITTYPEMGR_H__
#define __GDBEDITTYPEMGR_H__

#include <list>
#include <string>
#include "ltstrutils.h"

class CGDBEditType;
class CGDBEditRecord;
class CGDBEditSchemaAttribData;

typedef CGDBEditType* (*GDBEditCreateTypeFn)(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

struct SGDBEditTypeEntry
{
	SGDBEditTypeEntry(const wchar_t* szName, GDBEditCreateTypeFn pfnCreate)
	{
		m_sName = szName;
		m_pfnCreate = pfnCreate;
	}
	bool operator==(const wchar_t* szName) const { return LTStrIEquals(m_sName.c_str(), szName); }

	std::wstring		m_sName;
	GDBEditCreateTypeFn	m_pfnCreate;
};

class CGDEditTypeMgr
{
public:
	typedef std::list<SGDBEditTypeEntry> TTypeList;

	static TTypeList&		GetTypes()
	{
		static TTypeList s_Types;
		return s_Types;
	}
	static void				RegisterType(const wchar_t* szName, GDBEditCreateTypeFn pfnCreate);
	static CGDBEditType*	CreateType(const wchar_t* szName, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);
};

// Registers a type at the start of the program (our name)
struct SGDBEditTypeRegister
{
	SGDBEditTypeRegister(const wchar_t* szName, GDBEditCreateTypeFn pfnCreate) { CGDEditTypeMgr::RegisterType(szName, pfnCreate); }
};

#endif
