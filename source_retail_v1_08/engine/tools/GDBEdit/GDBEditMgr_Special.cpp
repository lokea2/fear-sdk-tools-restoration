// The manager of the database: categories that the program makes itself. See GDBEditMgr.h about the names.
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"

// A category that the program makes itself (struct and member names are ours)
struct SSpecialCategory
{
	SSpecialCategory(CGDBEditCategory* pCategory) : m_pCategory(pCategory) {}

	CGDBEditCategory*	m_pCategory;
};
typedef std::vector<SSpecialCategory> TSpecialCategoryList;

static TSpecialCategoryList& GetSpecialCategories()
{
	static TSpecialCategoryList s_aCategories;
	return s_aCategories;
}

void CGDBEditMgr::TermSpecialCategories()
{
	for (uint32 i = 0; i < GetSpecialCategories().size(); ++i)
		GetSpecialCategories()[i].m_pCategory->Term();
}

bool CGDBEditMgr::AddSpecialCategory(CGDBEditCategory* pCategory)
{
	GetSpecialCategories().push_back(pCategory);
	return true;
}

CGDBEditCategory* CGDBEditMgr::FindSpecialCategory(uint32 nID)
{
	for (uint32 i = 0; i < GetSpecialCategories().size(); ++i)
	{
		if (GetSpecialCategories()[i].m_pCategory->GetSpecialID() == nID)
			return GetSpecialCategories()[i].m_pCategory;
	}
	return NULL;
}
