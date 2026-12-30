// The list of the value types. See GDBEditTypeMgr.h about the names.
#include "stdafx.h"
#include "GDBEditTypeMgr.h"

void CGDEditTypeMgr::RegisterType(const wchar_t* szName, GDBEditCreateTypeFn pfnCreate)
{
	TTypeList::iterator it = std::find(GetTypes().begin(), GetTypes().end(), szName);
	if (it != GetTypes().end())
	{
#line 31
		LTERROR("[CGDEditTypeMgr::RegisterType] - Error: Type already registered");
		return;
	}
	GetTypes().push_back(SGDBEditTypeEntry(szName, pfnCreate));
}

CGDBEditType* CGDEditTypeMgr::CreateType(const wchar_t* szName, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	TTypeList::iterator it = std::find(GetTypes().begin(), GetTypes().end(), szName);
	if (it == GetTypes().end())
		return NULL;
	return (*it).m_pfnCreate(szDefault, pSchemaData, pRecord);
}
