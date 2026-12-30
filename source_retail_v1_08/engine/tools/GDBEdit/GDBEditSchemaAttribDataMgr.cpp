// The list of the factories of the schema data. See GDBEditSchemaAttribDataMgr.h about the names.
#include "stdafx.h"
#include "GDBEditSchemaAttribDataMgr.h"

GDBEditSchemaAttribDataMgr::TAttribDataList GDBEditSchemaAttribDataMgr::s_AttribData;

CGDBEditSchemaAttribData* GDBEditSchemaAttribDataMgr::CreateAttribData(const wchar_t* szName, const SGDBEditSchemaAttribParams& Params)
{
	TAttribDataList::iterator it = std::find(s_AttribData.begin(), s_AttribData.end(), szName);
	if (it == s_AttribData.end())
		return NULL;
	return (*it).m_pfnCreate(Params);
}

void GDBEditSchemaAttribDataMgr::RegisterAttribData(const wchar_t* szName, GDBEditCreateAttribDataFn pfnCreate)
{
	TAttribDataList::iterator it = std::find(s_AttribData.begin(), s_AttribData.end(), szName);
	if (it != s_AttribData.end())
	{
#line 35
		LTERROR("[GDBEditSchemaAttribDataMgr::RegisterAttribData] - Error: Type already registered");
		return;
	}
	s_AttribData.push_back(SGDBEditAttribDataEntry(szName, pfnCreate));
}
