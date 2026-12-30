#include "stdafx.h"
#include "AnimDatabaseMgr.h"
#include "EnumFileParser.h"
#include "ltstrutils.h"

#define CATEGORY_ANIM_PROP_GROUPS "AnimPropGroups"
#define CATEGORY_ANIM_DESC_GROUPS "AnimDescriptorGroups"

CAnimDatabaseMgr* g_pAnimDatabaseMgr = NULL;

CAnimDatabaseMgr::CAnimDatabaseMgr()
{
	m_cAnimDescGroupSets = 0;
	m_aAnimDescGroupSets = NULL;
	m_cAnimPropGroupSets = 0;
	m_aAnimPropGroupSets = NULL;
	m_cAnimTrees = 0;
	m_aAnimTrees = NULL;
	m_nNextEnum = kAnimEnum_First;
}

CAnimDatabaseMgr::~CAnimDatabaseMgr()
{
	delete[] m_aAnimDescGroupSets;
	delete[] m_aAnimPropGroupSets;
	delete[] m_aAnimTrees;
}

bool CAnimDatabaseMgr::Init(const char* szDatabaseFile, const char* szDirectory)
{
	if (!OpenDatabase(szDatabaseFile))
		return false;

	g_pAnimDatabaseMgr = this;

	if (!ReadGroupSets(CATEGORY_ANIM_PROP_GROUPS, szDirectory, &m_cAnimPropGroupSets, &m_aAnimPropGroupSets))
		return false;
	if (!ReadGroupSets(CATEGORY_ANIM_DESC_GROUPS, szDirectory, &m_cAnimDescGroupSets, &m_aAnimDescGroupSets))
		return false;

	ReadAnimTrees();
	return true;
}

bool CAnimDatabaseMgr::CountEnums(const char* szFilename, uint32* pcEnums)
{
	if (!pcEnums)
		return false;

	CEnumFileParser Parser;
	if (!Parser.Open(szFilename))
		return false;

	uint32 cEnums = 0;
	char szLine[256];
	while (Parser.ReadLine(szLine, 256))
		++cEnums;
	Parser.Close();

	*pcEnums = cEnums;
	return true;
}

bool CAnimDatabaseMgr::ReadGroupSets(const char* szCategory, const char* szDirectory, uint32* pcGroupSets, ANIM_GROUP_SET** paGroupSets)
{
	if (!pcGroupSets)
		return false;

	HCATEGORY hCategory = g_pLTDatabase->GetCategory(m_hDatabase, szCategory);
	if (!hCategory)
		return false;

	*pcGroupSets = g_pLTDatabase->GetNumRecords(hCategory);
	if (!*pcGroupSets)
		return false;

	*paGroupSets = new ANIM_GROUP_SET[*pcGroupSets];

	CEnumFileParser Parser;
	uint32 cRecords = g_pLTDatabase->GetNumRecords(hCategory);
	for (uint32 iRecord = 0; iRecord < cRecords; ++iRecord)
	{
		HRECORD hRecord = g_pLTDatabase->GetRecordByIndex(hCategory, iRecord);
		if (!hRecord)
			continue;

		ANIM_GROUP_SET* pGroupSet = &(*paGroupSets)[iRecord];
		pGroupSet->strName = g_pLTDatabase->GetRecordName(hRecord);
		pGroupSet->iGroupSet = iRecord;
		pGroupSet->cGroups = 0;

		// Count the groups that have a file.
		uint32 cAttributes = g_pLTDatabase->GetNumAttributes(hRecord);
		uint32 iAttribute;
		for (iAttribute = 0; iAttribute < cAttributes; ++iAttribute)
		{
			HATTRIBUTE hAttribute = g_pLTDatabase->GetAttributeByIndex(hRecord, iAttribute);
			const char* szFile = g_pLTDatabase->GetString(hAttribute, 0, NULL);
			if (szFile && szFile[0])
				++pGroupSet->cGroups;
		}
		if (!pGroupSet->cGroups)
			continue;

		pGroupSet->aGroups = new ANIM_GROUP[pGroupSet->cGroups];
		pGroupSet->eFirstEnum = m_nNextEnum;

		uint32 iGroup = 0;
		std::string strFilename;
		for (iAttribute = 0; iAttribute < cAttributes; ++iAttribute)
		{
			HATTRIBUTE hAttribute = g_pLTDatabase->GetAttributeByIndex(hRecord, iAttribute);
			const char* szFile = g_pLTDatabase->GetString(hAttribute, 0, NULL);
			if (!szFile || !szFile[0])
				continue;

			pGroupSet->aGroups[iGroup].strName = g_pLTDatabase->GetAttributeName(hAttribute);

			strFilename = szDirectory;
			strFilename += szFile;

			uint32 cEnums;
			if (!CountEnums(strFilename.c_str(), &cEnums))
				return false;
			if (!Parser.Open(strFilename.c_str()))
				return false;

			pGroupSet->aGroups[iGroup].Enums.resize(cEnums);

			char szLine[256];
			for (uint32 iEnum = 0; iEnum < cEnums; ++iEnum)
			{
				if (!Parser.ReadLine(szLine, 256))
					continue;

				pGroupSet->aGroups[iGroup].Enums[iEnum].strName = szLine;
				if (LTStrIEquals(szLine, "None"))
					pGroupSet->aGroups[iGroup].Enums[iEnum].eEnum = kAnimEnum_None;
				else if (strnicmp(szLine, "Any", 3) == 0)
					pGroupSet->aGroups[iGroup].Enums[iEnum].eEnum = kAnimEnum_Any;
				else
					pGroupSet->aGroups[iGroup].Enums[iEnum].eEnum = m_nNextEnum++;
			}
			Parser.Close();

			++iGroup;
			if (iGroup >= pGroupSet->cGroups)
				break;
		}

		pGroupSet->eLastEnum = m_nNextEnum - 1;
	}

	return true;
}

// Every other category of the top level is a tree.
void CAnimDatabaseMgr::ReadAnimTrees()
{
	uint32 cCategories = g_pLTDatabase->GetNumCategories(m_hDatabase);
	m_cAnimTrees = 0;

	const char* szCategory;
	uint32 iCategory;
	for (iCategory = 0; iCategory < cCategories; ++iCategory)
	{
		HCATEGORY hCategory = g_pLTDatabase->GetCategoryByIndex(m_hDatabase, iCategory);
		if (hCategory)
		{
			szCategory = g_pLTDatabase->GetCategoryName(hCategory);
			if (!LTStrIEquals(szCategory, CATEGORY_ANIM_DESC_GROUPS) && !LTStrIEquals(szCategory, CATEGORY_ANIM_PROP_GROUPS) &&
				!strchr(szCategory, '/'))
				++m_cAnimTrees;
		}
	}

	if (!m_cAnimTrees)
		return;

	m_aAnimTrees = new ANIM_TREE[m_cAnimTrees];

	uint32 iAnimTree = 0;
	for (iCategory = 0; iCategory < cCategories; ++iCategory)
	{
		HCATEGORY hCategory = g_pLTDatabase->GetCategoryByIndex(m_hDatabase, iCategory);
		if (hCategory)
			szCategory = g_pLTDatabase->GetCategoryName(hCategory);

		if (!LTStrIEquals(szCategory, CATEGORY_ANIM_DESC_GROUPS) && !LTStrIEquals(szCategory, CATEGORY_ANIM_PROP_GROUPS) &&
			!strchr(szCategory, '/'))
		{
			m_aAnimTrees[iAnimTree].strName = szCategory;
			m_aAnimTrees[iAnimTree].iTree = iAnimTree;
			++iAnimTree;
			if (iAnimTree >= m_cAnimTrees)
				break;
		}
	}
}

uint32 CAnimDatabaseMgr::GetNumCategories()
{
	return g_pLTDatabase->GetNumCategories(m_hDatabase);
}

HCATEGORY CAnimDatabaseMgr::GetCategoryByIndex(uint32 iCategory)
{
	return g_pLTDatabase->GetCategoryByIndex(m_hDatabase, iCategory);
}

ANIM_TREE* CAnimDatabaseMgr::GetAnimTree(uint32 iAnimTree)
{
	if (iAnimTree == -1 || iAnimTree >= m_cAnimTrees)
		return NULL;
	return &m_aAnimTrees[iAnimTree];
}

ANIM_GROUP_SET* CAnimDatabaseMgr::GetAnimPropGroupSet(uint32 iGroupSet)
{
	if (iGroupSet == -1 || iGroupSet >= m_cAnimPropGroupSets)
		return NULL;
	return &m_aAnimPropGroupSets[iGroupSet];
}

ANIM_GROUP_SET* CAnimDatabaseMgr::GetAnimDescGroupSet(uint32 iGroupSet)
{
	if (iGroupSet == -1 || iGroupSet >= m_cAnimDescGroupSets)
		return NULL;
	return &m_aAnimDescGroupSets[iGroupSet];
}

ANIM_GROUP_SET* CAnimDatabaseMgr::FindAnimPropGroupSet(const char* szName)
{
	for (uint32 iGroupSet = 0; iGroupSet < m_cAnimPropGroupSets; ++iGroupSet)
	{
		if (LTStrIEquals(szName, m_aAnimPropGroupSets[iGroupSet].strName.c_str()))
			return &m_aAnimPropGroupSets[iGroupSet];
	}
	return NULL;
}

ANIM_GROUP_SET* CAnimDatabaseMgr::FindAnimDescGroupSet(const char* szName)
{
	for (uint32 iGroupSet = 0; iGroupSet < m_cAnimDescGroupSets; ++iGroupSet)
	{
		if (LTStrIEquals(szName, m_aAnimDescGroupSets[iGroupSet].strName.c_str()))
			return &m_aAnimDescGroupSets[iGroupSet];
	}
	return NULL;
}

int32 CAnimDatabaseMgr::FindAnimProp(uint32 iGroupSet, uint32 iGroup, const char* szName)
{
	ANIM_GROUP_SET* pGroupSet = GetAnimPropGroupSet(iGroupSet);
	if (!pGroupSet)
		return -1;
	if (pGroupSet->cGroups <= iGroup)
		return -1;

	ANIM_GROUP* pGroup = &pGroupSet->aGroups[iGroup];
	std::vector<ANIM_ENUM>::iterator itEnum;
	for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
	{
		if (LTStrIEquals(itEnum->strName.c_str(), szName))
			return itEnum->eEnum;
	}
	return -1;
}

int32 CAnimDatabaseMgr::FindAnimDesc(uint32 iGroupSet, uint32 iGroup, const char* szName)
{
	ANIM_GROUP_SET* pGroupSet = GetAnimDescGroupSet(iGroupSet);
	if (!pGroupSet)
		return -1;
	if (pGroupSet->cGroups <= iGroup)
		return -1;

	ANIM_GROUP* pGroup = &pGroupSet->aGroups[iGroup];
	std::vector<ANIM_ENUM>::iterator itEnum;
	for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
	{
		if (LTStrIEquals(itEnum->strName.c_str(), szName))
			return itEnum->eEnum;
	}
	return -1;
}
