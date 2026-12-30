#include "stdafx.h"
#include "AnimTreeProcessor.h"
#include "AnimTreePackerErrorLog.h"
#include "ltstrutils.h"

#line 40
static void ProcessBlendData(HRECORD hRecord, const char* szPrefix, ANIM_BLEND_DATA* pBlendData)
{
	if (!pBlendData)
	{
#line 46
		LTERROR("ProcessBlendData: Invalid output pointer.");
		return;
	}

	char szAttribute[128];
	HATTRIBUTE hAttribute;

	LTSNPrintF(szAttribute, LTARRAYSIZE(szAttribute), "%s%s", szPrefix, "BlendDuration");
	hAttribute = g_pLTDatabase->GetAttribute(hRecord, szAttribute);
	pBlendData->fDuration = g_pLTDatabase->GetFloat(hAttribute, 0, 0.0f);

	LTSNPrintF(szAttribute, LTARRAYSIZE(szAttribute), "%s%s", szPrefix, "BlendWeightSet");
	hAttribute = g_pLTDatabase->GetAttribute(hRecord, szAttribute);
	pBlendData->strWeightSet = g_pLTDatabase->GetString(hAttribute, 0, "");

	pBlendData->dwFlags = 0;

	LTSNPrintF(szAttribute, LTARRAYSIZE(szAttribute), "%s%s", szPrefix, "BlendTranslation");
	hAttribute = g_pLTDatabase->GetAttribute(hRecord, szAttribute);
	if (g_pLTDatabase->GetBool(hAttribute, 0, false))
		pBlendData->dwFlags |= ANIM_BLEND_DATA::kFlag_BlendTranslation;
}

CAnimTreeProcessor::CAnimTreeProcessor()
{
	m_cTransitionSets = 0;
}

CAnimTreeProcessor::~CAnimTreeProcessor()
{
	Term();
}

void CAnimTreeProcessor::Init()
{
	m_cTransitionSets = 0;
}

void CAnimTreeProcessor::Term()
{
	std::vector<ANIM_PATTERN*>::iterator itPattern;
	for (itPattern = m_lstPatterns.begin(); itPattern != m_lstPatterns.end(); ++itPattern)
		delete *itPattern;
	m_lstPatterns.resize(0);

	std::vector<ANIM_TRANSITION_SET*>::iterator itSet;
	for (itSet = m_lstTransitionSets.begin(); itSet != m_lstTransitionSets.end(); ++itSet)
		delete *itSet;
	m_lstTransitionSets.resize(0);

	m_lstTransitions.resize(0);
}

void CAnimTreeProcessor::ProcessAnimTree(uint32 iAnimTree)
{
	ANIM_TREE* pAnimTree = g_pAnimDatabaseMgr->GetAnimTree(iAnimTree);
	if (!pAnimTree)
		return;

	const char* szName = pAnimTree->strName.c_str();

	LTStrCpy(m_DBContext.szCategory, szName, LTARRAYSIZE(m_DBContext.szCategory));
	ProcessCharacterTypeRecordForTree(m_DBContext);

	LTStrCpy(m_DBContext.szCategory, szName, LTARRAYSIZE(m_DBContext.szCategory));
	strcat(m_DBContext.szCategory, "/Transitions");
	ProcessTransitions(m_DBContext);

	LTStrCpy(m_DBContext.szCategory, szName, LTARRAYSIZE(m_DBContext.szCategory));
	strcat(m_DBContext.szCategory, "/Animations");
	ProcessAnimations(m_DBContext);
}

void CAnimTreeProcessor::ProcessCharacterTypeRecordForTree(ANIM_DB_CONTEXT& DBContext)
{
	uint32 cCategories = g_pAnimDatabaseMgr->GetNumCategories();
	for (uint32 iCategory = 0; iCategory < cCategories; ++iCategory)
	{
		HCATEGORY hCategory = g_pAnimDatabaseMgr->GetCategoryByIndex(iCategory);
		if (!hCategory)
			continue;

		const char* szCategory = g_pLTDatabase->GetCategoryName(hCategory);
		if (!LTStrIEquals(szCategory, DBContext.szCategory))
			continue;

		uint32 cRecords = g_pLTDatabase->GetNumRecords(hCategory);
#line 224
		LTASSERT(cRecords == 1, "CAnimTreeProcessor::ProcessCharacterTypeRecordForTree: More than one CharacterType record.");

		HRECORD hRecord = g_pLTDatabase->GetRecordByIndex(hCategory, 0);
		HATTRIBUTE hAttribute = g_pLTDatabase->GetAttribute(hRecord, "CharacterType");
		const char* szGroupSet = g_pLTDatabase->GetString(hAttribute, 0, "");

		ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->FindAnimPropGroupSet(szGroupSet);
		if (!pAnimPropGroupSet)
		{
			char szError[256];
			LTSNPrintF(szError, LTARRAYSIZE(szError), "ERROR: Failed to find AnimPropGroup '%s'.\n Database is invalid.  Fix all errors in the database and try again.\n", szGroupSet);
			g_pErrorLog->Error(szError);
			DBContext.iAnimPropGroupSet = (uint32)-1;
		}
		else
		{
			DBContext.iAnimPropGroupSet = pAnimPropGroupSet->iGroupSet;
		}

		ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->FindAnimDescGroupSet(szGroupSet);
		if (!pAnimDescGroupSet)
		{
			char szError[256];
			LTSNPrintF(szError, LTARRAYSIZE(szError), "ERROR: Failed to find AnimDescGroup '%s'.\n Database is invalid.  Fix all errors in the database and try again.\n", szGroupSet);
			g_pErrorLog->Error(szError);
			DBContext.iAnimDescGroupSet = (uint32)-1;
		}
		else
		{
			DBContext.iAnimDescGroupSet = pAnimPropGroupSet->iGroupSet;		// (sic)
		}
		return;
	}
}

void CAnimTreeProcessor::ProcessTransitions(ANIM_DB_CONTEXT& DBContext)
{
	m_lstTransitions.resize(0);

	uint32 cCategories = g_pAnimDatabaseMgr->GetNumCategories();
	for (uint32 iCategory = 0; iCategory < cCategories; ++iCategory)
	{
		HCATEGORY hCategory = g_pAnimDatabaseMgr->GetCategoryByIndex(iCategory);
		if (!hCategory)
			continue;

		const char* szCategory = g_pLTDatabase->GetCategoryName(hCategory);
		if (!LTSubStrIEquals(szCategory, DBContext.szCategory, LTStrLen(DBContext.szCategory)))
			continue;

		uint32 cRecords = g_pLTDatabase->GetNumRecords(hCategory);
		uint32 iFirst = m_lstTransitions.size();
		m_lstTransitions.resize(m_lstTransitions.size() + cRecords);

		for (uint32 iRecord = 0; iRecord < cRecords; ++iRecord)
		{
			DBContext.hRecord = g_pLTDatabase->GetRecordByIndex(hCategory, iRecord);
			DBContext.iTransition = iFirst + iRecord;
			ProcessTransitionRecord(DBContext);
		}
	}
}

void CAnimTreeProcessor::ProcessTransitionRecord(ANIM_DB_CONTEXT& DBContext)
{
	ANIM_TRANSITION* pTransition = &m_lstTransitions[DBContext.iTransition];

	pTransition->strName = g_pLTDatabase->GetRecordName(DBContext.hRecord);

	HATTRIBUTE hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, "Animation");
	pTransition->strAnimation = g_pLTDatabase->GetString(hAttribute, 0, "");
	pTransition->eTransition = (EnumTransitionID)DBContext.iTransition;

	ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(DBContext.iAnimDescGroupSet);
	if (!pAnimDescGroupSet)
		return;

	uint32 cGroups = pAnimDescGroupSet->cGroups;
	pTransition->lstDescs.resize(cGroups);
	for (uint32 iGroup = 0; iGroup < cGroups; ++iGroup)
	{
		const char* szGroup = pAnimDescGroupSet->aGroups[iGroup].strName.c_str();
		hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szGroup);
		EnumAnimProp eDesc;
		if (!hAttribute)
			eDesc = kAP_None;
		else
			eDesc = (EnumAnimProp)g_pAnimDatabaseMgr->FindAnimDesc(DBContext.iAnimDescGroupSet, iGroup, g_pLTDatabase->GetString(hAttribute, 0, ""));
		pTransition->lstDescs[iGroup] = eDesc;
	}

	ProcessBlendData(DBContext.hRecord, "", &pTransition->BlendData);

	hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, "Rate");
	pTransition->fRate = g_pLTDatabase->GetFloat(hAttribute, 0, 1.0f);
}

void CAnimTreeProcessor::ProcessAnimations(ANIM_DB_CONTEXT& DBContext)
{
	uint32 cCategories = g_pAnimDatabaseMgr->GetNumCategories();
	for (uint32 iCategory = 0; iCategory < cCategories; ++iCategory)
	{
		HCATEGORY hCategory = g_pAnimDatabaseMgr->GetCategoryByIndex(iCategory);
		if (!hCategory)
			continue;

		const char* szCategory = g_pLTDatabase->GetCategoryName(hCategory);
		if (!LTSubStrIEquals(szCategory, DBContext.szCategory, LTStrLen(DBContext.szCategory)))
			continue;

		uint32 cRecords = g_pLTDatabase->GetNumRecords(hCategory);
		for (uint32 iRecord = 0; iRecord < cRecords; ++iRecord)
		{
			DBContext.hRecord = g_pLTDatabase->GetRecordByIndex(hCategory, iRecord);

			uint32 cAnimations = CountAnimations(DBContext);
			if (!cAnimations)
				continue;

			ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(DBContext.iAnimPropGroupSet);
			if (!pAnimPropGroupSet)
				continue;

			DBContext.cAnimations = cAnimations;
			DBContext.iAnimPropGroup = 0;
			DBContext.cAnimPropGroups = pAnimPropGroupSet->cGroups;
			DBContext.lstProps.resize(DBContext.cAnimPropGroups);
			RecursiveProcessAnimationRecord(DBContext);
		}
	}
}

uint32 CAnimTreeProcessor::CountAnimations(ANIM_DB_CONTEXT& DBContext)
{
	char szAttribute[128];
	uint32 cAnimations = 0;
	uint32 iAnimation = 0;

	sprintf(szAttribute, "Animation.%d.Name", iAnimation);
	HATTRIBUTE hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
	while (hAttribute)
	{
		const char* szAnimation = g_pLTDatabase->GetString(hAttribute, 0, "");
		if (szAnimation[0])
			++cAnimations;

		++iAnimation;
		sprintf(szAttribute, "Animation.%d.Name", iAnimation);
		hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
	}
	return cAnimations;
}

void CAnimTreeProcessor::RecursiveProcessAnimationRecord(ANIM_DB_CONTEXT& DBContext)
{
	if (DBContext.iAnimPropGroup >= DBContext.cAnimPropGroups)
	{
		ProcessAnimationRecord(DBContext);
		return;
	}

	ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(DBContext.iAnimPropGroupSet);
	if (!pAnimPropGroupSet)
		return;

#line 518
	LTASSERT(DBContext.iAnimPropGroup >= 0 && DBContext.iAnimPropGroup <= pAnimPropGroupSet->cGroups, "CAnimTreeProcessor::RecursiveProcessAnimationRecord: Index out of range.");

	const char* szGroup = pAnimPropGroupSet->aGroups[DBContext.iAnimPropGroup].strName.c_str();
	HATTRIBUTE hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szGroup);

	uint32 iAnimPropGroup = DBContext.iAnimPropGroup;
	uint32 cValues = g_pLTDatabase->GetNumValues(hAttribute);
	for (uint32 iValue = 0; iValue < cValues; ++iValue)
	{
		const char* szProp = g_pLTDatabase->GetString(hAttribute, iValue, "");
		EnumAnimProp eProp = (EnumAnimProp)g_pAnimDatabaseMgr->FindAnimProp(DBContext.iAnimPropGroupSet, iAnimPropGroup, szProp);
		if (eProp == kAP_Invalid)
		{
			char szError[256];
			LTSNPrintF(szError, LTARRAYSIZE(szError), "ERROR: Failed to find property '%s' in group: '%s'.\n Database is invalid.  Fix all errors in the database and try again.\n", szProp, pAnimPropGroupSet->aGroups[iAnimPropGroup].strName.c_str());
			g_pErrorLog->Error(szError);
			return;
		}

		DBContext.lstProps[iAnimPropGroup] = eProp;
		DBContext.iAnimPropGroup = iAnimPropGroup + 1;
		RecursiveProcessAnimationRecord(DBContext);
	}
}

void CAnimTreeProcessor::ProcessAnimationRecord(ANIM_DB_CONTEXT& DBContext)
{
	ANIM_PATTERN* pPattern = new ANIM_PATTERN;
	m_lstPatterns.push_back(pPattern);

	HCATEGORY hCategory = g_pLTDatabase->GetRecordParent(DBContext.hRecord);
	pPattern->strName = g_pLTDatabase->GetCategoryName(hCategory);
	pPattern->strName += " - ";
	pPattern->strName += g_pLTDatabase->GetRecordName(DBContext.hRecord);

	uint32 cProps = DBContext.lstProps.size();
	pPattern->lstProps.resize(cProps);
	for (uint32 iProp = 0; iProp < cProps; ++iProp)
		pPattern->lstProps[iProp] = DBContext.lstProps[iProp];

	EnumTransitionID eDefaultIn = ProcessTransitionLink(DBContext, "DefaultInTransition");
	EnumTransitionID eDefaultOut = ProcessTransitionLink(DBContext, "DefaultOutTransition");
	EnumTransitionSetID eInSet = ProcessTransitionSet(DBContext, "InTransitions");
	EnumTransitionSetID eOutSet = ProcessTransitionSet(DBContext, "OutTransitions");

	uint32 cDescs = 0;
	ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(DBContext.iAnimDescGroupSet);
	if (pAnimDescGroupSet)
		cDescs = pAnimDescGroupSet->cGroups;

	pPattern->lstAnimations.resize(DBContext.cAnimations);

	char szAttribute[128];
	HATTRIBUTE hAttribute;
	uint32 iAnimation = 0;
	uint32 cAnimations = 0;
	while (cAnimations < DBContext.cAnimations)
	{
		ANIM_INSTANCE* pAnimation = &pPattern->lstAnimations[cAnimations];

		sprintf(szAttribute, "Animation.%d.Name", iAnimation);
		hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
		if (!hAttribute)
			break;

		const char* szAnimation = g_pLTDatabase->GetString(hAttribute, 0, "");
		if (!szAnimation[0])
		{
			++iAnimation;
			continue;
		}
		pAnimation->strName = szAnimation;

		sprintf(szAttribute, "Animation.%d.RandomWeight", iAnimation);
		hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
		pAnimation->fRandomWeight = g_pLTDatabase->GetFloat(hAttribute, 0, 1.0f);

		if (cDescs)
		{
			pAnimation->lstDescs.resize(cDescs);
			for (uint32 iDesc = 0; iDesc < cDescs; ++iDesc)
			{
				const char* szGroup = pAnimDescGroupSet->aGroups[iDesc].strName.c_str();
				sprintf(szAttribute, "Animation.%d.", iAnimation);
				strcat(szAttribute, szGroup);
				hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
				const char* szDesc = g_pLTDatabase->GetString(hAttribute, 0, "");
				EnumAnimProp eDesc = (EnumAnimProp)g_pAnimDatabaseMgr->FindAnimDesc(DBContext.iAnimDescGroupSet, iDesc, szDesc);
				pAnimation->lstDescs[iDesc] = eDesc;
			}
		}

		char szPrefix[32];
		LTSNPrintF(szPrefix, LTARRAYSIZE(szPrefix), "Animation.%d.", iAnimation);
		ProcessBlendData(DBContext.hRecord, szPrefix, &pAnimation->BlendData);

		sprintf(szAttribute, "Animation.%d.Rate", iAnimation);
		hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
		pAnimation->fRate = g_pLTDatabase->GetFloat(hAttribute, 0, 1.0f);

		pAnimation->eDefaultInTransition = eDefaultIn;
		pAnimation->eDefaultOutTransition = eDefaultOut;
		pAnimation->eInTransitionSet = eInSet;
		pAnimation->eOutTransitionSet = eOutSet;

		++iAnimation;
		++cAnimations;
	}
}

EnumTransitionID CAnimTreeProcessor::ProcessTransitionLink(ANIM_DB_CONTEXT& DBContext, const char* szAttribute)
{
	HATTRIBUTE hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);
	if (!hAttribute)
		return kTransitionID_Invalid;

	HRECORD hTransition = g_pLTDatabase->GetRecordLink(hAttribute, 0, NULL);
	if (!hTransition)
		return kTransitionID_Invalid;

	return FindTransition(g_pLTDatabase->GetRecordName(hTransition));
}

EnumTransitionSetID CAnimTreeProcessor::ProcessTransitionSet(ANIM_DB_CONTEXT& DBContext, const char* szAttribute)
{
	HATTRIBUTE hAttribute = g_pLTDatabase->GetAttribute(DBContext.hRecord, szAttribute);

	static std::vector<EnumTransitionID> s_lstTransitions;
	s_lstTransitions.resize(0);

	uint32 cValues = g_pLTDatabase->GetNumValues(hAttribute);
	for (uint32 iValue = 0; iValue < cValues; ++iValue)
	{
		HRECORD hTransition = g_pLTDatabase->GetRecordLink(hAttribute, iValue, NULL);
		if (!hTransition)
			continue;

		const char* szTransition = g_pLTDatabase->GetRecordName(hTransition);
		EnumTransitionID eTransition = FindTransition(szTransition);
		if (eTransition != kTransitionID_Invalid)
			s_lstTransitions.push_back(eTransition);
	}

	EnumTransitionSetID eTransitionSet = kTransitionSetID_Invalid;
	if (!s_lstTransitions.empty())
		eTransitionSet = GetTransitionSet(&s_lstTransitions);
	return eTransitionSet;
}

EnumTransitionID CAnimTreeProcessor::FindTransition(const char* szName)
{
	if (!szName[0])
		return kTransitionID_Invalid;

	std::vector<ANIM_TRANSITION>::iterator itTransition;
	for (itTransition = m_lstTransitions.begin(); itTransition != m_lstTransitions.end(); ++itTransition)
	{
		if (LTStrEquals(itTransition->strName.c_str(), szName))
			return itTransition->eTransition;
	}
	return kTransitionID_Invalid;
}

EnumTransitionSetID CAnimTreeProcessor::GetTransitionSet(std::vector<EnumTransitionID>* plstTransitions)
{
	if (!plstTransitions)
		return kTransitionSetID_Invalid;

	// Look for a set with the same transitions.
	std::vector<ANIM_TRANSITION_SET*>::iterator itSet;
	for (itSet = m_lstTransitionSets.begin(); itSet != m_lstTransitionSets.end(); ++itSet)
	{
		ANIM_TRANSITION_SET* pSet = *itSet;
		if (plstTransitions->size() != pSet->lstTransitions.size())
			continue;

		std::vector<EnumTransitionID>::iterator itA;
		std::vector<EnumTransitionID>::iterator itB;
		for (itA = plstTransitions->begin(); itA != plstTransitions->end(); ++itA)
		{
			EnumTransitionID eTransition = *itA;
			for (itB = pSet->lstTransitions.begin(); itB != pSet->lstTransitions.end(); ++itB)
			{
				if (eTransition == *itB)
					break;
			}
			if (itB == pSet->lstTransitions.end())
				break;
		}
		if (itA == plstTransitions->end())
			return pSet->eTransitionSet;
	}

	ANIM_TRANSITION_SET* pSet = new ANIM_TRANSITION_SET;
	pSet->eTransitionSet = (EnumTransitionSetID)m_cTransitionSets;
	m_lstTransitionSets.push_back(pSet);
	++m_cTransitionSets;

	uint32 cTransitions = plstTransitions->size();
	pSet->lstTransitions.resize(cTransitions);
	for (uint32 iTransition = 0; iTransition < cTransitions; ++iTransition)
		pSet->lstTransitions[iTransition] = (*plstTransitions)[iTransition];

	return pSet->eTransitionSet;
}
