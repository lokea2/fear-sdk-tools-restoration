// The animation database: the groups of AnimProps and AnimDescriptors with their enums, and the list of the trees.
// (The names cGroups and pAnimPropGroupSet are the authors'; the rest is reconstructed.)
#ifndef __ANIMDATABASEMGR_H__
#define __ANIMDATABASEMGR_H__

#include "GameDatabaseMgr.h"
#include <string>
#include <vector>

// the enums of the lists that every group begins with
enum
{
	kAnimEnum_None = 0,
	kAnimEnum_Any = 1,
	kAnimEnum_First = 2,
};

struct ANIM_ENUM
{
	std::string	strName;
	uint32		iStringTable;		// offset of the name in the string table of the packed tree
	int32		eEnum;
};

struct ANIM_GROUP
{
	std::string				strName;
	uint32					iStringTable;
	std::vector<ANIM_ENUM>	Enums;
};

struct ANIM_GROUP_SET
{
	ANIM_GROUP_SET() : aGroups(NULL) {}
	~ANIM_GROUP_SET() { delete[] aGroups; }

	std::string	strName;
	uint32		iGroupSet;
	uint32		cGroups;
	ANIM_GROUP*	aGroups;
	int32		eFirstEnum;
	int32		eLastEnum;
};

struct ANIM_TREE
{
	std::string	strName;
	uint32		iStringTable;
	uint32		iTree;
};

class CAnimDatabaseMgr : public CGameDatabaseMgr
{
public:
	CAnimDatabaseMgr();
	virtual ~CAnimDatabaseMgr();

	static CAnimDatabaseMgr& Instance() { static CAnimDatabaseMgr s_Instance; return s_Instance; }

	virtual bool Init(const char* szDatabaseFile, const char* szDirectory);

	uint32 GetNumCategories();
	HCATEGORY GetCategoryByIndex(uint32 iCategory);

	uint32 GetNumAnimTrees() const { return m_cAnimTrees; }
	ANIM_TREE* GetAnimTree(uint32 iAnimTree);

	ANIM_GROUP_SET* GetAnimPropGroupSet(uint32 iGroupSet);
	ANIM_GROUP_SET* GetAnimDescGroupSet(uint32 iGroupSet);
	ANIM_GROUP_SET* FindAnimPropGroupSet(const char* szName);
	ANIM_GROUP_SET* FindAnimDescGroupSet(const char* szName);

	int32 FindAnimProp(uint32 iGroupSet, uint32 iGroup, const char* szName);
	int32 FindAnimDesc(uint32 iGroupSet, uint32 iGroup, const char* szName);

private:
	bool CountEnums(const char* szFilename, uint32* pcEnums);
	bool ReadGroupSets(const char* szCategory, const char* szDirectory, uint32* pcGroupSets, ANIM_GROUP_SET** paGroupSets);
	void ReadAnimTrees();

	uint32			m_cAnimDescGroupSets;
	ANIM_GROUP_SET*	m_aAnimDescGroupSets;
	uint32			m_cAnimPropGroupSets;
	ANIM_GROUP_SET*	m_aAnimPropGroupSets;
	uint32			m_cAnimTrees;
	ANIM_TREE*		m_aAnimTrees;
	uint32			m_nNextEnum;
};

extern CAnimDatabaseMgr* g_pAnimDatabaseMgr;

#endif
