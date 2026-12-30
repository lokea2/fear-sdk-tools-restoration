#include "MaterialInfoMgr.h"
#include "MaterialInfo.h"
#include "IncludeResolver.h"
#include "ltstrutils.h"
#include <string.h>

void CMaterialInfoMgr::SetBasePath(const char* pszBasePath)
{
	delete[] m_pszBasePath;

	uint32 nLength = strlen(pszBasePath);
	if (nLength && pszBasePath[nLength - 1] == '\\')
	{
		m_pszBasePath = LTStrDup(pszBasePath);
	}
	else
	{
		m_pszBasePath = new char[nLength + 2];
		if (m_pszBasePath)
		{
			strcpy(m_pszBasePath, pszBasePath);
			strcat(m_pszBasePath, "\\");
		}
	}
}

const char* CMaterialInfoMgr::GetBasePath() const
{
	return m_pszBasePath;
}

CMaterialInfoMgr::CMaterialInfoMgr() : m_pszBasePath(0)
{
}

void CMaterialInfoMgr::Free()
{
	for (std::vector<CMaterialInfo*>::iterator i = m_Materials.begin(); i != m_Materials.end(); ++i)
		delete *i;

	m_Materials.clear();
}

CMaterialInfoMgr::~CMaterialInfoMgr()
{
	Free();
	delete[] m_pszBasePath;
}

const CMaterialInfo* CMaterialInfoMgr::GetMaterialInfo(const char* pszFilename)
{
	for (std::vector<CMaterialInfo*>::const_iterator i = m_Materials.begin(); i != m_Materials.end(); ++i)
	{
		if (*i && stricmp((*i)->GetFilename(), pszFilename) == 0)
			return *i;
	}

	CMaterialInfo* pInfo = new CMaterialInfo;
	if (pInfo)
	{
		CIncludeResolver IncludeResolver(GetBasePath());
		if (!pInfo->Load(pszFilename, &IncludeResolver))
		{
			delete pInfo;
			return 0;
		}

		m_Materials.push_back(pInfo);
		return pInfo;
	}
	return 0;
}

CMaterialInfoMgr& CMaterialInfoMgr::GetSingleton()
{
	static CMaterialInfoMgr Singleton;
	return Singleton;
}
