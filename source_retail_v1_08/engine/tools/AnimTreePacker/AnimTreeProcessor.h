// Reads the records of one animation tree from the database.
// (CAnimTreeProcessor, DBContext, iAnimPropGroup and the functions named in the asserts are the authors' names;
//  the rest is reconstructed.)
#ifndef __ANIMTREEPROCESSOR_H__
#define __ANIMTREEPROCESSOR_H__

#include "AnimDatabaseMgr.h"

enum EnumAnimProp { kAP_Invalid = -1, kAP_None = 0, kAP_Any = 1 };
enum EnumTransitionID { kTransitionID_Invalid = -1 };
enum EnumTransitionSetID { kTransitionSetID_Invalid = -1 };
enum EnumPatternID { kPatternID_Invalid = -1 };

struct ANIM_BLEND_DATA
{
	enum { kFlag_BlendTranslation = 1 };

	float		fDuration;
	std::string	strWeightSet;
	uint32		iStringTable;
	uint32		dwFlags;
};

struct ANIM_TRANSITION
{
	std::string					strName;
	std::string					strAnimation;
	uint32						iStringTable;
	EnumTransitionID			eTransition;
	std::vector<EnumAnimProp>	lstDescs;
	ANIM_BLEND_DATA				BlendData;
	float						fRate;
};

struct ANIM_TRANSITION_SET
{
	EnumTransitionSetID				eTransitionSet;
	std::vector<EnumTransitionID>	lstTransitions;
};

struct ANIM_INSTANCE
{
	std::string					strName;
	uint32						iStringTable;
	float						fRandomWeight;
	std::vector<EnumAnimProp>	lstDescs;
	EnumTransitionID			eDefaultInTransition;
	EnumTransitionID			eDefaultOutTransition;
	EnumTransitionSetID			eInTransitionSet;
	EnumTransitionSetID			eOutTransitionSet;
	ANIM_BLEND_DATA				BlendData;
	float						fRate;
};

struct ANIM_PATTERN
{
	ANIM_PATTERN()
	{
		ePattern = kPatternID_Invalid;
		pMergeTarget = NULL;
	}

	std::string					strName;
	EnumPatternID				ePattern;
	std::vector<EnumAnimProp>	lstProps;
	std::vector<ANIM_INSTANCE>	lstAnimations;
	ANIM_PATTERN*				pMergeTarget;
};

struct ANIM_DB_CONTEXT
{
	uint32						iAnimDescGroupSet;
	uint32						iAnimPropGroupSet;
	char						szCategory[128];
	HRECORD						hRecord;
	uint32						iTransition;
	std::vector<EnumAnimProp>	lstProps;
	uint32						cAnimPropGroups;
	uint32						iAnimPropGroup;
	uint32						cAnimations;
};

class CAnimTreeProcessor
{
public:
	CAnimTreeProcessor();
	~CAnimTreeProcessor();

	void Init();
	void Term();

	void ProcessAnimTree(uint32 iAnimTree);

private:
	void ProcessCharacterTypeRecordForTree(ANIM_DB_CONTEXT& DBContext);
	void ProcessTransitions(ANIM_DB_CONTEXT& DBContext);
	void ProcessTransitionRecord(ANIM_DB_CONTEXT& DBContext);
	void ProcessAnimations(ANIM_DB_CONTEXT& DBContext);
	void RecursiveProcessAnimationRecord(ANIM_DB_CONTEXT& DBContext);
	void ProcessAnimationRecord(ANIM_DB_CONTEXT& DBContext);

	uint32 CountAnimations(ANIM_DB_CONTEXT& DBContext);

	EnumTransitionID FindTransition(const char* szName);
	EnumTransitionID ProcessTransitionLink(ANIM_DB_CONTEXT& DBContext, const char* szAttribute);
	EnumTransitionSetID ProcessTransitionSet(ANIM_DB_CONTEXT& DBContext, const char* szAttribute);
	EnumTransitionSetID GetTransitionSet(std::vector<EnumTransitionID>* plstTransitions);

public:
	ANIM_DB_CONTEXT						m_DBContext;
	std::vector<ANIM_TRANSITION>		m_lstTransitions;
	std::vector<ANIM_TRANSITION_SET*>	m_lstTransitionSets;
	std::vector<ANIM_PATTERN*>			m_lstPatterns;
	uint32								m_cTransitionSets;
};

#endif
