// The category of the records made by "Compare Records". (All names are ours.)
#ifndef __GDBEDITCATEGORYCOMPARE_H__
#define __GDBEDITCATEGORYCOMPARE_H__

#include "GDBEditCategory.h"

// See CGDBEditCategory::GetSpecialID
enum { SPECIAL_CATEGORY_COMPARE = 1 };

// Exists only while the program runs: nothing of it is saved or packed
class CGDBEditCategoryCompare : public CGDBEditCategory
{
public:
	CGDBEditCategoryCompare(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szComment)
		: CGDBEditCategory(szName, szHelpText, szComment, NULL, NULL, true)
	{
	}
	virtual ~CGDBEditCategoryCompare() {}

	virtual bool				SaveToFile(const wchar_t* szPath) { return true; }
	virtual HCATEGORYCREATOR	SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase) { return NULL; }
	virtual uint32				GetSpecialID() { return SPECIAL_CATEGORY_COMPARE; }
};

// Makes the category and tells the manager about it
class CGDBEditCategoryCompareRegister
{
public:
	CGDBEditCategoryCompareRegister(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szComment);
	~CGDBEditCategoryCompareRegister()
	{
		m_pCategory->Term();
		m_pCategory->Release();
	}

private:
	CGDBEditCategory*	m_pCategory;
};

#endif
