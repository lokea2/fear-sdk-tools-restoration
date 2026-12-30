// Writes the packed file of an animation tree. CAnimationTreePackedLoader of the game reads it.
// (The file name is the authors', it is in a comment of the SDK; the rest is reconstructed.)
#ifndef __ANIMTREEWRITER_H__
#define __ANIMTREEWRITER_H__

#include "AnimTreeDecisionTree.h"
#include "iltstream.h"

class CStreamingStringTable;

struct ANIM_WRITE_CONTEXT
{
	uint32								iAnimTree;
	uint32								iAnimDescGroupSet;
	uint32								iAnimPropGroupSet;
	std::vector<ANIM_PATTERN*>*			plstPatterns;
	std::vector<ANIM_TRANSITION>*		plstTransitions;
	std::vector<ANIM_TRANSITION_SET*>*	plstTransitionSets;
	std::vector<DECISION_NODE*>*		plstNodes;
};

class CAnimTreeWriter
{
public:
	CAnimTreeWriter();
	~CAnimTreeWriter();

	void Init();
	void Term();

	void WriteAnimTree(const char* szDirectory, uint32 iAnimTree, CAnimTreeProcessor* pProcessor, CAnimTreeDecisionTree* pDecisionTree);

private:
	void WriteHeader(ILTOutStream* pStream);
	void AddStrings(CStreamingStringTable& StringTable, ANIM_WRITE_CONTEXT& Context);
	void WriteStringTable(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WriteGroups(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WriteEnums(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WriteTransitions(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WriteTransitionSets(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WriteAnimations(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WritePatterns(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);
	void WriteNodes(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context);

	uint32 m_iStringTableNone;
	uint32 m_iStringTableAny;
};

#endif
