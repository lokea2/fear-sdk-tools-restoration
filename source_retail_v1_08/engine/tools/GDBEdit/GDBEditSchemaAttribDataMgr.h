// The list of the factories of the schema data. (File, class and RegisterAttribData are the authors' names.)
#ifndef __GDBEDITSCHEMAATTRIBDATAMGR_H__
#define __GDBEDITSCHEMAATTRIBDATAMGR_H__

#include <list>
#include <string>
#include "GDBEditSchemaAttribData.h"
#include "ltstrutils.h"

typedef CGDBEditSchemaAttribData* (*GDBEditCreateAttribDataFn)(const SGDBEditSchemaAttribParams& Params);

// (our name)
struct SGDBEditAttribDataEntry
{
	SGDBEditAttribDataEntry(const wchar_t* szName, GDBEditCreateAttribDataFn pfnCreate)
	{
		m_sName = szName;
		m_pfnCreate = pfnCreate;
	}
	bool operator==(const wchar_t* szName) const { return LTStrIEquals(m_sName.c_str(), szName); }

	std::wstring				m_sName;
	GDBEditCreateAttribDataFn	m_pfnCreate;
};

class GDBEditSchemaAttribDataMgr
{
public:
	typedef std::list<SGDBEditAttribDataEntry> TAttribDataList;

	static CGDBEditSchemaAttribData*	CreateAttribData(const wchar_t* szName, const SGDBEditSchemaAttribParams& Params);
	static void	RegisterAttribData(const wchar_t* szName, GDBEditCreateAttribDataFn pfnCreate);

private:
	static TAttribDataList	s_AttribData;
};

// Registers the schema data of a type at the start of the program (our name)
struct SGDBEditAttribDataRegister
{
	SGDBEditAttribDataRegister(const wchar_t* szName, GDBEditCreateAttribDataFn pfnCreate) { GDBEditSchemaAttribDataMgr::RegisterAttribData(szName, pfnCreate); }
};

#endif
