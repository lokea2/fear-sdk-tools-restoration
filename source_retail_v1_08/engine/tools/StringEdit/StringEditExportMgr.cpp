#include "stdafx.h"
#include "StringEditTransfer.h"
#include <algorithm>
#include <list>

// Record and helper names reconstructed.
struct SExporterEntry
{
	bool operator==(const wchar_t* szExtension) const { return LTStrIEquals(m_szExtension, szExtension); }

	const wchar_t* m_szExtension;
	CStringEditExportMgr::TCreateExporter m_pCreate;
};

typedef std::list<SExporterEntry> TExporters;

static TExporters& GetExporters()
{
	static TExporters Entries;
	return Entries;
}

static std::vector<std::wstring>& GetFilters()
{
	static std::vector<std::wstring> Filters;
	return Filters;
}

void CStringEditExportMgr::RegisterExporter(const wchar_t* szExtensions, const wchar_t* szFilter, TCreateExporter pCreate)
{
	GetFilters().push_back(szFilter);

	for(const wchar_t* pExtension = szExtensions; *pExtension; pExtension += wcslen(pExtension) + 1)
	{
		TExporters::iterator itEntry = std::find(GetExporters().begin(), GetExporters().end(), pExtension);
		if(itEntry != GetExporters().end())
		{
#line 34
			LTERROR("[CStringEditExportMgr::RegisterExporter] - Error: Exporter already registered");
			return;
		}
		SExporterEntry Entry = {pExtension, pCreate};
		GetExporters().push_back(Entry);
	}
}

IStringEditExporter* CStringEditExportMgr::CreateExporter(const wchar_t* szExtension)
{
	TExporters::iterator itEntry = std::find(GetExporters().begin(), GetExporters().end(), szExtension);
	if(itEntry == GetExporters().end())
		return NULL;
	return itEntry->m_pCreate();
}

void CStringEditExportMgr::GetFilter(std::wstring& sFilter)
{
	sFilter.clear();
	for(uint32 nFilter = 0; nFilter < GetFilters().size(); ++nFilter)
		sFilter += GetFilters()[nFilter];
	sFilter += L"All Files (*.*)|*.*||";
}
