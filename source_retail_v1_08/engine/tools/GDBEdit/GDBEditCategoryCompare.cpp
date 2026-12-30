// The category of the records made by "Compare Records". (All names are ours.)
#include "stdafx.h"
#include "GDBEditCategoryCompare.h"
#include "GDBEditMgr.h"

static CGDBEditCategoryCompareRegister s_CategoryCompare(L"Compare Results",
	L"This is a special category that contains compare results from records.", L"");

CGDBEditCategoryCompareRegister::CGDBEditCategoryCompareRegister(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szComment)
{
	m_pCategory = new CGDBEditCategoryCompare(szName, szHelpText, szComment);
	m_pCategory->m_dwFlags |= 7;
	m_pCategory->AddRef();
	CGDBEditMgr::AddSpecialCategory(m_pCategory);
}
