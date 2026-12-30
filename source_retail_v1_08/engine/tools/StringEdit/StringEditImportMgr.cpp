#include "stdafx.h"
#include "StringEditTransfer.h"
#include <algorithm>
#include <list>

// Record and helper names reconstructed.
struct SImporterEntry
{
	bool operator==(const wchar_t* szExtension) const { return LTStrIEquals(m_szExtension, szExtension); }

	const wchar_t* m_szExtension;
	CStringEditImportMgr::TCreateImporter m_pCreate;
};

typedef std::list<SImporterEntry> TImporters;

static TImporters& GetImporters()
{
	static TImporters Entries;
	return Entries;
}

static std::vector<std::wstring>& GetFilters()
{
	static std::vector<std::wstring> Filters;
	return Filters;
}

void CStringEditImportMgr::RegisterImporter(const wchar_t* szExtensions, const wchar_t* szFilter, TCreateImporter pCreate)
{
	GetFilters().push_back(szFilter);

	for(const wchar_t* pExtension = szExtensions; *pExtension; pExtension += wcslen(pExtension) + 1)
	{
		TImporters::iterator itEntry = std::find(GetImporters().begin(), GetImporters().end(), pExtension);
		if(itEntry != GetImporters().end())
		{
#line 34
			LTERROR("[CStringEditImportMgr::RegisterImporter] - Error: Type already registered");
			return;
		}
		SImporterEntry Entry = {pExtension, pCreate};
		GetImporters().push_back(Entry);
	}
}

IStringEditImporter* CStringEditImportMgr::CreateImporter(const wchar_t* szExtension)
{
	TImporters::iterator itEntry = std::find(GetImporters().begin(), GetImporters().end(), szExtension);
	if(itEntry == GetImporters().end())
		return NULL;
	return itEntry->m_pCreate();
}

void CStringEditImportMgr::GetFilter(std::wstring& sFilter)
{
	sFilter.clear();
	sFilter = L"All Supported Files|";
	for(TImporters::iterator itEntry = GetImporters().begin(); itEntry != GetImporters().end(); ++itEntry)
	{
		TImporters::iterator itNext = itEntry;
		++itNext;

		sFilter += L"*.";
		sFilter += itEntry->m_szExtension;
		if(itNext == GetImporters().end())
			sFilter += L"|";
		else
			sFilter += L"; ";
	}

	for(uint32 nFilter = 0; nFilter < GetFilters().size(); ++nFilter)
		sFilter += GetFilters()[nFilter];
	sFilter += L"All Files (*.*)|*.*||";
}
