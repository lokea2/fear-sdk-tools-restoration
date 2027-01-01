#include "stdafx.h"
#include "AnimTreeDecisionTree.h"
#include "AnimTreePackerErrorLog.h"
#include <math.h>

CAnimTreeDecisionTree::CAnimTreeDecisionTree()
{
	m_pRoot = NULL;
}

CAnimTreeDecisionTree::~CAnimTreeDecisionTree()
{
	Term();
}

void CAnimTreeDecisionTree::Init()
{
}

void CAnimTreeDecisionTree::Term()
{
	DeleteNode(m_pRoot);
	m_pRoot = NULL;
	m_lstNodes.resize(0);
}

void CAnimTreeDecisionTree::DeleteNode(DECISION_NODE* pNode)
{
	if (!pNode)
		return;

	if (pNode->pPositive)
	{
		DeleteNode(pNode->pPositive);
		DeleteNode(pNode->pNegative);
	}
	delete pNode;
}

DECISION_NODE* CAnimTreeDecisionTree::CreateNode(DT_CONTEXT& DTContext)
{
	DECISION_NODE* pNode = new DECISION_NODE;
	pNode->eNode = (EnumNodeID)DTContext.iIteration;
	m_lstNodes.push_back(pNode);
	return pNode;
}

bool CAnimTreeDecisionTree::BuildTree(CAnimTreeProcessor* pProcessor)
{
	if (!pProcessor)
		return false;

	ANIM_DB_CONTEXT* pDBContext = &pProcessor->m_DBContext;
	if (!pDBContext)
		return false;

	DT_CONTEXT DTContext;
	DTContext.pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(pDBContext->iAnimPropGroupSet);
	if (!DTContext.pAnimPropGroupSet)
		return false;

	std::vector<ANIM_PATTERN*>* plstPatterns = &pProcessor->m_lstPatterns;
	if (!plstPatterns)
		return false;

	DTContext.cGroups = DTContext.pAnimPropGroupSet->cGroups;
	DTContext.cProps = DTContext.pAnimPropGroupSet->eLastEnum - DTContext.pAnimPropGroupSet->eFirstEnum + 1;
	DTContext.eFirstProp = DTContext.pAnimPropGroupSet->eFirstEnum;

	DTContext.lstPropTallies.resize(DTContext.cProps);
	DTContext.lstAnyTallies.resize(DTContext.cGroups);
	DTContext.lstNoneTallies.resize(DTContext.cGroups);
	DTContext.iIteration = 0;

	std::vector<DT_TALLY>::iterator itTally;
	for (itTally = DTContext.lstAnyTallies.begin(); itTally != DTContext.lstAnyTallies.end(); ++itTally)
	{
		itTally->iIteration = 0;
		itTally->cOccurances = 0;
	}
	for (itTally = DTContext.lstNoneTallies.begin(); itTally != DTContext.lstNoneTallies.end(); ++itTally)
	{
		itTally->iIteration = 0;
		itTally->cOccurances = 0;
	}
	for (itTally = DTContext.lstPropTallies.begin(); itTally != DTContext.lstPropTallies.end(); ++itTally)
	{
		itTally->iIteration = 0;
		itTally->cOccurances = 0;
	}

	m_pRoot = CreateNode(DTContext);
	m_pRoot->iDepth = 0;
	m_pRoot->dwWildcardGroups = 0;
	RecurseBuildTree(DTContext, *plstPatterns, m_pRoot);

	if (!ValidateTree(DTContext, *plstPatterns))
	{
		g_pErrorLog->Error("ERROR: Generated invalid AnimTree. Failed to validate!!\n");
		return false;
	}
	return true;
}

void CAnimTreeDecisionTree::RecurseBuildTree(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns, DECISION_NODE* pNode)
{
	if (!pNode)
		return;

	DTContext.cPatterns = lstPatterns.size();
	TallyOccurances(DTContext, lstPatterns);
	CalculateRatios(DTContext);
	++DTContext.iIteration;

	DTContext.iSplittingAnimPropGroup = (uint32)-1;
	DTContext.eSplittingAnimProp = kAP_Invalid;
	if (!FindBestSplit(DTContext, pNode->dwWildcardGroups))
	{
		// A leaf.
		pNode->iSplittingAnimPropGroup = (uint32)-1;
		pNode->eSplittingAnimProp = kAP_Invalid;
		pNode->pPositive = NULL;
		pNode->pNegative = NULL;
		if (lstPatterns.size() > 1)
			ReducePatterns(DTContext, lstPatterns);
		pNode->pPattern = lstPatterns.front();
		return;
	}

	pNode->iSplittingAnimPropGroup = DTContext.iSplittingAnimPropGroup;
	pNode->eSplittingAnimProp = DTContext.eSplittingAnimProp;
	if (DTContext.bSplitOnWildcard)
	{
#line 284
		LTASSERT(pNode->iSplittingAnimPropGroup < 32, "CAnimTreeDecisionTree::RecurseBuildTree: Not enough flags for number of groups!");
		pNode->dwWildcardGroups |= 1 << pNode->iSplittingAnimPropGroup;
	}

	std::vector<ANIM_PATTERN*> lstPositive;
	std::vector<ANIM_PATTERN*> lstNegative;
	lstPositive.reserve(DTContext.cPatterns);
	lstNegative.reserve(DTContext.cPatterns);
	SplitPatterns(DTContext, lstPatterns, lstPositive, lstNegative);

	pNode->pPositive = CreateNode(DTContext);
	pNode->pPositive->iDepth = pNode->iDepth + 1;
	pNode->pPositive->dwWildcardGroups = pNode->dwWildcardGroups;
	RecurseBuildTree(DTContext, lstPositive, pNode->pPositive);

	pNode->pNegative = CreateNode(DTContext);
	pNode->pNegative->iDepth = pNode->iDepth + 1;
	pNode->pNegative->dwWildcardGroups = pNode->dwWildcardGroups;
	RecurseBuildTree(DTContext, lstNegative, pNode->pNegative);
}

void CAnimTreeDecisionTree::TallyOccurances(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns)
{
	std::vector<ANIM_PATTERN*>::iterator itPattern;
	for (itPattern = lstPatterns.begin(); itPattern != lstPatterns.end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		for (uint32 iGroup = 0; iGroup < DTContext.cGroups; ++iGroup)
		{
			EnumAnimProp eProp = pPattern->lstProps[iGroup];
			if (eProp == kAP_Any)
			{
				if (DTContext.lstAnyTallies[iGroup].iIteration != DTContext.iIteration)
				{
					DTContext.lstAnyTallies[iGroup].iIteration = DTContext.iIteration;
					DTContext.lstAnyTallies[iGroup].cOccurances = 0;
				}
				++DTContext.lstAnyTallies[iGroup].cOccurances;
				DTContext.lstAnyTallies[iGroup].iAnimPropGroup = iGroup;
				DTContext.lstAnyTallies[iGroup].eProp = kAP_Any;
			}
			else if (eProp == kAP_None)
			{
				if (DTContext.lstNoneTallies[iGroup].iIteration != DTContext.iIteration)
				{
					DTContext.lstNoneTallies[iGroup].iIteration = DTContext.iIteration;
					DTContext.lstNoneTallies[iGroup].cOccurances = 0;
				}
				++DTContext.lstNoneTallies[iGroup].cOccurances;
				DTContext.lstNoneTallies[iGroup].iAnimPropGroup = iGroup;
				DTContext.lstNoneTallies[iGroup].eProp = kAP_None;
			}
			else
			{
				uint32 iTallyIndex = eProp - DTContext.eFirstProp;
#line 380
				LTASSERT(iTallyIndex >= 0 && iTallyIndex < DTContext.cProps, "CAnimTreeDecisionTree::TallyOccurances: iTallyIndex is out of range.");
				if (DTContext.lstPropTallies[iTallyIndex].iIteration != DTContext.iIteration)
				{
					DTContext.lstPropTallies[iTallyIndex].iIteration = DTContext.iIteration;
					DTContext.lstPropTallies[iTallyIndex].cOccurances = 0;
				}
				++DTContext.lstPropTallies[iTallyIndex].cOccurances;
				DTContext.lstPropTallies[iTallyIndex].iAnimPropGroup = iGroup;
				DTContext.lstPropTallies[iTallyIndex].eProp = eProp;
			}
		}
	}
}

void CAnimTreeDecisionTree::CalculateRatios(DT_CONTEXT& DTContext)
{
	std::vector<DT_TALLY>::iterator itTally;
	for (itTally = DTContext.lstNoneTallies.begin(); itTally != DTContext.lstNoneTallies.end(); ++itTally)
	{
		if (itTally->cOccurances && itTally->iIteration == DTContext.iIteration)
		{
			uint32 cWildcards = 0;
			if (DTContext.lstAnyTallies[itTally->iAnimPropGroup].iIteration == DTContext.iIteration)
				cWildcards = DTContext.lstAnyTallies[itTally->iAnimPropGroup].cOccurances;
			itTally->fRatioWithWildcards = (float)(itTally->cOccurances + cWildcards) / (float)DTContext.cPatterns;
			itTally->fRatio = (float)itTally->cOccurances / (float)DTContext.cPatterns;
		}
		else
		{
			itTally->fRatioWithWildcards = 0.0f;
			itTally->fRatio = 0.0f;
		}
	}

	for (itTally = DTContext.lstPropTallies.begin(); itTally != DTContext.lstPropTallies.end(); ++itTally)
	{
		if (itTally->cOccurances && itTally->iIteration == DTContext.iIteration)
		{
			uint32 cWildcards = 0;
			if (DTContext.lstAnyTallies[itTally->iAnimPropGroup].iIteration == DTContext.iIteration)
				cWildcards = DTContext.lstAnyTallies[itTally->iAnimPropGroup].cOccurances;
			itTally->fRatioWithWildcards = (float)(itTally->cOccurances + cWildcards) / (float)DTContext.cPatterns;
			itTally->fRatio = (float)itTally->cOccurances / (float)DTContext.cPatterns;
		}
		else
		{
			itTally->fRatioWithWildcards = 0.0f;
			itTally->fRatio = 0.0f;
		}
	}
}

bool CAnimTreeDecisionTree::FindBestSplit(DT_CONTEXT& DTContext, uint32 dwWildcardGroups)
{
	float fDifference;
	float fBest = 1.0f;
	float fBestWithout = 1.0f;
	uint32 iBestGroup = (uint32)-1;
	EnumAnimProp eBestProp = kAP_Invalid;

	DTContext.bSplitOnWildcard = false;

	std::vector<DT_TALLY>::iterator itTally;
	for (itTally = DTContext.lstNoneTallies.begin(); itTally != DTContext.lstNoneTallies.end(); ++itTally)
	{
		if (dwWildcardGroups & (1 << itTally->iAnimPropGroup))
			continue;

		fDifference = fabsf(0.5f - itTally->fRatioWithWildcards);
		if (fDifference < fBest)
		{
			fBest = fDifference;
			DTContext.iSplittingAnimPropGroup = itTally->iAnimPropGroup;
			DTContext.eSplittingAnimProp = itTally->eProp;
			if (fDifference == 0.0f)
				return true;
		}

		fDifference = fabsf(0.5f - itTally->fRatio);
		if (fDifference < fBestWithout)
		{
			fBestWithout = fDifference;
			iBestGroup = itTally->iAnimPropGroup;
			eBestProp = itTally->eProp;
		}
	}

	for (itTally = DTContext.lstPropTallies.begin(); itTally != DTContext.lstPropTallies.end(); ++itTally)
	{
		if (dwWildcardGroups & (1 << itTally->iAnimPropGroup))
			continue;

		fDifference = fabsf(0.5f - itTally->fRatioWithWildcards);
		if (fDifference < fBest)
		{
			fBest = fDifference;
			DTContext.iSplittingAnimPropGroup = itTally->iAnimPropGroup;
			DTContext.eSplittingAnimProp = itTally->eProp;
			if (fDifference == 0.0f)
				return true;
		}

		fDifference = fabsf(0.5f - itTally->fRatio);
		if (fDifference < fBestWithout)
		{
			fBestWithout = fDifference;
			iBestGroup = itTally->iAnimPropGroup;
			eBestProp = itTally->eProp;
		}
	}

	if (fBest >= 0.5f)
	{
		if (fBestWithout < 0.5f)
		{
			DTContext.iSplittingAnimPropGroup = iBestGroup;
			DTContext.eSplittingAnimProp = eBestProp;
			DTContext.bSplitOnWildcard = true;
			return true;
		}
		return false;
	}
	return true;
}

void CAnimTreeDecisionTree::SplitPatterns(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns, std::vector<ANIM_PATTERN*>& lstPositive, std::vector<ANIM_PATTERN*>& lstNegative)
{
	uint32 iGroup = DTContext.iSplittingAnimPropGroup;
	EnumAnimProp eProp = DTContext.eSplittingAnimProp;

	std::vector<ANIM_PATTERN*>::iterator itPattern;
	for (itPattern = lstPatterns.begin(); itPattern != lstPatterns.end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		if (pPattern->lstProps[iGroup] == kAP_Any)
		{
			lstPositive.push_back(pPattern);
			lstNegative.push_back(pPattern);
		}
		else if (pPattern->lstProps[iGroup] == eProp)
		{
			lstPositive.push_back(pPattern);
		}
		else
		{
			lstNegative.push_back(pPattern);
		}
	}
}

void CAnimTreeDecisionTree::ReplaceMergedPatterns(std::vector<ANIM_PATTERN*>& lstPatterns)
{
	std::vector<ANIM_PATTERN*>::iterator itPattern;
	do
	{
		for (itPattern = lstPatterns.begin(); itPattern != lstPatterns.end(); ++itPattern)
		{
			ANIM_PATTERN* pPattern = *itPattern;
			if (pPattern->pMergeTarget)
			{
				lstPatterns.erase(itPattern);
				lstPatterns.push_back(pPattern->pMergeTarget);
				break;
			}
		}
	}
	while (itPattern != lstPatterns.end());
}

void CAnimTreeDecisionTree::ReducePatterns(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns)
{
	std::vector<ANIM_PATTERN*> lstDiscarded;
	ANIM_PATTERN* pPattern;

	ReplaceMergedPatterns(lstPatterns);

	while (lstPatterns.size() > 1)
	{
		pPattern = lstPatterns.front();
		lstPatterns.erase(lstPatterns.begin());

		std::vector<ANIM_PATTERN*>::iterator itPattern;
		for (itPattern = lstPatterns.begin(); itPattern != lstPatterns.end(); ++itPattern)
		{
			ANIM_PATTERN* pOther = *itPattern;
			if (MergePatterns(DTContext, pPattern, pOther))
				break;
		}
		if (itPattern != lstPatterns.end())
			continue;

		ANIM_PATTERN* pKeep = NULL;
		for (itPattern = lstPatterns.begin(); itPattern != lstPatterns.end(); ++itPattern)
		{
			ANIM_PATTERN* pOther = *itPattern;
			if (DiscardWildcard(DTContext, pPattern, pOther, &pKeep))
			{
				lstPatterns.erase(itPattern);
				lstPatterns.push_back(pKeep);
				break;
			}
		}
		if (!pKeep)
			lstDiscarded.push_back(pPattern);
	}

	if (!lstDiscarded.empty())
	{
		pPattern = lstPatterns.front();
		g_pErrorLog->AmbiguousMatches(pPattern, lstDiscarded);
	}
}

bool CAnimTreeDecisionTree::MergePatterns(DT_CONTEXT& DTContext, ANIM_PATTERN* pAnimPatternA, ANIM_PATTERN* pAnimPatternB)
{
	if (!pAnimPatternA || !pAnimPatternB)
		return false;
	if (pAnimPatternA == pAnimPatternB)
		return true;

	for (uint32 iGroup = 0; iGroup < DTContext.cGroups; ++iGroup)
	{
		if (pAnimPatternA->lstProps[iGroup] != pAnimPatternB->lstProps[iGroup])
			return false;
	}

#line 830
	LTASSERT(!pAnimPatternA->pMergeTarget, "CAnimTreeDecisionTree::MergePatterns: Pattern has already been merged into another!!");
	pAnimPatternA->pMergeTarget = pAnimPatternB;

	std::vector<ANIM_INSTANCE>::iterator itAnimation;
	for (itAnimation = pAnimPatternA->lstAnimations.begin(); itAnimation != pAnimPatternA->lstAnimations.end(); ++itAnimation)
		pAnimPatternB->lstAnimations.push_back(*itAnimation);

	return true;
}

bool CAnimTreeDecisionTree::DiscardWildcard(DT_CONTEXT& DTContext, ANIM_PATTERN* pAnimPatternA, ANIM_PATTERN* pAnimPatternB, ANIM_PATTERN** ppKeep)
{
	uint32 dwWildcardsA = 0;
	uint32 dwWildcardsB = 0;
	for (uint32 iGroup = 0; iGroup < DTContext.cGroups; ++iGroup)
	{
		if (pAnimPatternA->lstProps[iGroup] == kAP_Any)
			dwWildcardsA |= 1 << iGroup;
		if (pAnimPatternB->lstProps[iGroup] == kAP_Any)
			dwWildcardsB |= 1 << iGroup;
	}

	if ((dwWildcardsA & dwWildcardsB) == dwWildcardsA)
	{
		if ((dwWildcardsA & dwWildcardsB) == dwWildcardsB)
		{
#line 887
			LTASSERT(0, "CAnimTreeDecisionTree::DiscardWildcard: Unmerged pattern match found!!");
			return false;
		}
		*ppKeep = pAnimPatternA;
		return true;
	}
	if ((dwWildcardsA & dwWildcardsB) == dwWildcardsB)
	{
		*ppKeep = pAnimPatternB;
		return true;
	}
	return false;
}

bool CAnimTreeDecisionTree::ValidateTree(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns)
{
	std::vector<ANIM_PATTERN*>::iterator itPattern;
	for (itPattern = lstPatterns.begin(); itPattern != lstPatterns.end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		while (pPattern->pMergeTarget)
			pPattern = pPattern->pMergeTarget;

		ANIM_PATTERN* pFound = FindPattern(DTContext, pPattern, m_pRoot, true);
		if (pFound != pPattern && !PatternsMatch(DTContext, pPattern, pFound))
			return false;

		pFound = FindPattern(DTContext, pPattern, m_pRoot, false);
		if (pFound != pPattern && !PatternsMatch(DTContext, pPattern, pFound))
			return false;
	}
	return true;
}

ANIM_PATTERN* CAnimTreeDecisionTree::FindPattern(DT_CONTEXT& DTContext, ANIM_PATTERN* pPattern, DECISION_NODE* pNode, bool bWildcardsMatch)
{
	if (!pPattern || !pNode)
		return NULL;

	if (!pNode->pPositive)
		return pNode->pPattern;

	if (pPattern->lstProps[pNode->iSplittingAnimPropGroup] == kAP_Any)
	{
		if (bWildcardsMatch)
			return FindPattern(DTContext, pPattern, pNode->pPositive, bWildcardsMatch);
		return FindPattern(DTContext, pPattern, pNode->pNegative, bWildcardsMatch);
	}

	if (pPattern->lstProps[pNode->iSplittingAnimPropGroup] == pNode->eSplittingAnimProp)
		return FindPattern(DTContext, pPattern, pNode->pPositive, bWildcardsMatch);
	return FindPattern(DTContext, pPattern, pNode->pNegative, bWildcardsMatch);
}

bool CAnimTreeDecisionTree::PatternsMatch(DT_CONTEXT& DTContext, ANIM_PATTERN* pAnimPatternA, ANIM_PATTERN* pAnimPatternB)
{
	if (!pAnimPatternA || !pAnimPatternB)
		return false;

	for (uint32 iGroup = 0; iGroup < DTContext.cGroups; ++iGroup)
	{
		if (pAnimPatternA->lstProps[iGroup] == kAP_Any)
			continue;
		if (pAnimPatternB->lstProps[iGroup] == kAP_Any)
			continue;
		if (pAnimPatternA->lstProps[iGroup] != pAnimPatternB->lstProps[iGroup])
			return false;
	}
	return true;
}
