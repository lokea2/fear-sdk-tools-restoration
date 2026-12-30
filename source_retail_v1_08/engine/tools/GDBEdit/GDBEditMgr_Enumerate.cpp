// The manager of the database: visiting its objects, listeners. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"

bool CGDBEditMgr::EnumerateCustomFiles(GDBEditSourceControlFileFn pfnCallback, void* pUser)
{
#line 99
	LTASSERT(pfnCallback, "CGDBEditMgr::EnumerateCustomFiles");
	if (!pfnCallback)
		return false;
	struct
	{
		GDBEditSourceControlFileFn	m_pFn;
		void*						m_pUser;
	} Params;
	Params.m_pFn = pfnCallback;
	Params.m_pUser = pUser;
	Notify(GDBEDIT_NOTIFY_ENUMERATE_FILES, &Params);
	return true;
}

bool CGDBEditMgr::EnumerateCategories(CGDBEditCategory* pCategory, CategoryFn pfnCallback, void* pUser)
{
	pfnCallback(pCategory, pUser);
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!EnumerateCategories(pCategory->m_aCategories[i], pfnCallback, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::EnumerateRecords(CGDBEditCategory* pCategory, RecordFn pfnCallback, void* pUser)
{
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		if (!pfnCallback(pCategory->m_aRecords[i], pUser))
			return false;
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!EnumerateRecords(pCategory->m_aCategories[i], pfnCallback, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::EnumerateSchemas(SchemaFn pfnCallback, void* pUser)
{
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (!pfnCallback(m_aSchemas[i], pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::EnumerateAttributes(CGDBEditCategory* pCategory, AttributeFn pfnCallback, void* pUser)
{
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		for (uint32 j = 0; j < pCategory->m_aRecords[i]->m_aAttributes.size(); ++j)
		{
			CGDBEditType* pAttrib = pCategory->m_aRecords[i]->m_aAttributes[j];
			if (!pfnCallback(pAttrib, pUser))
				return false;
			if (!pAttrib->EnumerateChildren(pfnCallback, pUser))
				return false;
		}
	}
	for (uint32 i = 0; i < pCategory->m_aCategories.size(); ++i)
	{
		if (!EnumerateAttributes(pCategory->m_aCategories[i], pfnCallback, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::EnumerateCategories(CategoryFn pfnCallback, void* pUser)
{
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
	{
		if (!EnumerateCategories(m_aCategories[i], pfnCallback, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::EnumerateRecords(RecordFn pfnCallback, void* pUser)
{
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
	{
		if (!EnumerateRecords(m_aCategories[i], pfnCallback, pUser))
			return false;
	}
	return true;
}

bool CGDBEditMgr::EnumerateAttributes(AttributeFn pfnCallback, void* pUser)
{
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
	{
		if (!EnumerateAttributes(m_aCategories[i], pfnCallback, pUser))
			return false;
	}
	return true;
}

int CGDBEditMgr::Notify(uint32 nMsg, void* pData)
{
	for (uint32 i = 0; i < m_aNotify.size(); ++i)
	{
		int nResult = m_aNotify[i].m_pFn(nMsg, pData, m_aNotify[i].m_pUser);
		if (nResult)
			return nResult;
	}
	return 0;
}

bool CGDBEditMgr::RemoveNotify(NotifyFn pFn, void* pUser)
{
	std::vector<SNotify>::iterator it = std::find(m_aNotify.begin(), m_aNotify.end(), SNotify(pFn, pUser));
	if (it == m_aNotify.end())
		return false;
	m_aNotify.erase(it);
	return true;
}

bool CGDBEditMgr::AddNotify(NotifyFn pFn, void* pUser)
{
	SNotify Notify(pFn, pUser);
	if (std::find(m_aNotify.begin(), m_aNotify.end(), Notify) != m_aNotify.end())
		return false;
	m_aNotify.push_back(Notify);
	return true;
}
