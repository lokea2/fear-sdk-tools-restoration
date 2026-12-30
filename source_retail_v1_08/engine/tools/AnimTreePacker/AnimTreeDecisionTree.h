// Builds a binary decision tree that finds the pattern of AnimProps.
// (CAnimTreeDecisionTree, DTContext, cProps, iTallyIndex, pNode, iSplittingAnimPropGroup, pMergeTarget and the
//  functions named in the asserts are the authors' names; the rest is reconstructed.)
#ifndef __ANIMTREEDECISIONTREE_H__
#define __ANIMTREEDECISIONTREE_H__

#include "AnimTreeProcessor.h"

enum EnumNodeID { kNodeID_Invalid = -1 };

struct DECISION_NODE
{
	DECISION_NODE()
	{
		eNode = kNodeID_Invalid;
		pPattern = NULL;
	}

	EnumNodeID		eNode;
	uint32			iSplittingAnimPropGroup;
	EnumAnimProp	eSplittingAnimProp;
	uint32			iDepth;
	uint32			dwWildcardGroups;
	ANIM_PATTERN*	pPattern;
	DECISION_NODE*	pPositive;
	DECISION_NODE*	pNegative;
};

struct DT_TALLY
{
	EnumAnimProp	eProp;
	uint32			iAnimPropGroup;
	uint32			cOccurances;
	float			fRatioWithWildcards;
	float			fRatio;
	uint32			iIteration;
};

struct DT_CONTEXT
{
	DT_CONTEXT() {}

	ANIM_GROUP_SET*			pAnimPropGroupSet;
	uint32					cGroups;
	uint32					cProps;
	uint32					eFirstProp;
	uint32					cPatterns;
	uint32					iSplittingAnimPropGroup;
	EnumAnimProp			eSplittingAnimProp;
	bool					bSplitOnWildcard;
	uint32					iIteration;
	std::vector<DT_TALLY>	lstPropTallies;
	std::vector<DT_TALLY>	lstAnyTallies;
	std::vector<DT_TALLY>	lstNoneTallies;
};

class CAnimTreeDecisionTree
{
public:
	CAnimTreeDecisionTree();
	~CAnimTreeDecisionTree();

	void Init();
	void Term();

	bool BuildTree(CAnimTreeProcessor* pProcessor);

private:
	void RecurseBuildTree(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns, DECISION_NODE* pNode);
	void TallyOccurances(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns);
	void CalculateRatios(DT_CONTEXT& DTContext);
	bool FindBestSplit(DT_CONTEXT& DTContext, uint32 dwWildcardGroups);
	void SplitPatterns(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns, std::vector<ANIM_PATTERN*>& lstPositive, std::vector<ANIM_PATTERN*>& lstNegative);

	void ReplaceMergedPatterns(std::vector<ANIM_PATTERN*>& lstPatterns);
	void ReducePatterns(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns);
	bool MergePatterns(DT_CONTEXT& DTContext, ANIM_PATTERN* pAnimPatternA, ANIM_PATTERN* pAnimPatternB);
	bool DiscardWildcard(DT_CONTEXT& DTContext, ANIM_PATTERN* pAnimPatternA, ANIM_PATTERN* pAnimPatternB, ANIM_PATTERN** ppKeep);

	bool ValidateTree(DT_CONTEXT& DTContext, std::vector<ANIM_PATTERN*>& lstPatterns);
	ANIM_PATTERN* FindPattern(DT_CONTEXT& DTContext, ANIM_PATTERN* pPattern, DECISION_NODE* pNode, bool bWildcardsMatch);
	bool PatternsMatch(DT_CONTEXT& DTContext, ANIM_PATTERN* pAnimPatternA, ANIM_PATTERN* pAnimPatternB);

	DECISION_NODE* CreateNode(DT_CONTEXT& DTContext);
	void DeleteNode(DECISION_NODE* pNode);

public:
	DECISION_NODE*				m_pRoot;
	std::vector<DECISION_NODE*>	m_lstNodes;
};

#endif
