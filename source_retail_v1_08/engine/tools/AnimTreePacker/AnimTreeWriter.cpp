#include "stdafx.h"
#include "AnimTreeWriter.h"
#include "AnimTreePackerErrorLog.h"
#include "StringTable.h"
#include "streamsim_fear.h"
#include "resourceextensions.h"
#include "iltoutstream.h"
#include "ltstrutils.h"

// This must be the version that AnimationTreePackedLoader.cpp of the game expects.
#define ANIM_TREE_FILE_VERSION	3

// Returns where the extension begins, -1 if there is none
int32 FindExtension(const char* szFilename)
{
	for (int32 nChar = LTStrLen(szFilename) - 1; nChar >= 0; --nChar)
	{
		if (szFilename[nChar] == '.')
			return nChar + 1;
		if (szFilename[nChar] == '/' || szFilename[nChar] == '\\')
			break;
	}
	return -1;
}

bool ReplaceExtension(std::string& strFilename, const char* szExtension)
{
	int32 nExtension = FindExtension(strFilename.c_str());
	if (nExtension < 0)
	{
		strFilename += '.';
		strFilename += szExtension;
		return true;
	}

	strFilename.erase(nExtension);
	strFilename += szExtension;
	return true;
}

// Returns the index of an enum in the list of the file
static int32 GetEnumIndex(ANIM_GROUP_SET* pGroupSet, int32 eEnum)
{
	if (eEnum > kAnimEnum_Any)
		eEnum += kAnimEnum_First - pGroupSet->eFirstEnum;
	return eEnum;
}

static void WriteBlendData(ILTOutStream* pStream, ANIM_BLEND_DATA* pBlendData)
{
	*pStream << pBlendData->fDuration;
	*pStream << pBlendData->iStringTable;
	*pStream << pBlendData->dwFlags;
}

CAnimTreeWriter::CAnimTreeWriter()
{
	m_iStringTableNone = 0;
	m_iStringTableAny = 0;
}

CAnimTreeWriter::~CAnimTreeWriter()
{
	Term();
}

void CAnimTreeWriter::Init()
{
}

void CAnimTreeWriter::Term()
{
}

void CAnimTreeWriter::WriteAnimTree(const char* szDirectory, uint32 iAnimTree, CAnimTreeProcessor* pProcessor, CAnimTreeDecisionTree* pDecisionTree)
{
	if (!pProcessor || !pDecisionTree)
		return;

	ANIM_TREE* pAnimTree = g_pAnimDatabaseMgr->GetAnimTree(iAnimTree);
	if (!pAnimTree)
		return;

	std::string strFilename = szDirectory;
	strFilename += pAnimTree->strName;
	ReplaceExtension(strFilename, RESEXT_ANIMTREE_PACKED);

	// The file may be read only.
	DWORD dwAttributes = ::GetFileAttributes(strFilename.c_str());
	if (dwAttributes & FILE_ATTRIBUTE_READONLY)
		::SetFileAttributes(strFilename.c_str(), dwAttributes & ~FILE_ATTRIBUTE_READONLY);

	ILTOutStream* pStream = OpenOutFile(strFilename.c_str());
	if (!pStream)
	{
		std::string strError;
		strError = "ERROR: Failed to open output file: ";
		strError += strFilename;
		g_pErrorLog->Error(strError.c_str());
		g_pErrorLog->Error("Check out file from AlienBrain!\n");
		return;
	}

	ANIM_WRITE_CONTEXT Context;
	Context.iAnimTree = iAnimTree;
	Context.iAnimDescGroupSet = pProcessor->m_DBContext.iAnimDescGroupSet;
	Context.iAnimPropGroupSet = pProcessor->m_DBContext.iAnimPropGroupSet;
	Context.plstPatterns = &pProcessor->m_lstPatterns;
	Context.plstTransitions = &pProcessor->m_lstTransitions;
	Context.plstTransitionSets = &pProcessor->m_lstTransitionSets;
	Context.plstNodes = &pDecisionTree->m_lstNodes;

	WriteHeader(pStream);
	WriteStringTable(pStream, Context);
	WriteGroups(pStream, Context);
	WriteEnums(pStream, Context);
	WriteTransitions(pStream, Context);
	WriteTransitionSets(pStream, Context);
	WriteAnimations(pStream, Context);
	WritePatterns(pStream, Context);
	WriteNodes(pStream, Context);
	// (sic) the stream is never released
}

void CAnimTreeWriter::WriteHeader(ILTOutStream* pStream)
{
	if (!pStream)
		return;

	*pStream << LTMakeFourCC('A', 'N', 'M', 'T');
	uint32 nVersion = ANIM_TREE_FILE_VERSION;
	*pStream << nVersion;
}

void CAnimTreeWriter::AddStrings(CStreamingStringTable& StringTable, ANIM_WRITE_CONTEXT& Context)
{
	uint32 iGroup;
	ANIM_GROUP* pGroup;
	ANIM_GROUP_SET* pGroupSet;
	std::vector<ANIM_ENUM>::iterator itEnum;

	// The name of the tree is the first string.
	ANIM_TREE* pAnimTree = g_pAnimDatabaseMgr->GetAnimTree(Context.iAnimTree);
	if (pAnimTree)
		pAnimTree->iStringTable = StringTable.AddString(pAnimTree->strName.c_str());

	// The groups.
	pGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(Context.iAnimPropGroupSet);
	if (pGroupSet)
	{
		for (iGroup = 0; iGroup < pGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pGroupSet->aGroups[iGroup];
			pGroup->iStringTable = StringTable.AddString(pGroup->strName.c_str());
		}
	}

	pGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(Context.iAnimDescGroupSet);
	if (pGroupSet)
	{
		for (iGroup = 0; iGroup < pGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pGroupSet->aGroups[iGroup];
			pGroup->iStringTable = StringTable.AddString(pGroup->strName.c_str());
		}
	}

	// The enums.
	m_iStringTableNone = StringTable.AddString("None");
	m_iStringTableAny = StringTable.AddString("Any");

	pGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(Context.iAnimPropGroupSet);
	if (pGroupSet)
	{
		for (iGroup = 0; iGroup < pGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pGroupSet->aGroups[iGroup];
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
				itEnum->iStringTable = StringTable.AddString(itEnum->strName.c_str());
		}
	}

	pGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(Context.iAnimDescGroupSet);
	if (pGroupSet)
	{
		for (iGroup = 0; iGroup < pGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pGroupSet->aGroups[iGroup];
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
				itEnum->iStringTable = StringTable.AddString(itEnum->strName.c_str());
		}
	}

	// The transitions.
	std::vector<ANIM_TRANSITION>::iterator itTransition;
	for (itTransition = Context.plstTransitions->begin(); itTransition != Context.plstTransitions->end(); ++itTransition)
	{
		itTransition->iStringTable = StringTable.AddString(itTransition->strAnimation.c_str());
		itTransition->BlendData.iStringTable = StringTable.AddString(itTransition->BlendData.strWeightSet.c_str());
	}

	// The animations.
	std::vector<ANIM_PATTERN*>::iterator itPattern;
	for (itPattern = Context.plstPatterns->begin(); itPattern != Context.plstPatterns->end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		if (pPattern->pMergeTarget)
			continue;

		std::vector<ANIM_INSTANCE>::iterator itAnimation;
		for (itAnimation = pPattern->lstAnimations.begin(); itAnimation != pPattern->lstAnimations.end(); ++itAnimation)
		{
			itAnimation->iStringTable = StringTable.AddString(itAnimation->strName.c_str());
			itAnimation->BlendData.iStringTable = StringTable.AddString(itAnimation->BlendData.strWeightSet.c_str());
		}
	}
}

void CAnimTreeWriter::WriteStringTable(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	CStreamingStringTable StringTable;
	AddStrings(StringTable, Context);

	uint32 nSize;
	const char* pData;
	StringTable.GetData(nSize, pData);

	uint32 nPadding = 4 - (nSize % 4);
	uint32 nPaddedSize = nSize + nPadding;
	*pStream << nPaddedSize;
	pStream->Write(pData, nSize);
	pStream->Write("XXXX", nPadding);
}

void CAnimTreeWriter::WriteGroups(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	uint32 iGroup;
	uint32 cProps;
	uint32 cDescs;
	ANIM_GROUP* pGroup;
	std::vector<ANIM_ENUM>::iterator itEnum;

	// None and Any come first in the list of the enums.
	uint32 iFirstProp = kAnimEnum_First;
	ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(Context.iAnimPropGroupSet);
	if (pAnimPropGroupSet)
	{
		*pStream << pAnimPropGroupSet->cGroups;
		for (iGroup = 0; iGroup < pAnimPropGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pAnimPropGroupSet->aGroups[iGroup];
			*pStream << pGroup->iStringTable;

			cProps = 0;
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
			{
				if (itEnum->eEnum > kAnimEnum_Any)
					++cProps;
			}
			*pStream << cProps;
			*pStream << iFirstProp;
			iFirstProp += cProps;
		}
	}

	uint32 iFirstDesc = kAnimEnum_First;
	ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(Context.iAnimDescGroupSet);
	if (pAnimDescGroupSet)
	{
		*pStream << pAnimDescGroupSet->cGroups;
		for (iGroup = 0; iGroup < pAnimDescGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pAnimDescGroupSet->aGroups[iGroup];
			*pStream << pGroup->iStringTable;

			cDescs = 0;
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
			{
				if (itEnum->eEnum > kAnimEnum_Any)
					++cDescs;
			}
			*pStream << cDescs;
			*pStream << iFirstDesc;
			iFirstDesc += cDescs;
		}
	}
}

void CAnimTreeWriter::WriteEnums(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	uint32 iGroup;
	uint32 cProps;
	uint32 cDescs;
	ANIM_GROUP* pGroup;
	std::vector<ANIM_ENUM>::iterator itEnum;

	ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(Context.iAnimPropGroupSet);
	if (pAnimPropGroupSet)
	{
		cProps = 0;
		for (iGroup = 0; iGroup < pAnimPropGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pAnimPropGroupSet->aGroups[iGroup];
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
			{
				if (itEnum->eEnum > kAnimEnum_Any)
					++cProps;
			}
		}
		*pStream << cProps + kAnimEnum_First;
		*pStream << m_iStringTableNone;
		*pStream << m_iStringTableAny;

		for (iGroup = 0; iGroup < pAnimPropGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pAnimPropGroupSet->aGroups[iGroup];
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
			{
				if (itEnum->eEnum > kAnimEnum_Any)
					*pStream << itEnum->iStringTable;
			}
		}
	}

	ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(Context.iAnimDescGroupSet);
	if (pAnimDescGroupSet)
	{
		cDescs = 0;
		for (iGroup = 0; iGroup < pAnimDescGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pAnimDescGroupSet->aGroups[iGroup];
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
			{
				if (itEnum->eEnum > kAnimEnum_Any)
					++cDescs;
			}
		}
		*pStream << cDescs + kAnimEnum_First;
		*pStream << m_iStringTableNone;
		*pStream << m_iStringTableAny;

		for (iGroup = 0; iGroup < pAnimDescGroupSet->cGroups; ++iGroup)
		{
			pGroup = &pAnimDescGroupSet->aGroups[iGroup];
			for (itEnum = pGroup->Enums.begin(); itEnum != pGroup->Enums.end(); ++itEnum)
			{
				if (itEnum->eEnum > kAnimEnum_Any)
					*pStream << itEnum->iStringTable;
			}
		}
	}
}

void CAnimTreeWriter::WriteTransitions(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(Context.iAnimDescGroupSet);
	if (!pAnimDescGroupSet)
		return;

	uint32 cTransitions = Context.plstTransitions->size();
	*pStream << cTransitions;

	std::vector<ANIM_TRANSITION>::iterator itTransition;
	for (itTransition = Context.plstTransitions->begin(); itTransition != Context.plstTransitions->end(); ++itTransition)
	{
		std::vector<EnumAnimProp>::iterator itDesc;
		for (itDesc = itTransition->lstDescs.begin(); itDesc != itTransition->lstDescs.end(); ++itDesc)
		{
			*pStream << GetEnumIndex(pAnimDescGroupSet, *itDesc);
		}
	}

	for (uint32 iTransition = 0; iTransition < cTransitions; ++iTransition)
	{
		ANIM_TRANSITION* pTransition = &(*Context.plstTransitions)[iTransition];
		*pStream << pTransition->iStringTable;
		*pStream << iTransition;

		*pStream << (uint32)0;		// the game sets the global ID
		*pStream << iTransition * pAnimDescGroupSet->cGroups;

		WriteBlendData(pStream, &pTransition->BlendData);
		*pStream << pTransition->fRate;
	}
}

void CAnimTreeWriter::WriteTransitionSets(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	std::vector<ANIM_TRANSITION_SET*>::iterator itSet;

	uint32 cSetTransitions;
	uint32 cTransitions = 0;
	for (itSet = Context.plstTransitionSets->begin(); itSet != Context.plstTransitionSets->end(); ++itSet)
		cTransitions += (*itSet)->lstTransitions.size();
	*pStream << cTransitions;

	for (itSet = Context.plstTransitionSets->begin(); itSet != Context.plstTransitionSets->end(); ++itSet)
	{
		ANIM_TRANSITION_SET* pSet = *itSet;
		std::vector<EnumTransitionID>::iterator itTransition;
		for (itTransition = pSet->lstTransitions.begin(); itTransition != pSet->lstTransitions.end(); ++itTransition)
		{
			*pStream << *itTransition;
		}
	}

	uint32 iFirst = 0;
	*pStream << Context.plstTransitionSets->size();
	for (itSet = Context.plstTransitionSets->begin(); itSet != Context.plstTransitionSets->end(); ++itSet)
	{
		ANIM_TRANSITION_SET* pSet = *itSet;
		*pStream << iFirst;
		cSetTransitions = pSet->lstTransitions.size();
		*pStream << cSetTransitions;
		iFirst += cSetTransitions;
	}
}

void CAnimTreeWriter::WriteAnimations(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	ANIM_GROUP_SET* pAnimDescGroupSet = g_pAnimDatabaseMgr->GetAnimDescGroupSet(Context.iAnimDescGroupSet);
	if (!pAnimDescGroupSet)
		return;

	std::vector<ANIM_PATTERN*>::iterator itPattern;

	uint32 cAnimations = 0;
	for (itPattern = Context.plstPatterns->begin(); itPattern != Context.plstPatterns->end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		if (!pPattern->pMergeTarget)
			cAnimations += pPattern->lstAnimations.size();
	}
	*pStream << cAnimations;

	for (itPattern = Context.plstPatterns->begin(); itPattern != Context.plstPatterns->end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		if (pPattern->pMergeTarget)
			continue;

		std::vector<ANIM_INSTANCE>::iterator itAnimation;
		for (itAnimation = pPattern->lstAnimations.begin(); itAnimation != pPattern->lstAnimations.end(); ++itAnimation)
		{
			std::vector<EnumAnimProp>::iterator itDesc;
			for (itDesc = itAnimation->lstDescs.begin(); itDesc != itAnimation->lstDescs.end(); ++itDesc)
			{
				*pStream << GetEnumIndex(pAnimDescGroupSet, *itDesc);
			}
		}
	}

	uint32 iAnimation = 0;
	for (itPattern = Context.plstPatterns->begin(); itPattern != Context.plstPatterns->end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		if (pPattern->pMergeTarget)
			continue;

		uint32 cPatternAnimations = pPattern->lstAnimations.size();
		for (uint32 iPatternAnimation = 0; iPatternAnimation < cPatternAnimations; ++iPatternAnimation)
		{
			ANIM_INSTANCE* pAnimation = &pPattern->lstAnimations[iPatternAnimation];
			*pStream << pAnimation->iStringTable;
			*pStream << iAnimation;
			*pStream << pAnimation->fRandomWeight;

			*pStream << (uint32)0;		// the game sets the props
			*pStream << iAnimation * pAnimDescGroupSet->cGroups;
			++iAnimation;

			WriteBlendData(pStream, &pAnimation->BlendData);
			*pStream << pAnimation->fRate;

			*pStream << pAnimation->eDefaultInTransition;
			*pStream << pAnimation->eDefaultOutTransition;
			*pStream << pAnimation->eInTransitionSet;
			*pStream << pAnimation->eOutTransitionSet;
		}
	}
}

void CAnimTreeWriter::WritePatterns(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(Context.iAnimPropGroupSet);
	if (!pAnimPropGroupSet)
		return;

	std::vector<ANIM_PATTERN*>::iterator itPattern;

	uint32 cPatterns = 0;
	for (itPattern = Context.plstPatterns->begin(); itPattern != Context.plstPatterns->end(); ++itPattern)
	{
		if (!(*itPattern)->pMergeTarget)
			++cPatterns;
	}
	*pStream << cPatterns;

	for (itPattern = Context.plstPatterns->begin(); itPattern != Context.plstPatterns->end(); ++itPattern)
	{
		ANIM_PATTERN* pPattern = *itPattern;
		if (pPattern->pMergeTarget)
			continue;

		std::vector<EnumAnimProp>::iterator itProp;
		for (itProp = pPattern->lstProps.begin(); itProp != pPattern->lstProps.end(); ++itProp)
		{
			*pStream << GetEnumIndex(pAnimPropGroupSet, *itProp);
		}
	}

	uint32 iFirstAnimation = 0;
	uint32 iPattern = 0;
	uint32 cAllPatterns = Context.plstPatterns->size();
	for (uint32 i = 0; i < cAllPatterns; ++i)
	{
		ANIM_PATTERN* pPattern = (*Context.plstPatterns)[i];
		if (pPattern->pMergeTarget)
			continue;

		pPattern->ePattern = (EnumPatternID)iPattern;
		++iPattern;

		*pStream << pPattern->ePattern * pAnimPropGroupSet->cGroups;
		*pStream << iFirstAnimation;
		uint32 cAnimations = pPattern->lstAnimations.size();
		*pStream << cAnimations;
		iFirstAnimation += cAnimations;
	}
}

void CAnimTreeWriter::WriteNodes(ILTOutStream* pStream, ANIM_WRITE_CONTEXT& Context)
{
	if (!pStream)
		return;

	ANIM_GROUP_SET* pAnimPropGroupSet = g_pAnimDatabaseMgr->GetAnimPropGroupSet(Context.iAnimPropGroupSet);
	if (!pAnimPropGroupSet)
		return;

	*pStream << Context.plstNodes->size();

	std::vector<DECISION_NODE*>::iterator itNode;
	for (itNode = Context.plstNodes->begin(); itNode != Context.plstNodes->end(); ++itNode)
	{
		DECISION_NODE* pNode = *itNode;
		if (!pNode->pPattern)
		{
			*pStream << GetEnumIndex(pAnimPropGroupSet, pNode->eSplittingAnimProp);
			*pStream << pNode->iSplittingAnimPropGroup;
			*pStream << -1;
			*pStream << pNode->pPositive->eNode;
			*pStream << pNode->pNegative->eNode;
		}
		else
		{
			*pStream << -1;
			*pStream << -1;

			// (sic) the merge target that the loop finds is not used
			ANIM_PATTERN* pPattern = pNode->pPattern;
			ANIM_PATTERN* pMergeTarget = pPattern->pMergeTarget;
			while (pMergeTarget)
				pMergeTarget = pMergeTarget->pMergeTarget;

			*pStream << pPattern->ePattern;
			*pStream << -1;
			*pStream << -1;
		}
	}
}
