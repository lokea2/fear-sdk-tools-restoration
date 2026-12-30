#include "bdefs.h"
#ifndef __PS2
#include <windows.h>
#endif
#include "transformmaker.h"

#define MAX_MODELPATH_LEN	64

// ------------------------------------------------------------------------
// SetFromGVPStruct
// set up from a render packet
// ------------------------------------------------------------------------
void TransformMaker::SetupFromGVPStruct(GVPStruct *pStruct)
{
	uint32 i;

	for(i=0; i < pStruct->m_nAnims; i++)
	{
		m_Anims[i] = pStruct->m_Anims[i];
	}

	m_nAnims = pStruct->m_nAnims;
	m_pStartMat = &pStruct->m_BaseTransform;
	
}


bool TransformMaker::IsValid()
{
	uint32 i;
	Model *pModel;
	AnimTimeRef *pAnim;

	if(m_nAnims == 0 || m_nAnims > MAX_GVP_ANIMS)
		return false;

	pModel = m_Anims[0].m_pModel;
	for(i=0; i < m_nAnims; i++)
	{
		pAnim = &m_Anims[i];

		if(!pAnim->IsValid() || pAnim->m_pModel != pModel)
			return false;

		// Make sure the weight set is valid.
		if(i != 0)
		{
			if(pAnim->m_iWeightSet >= pModel->NumWeightSets())
				return false;
		}
	}

	return true;
}


void TransformMaker::CopyTimes(TransformMaker &other)
{
	uint32 i;

#line 55
	ASSERT(other.m_nAnims <= MAX_GVP_ANIMS);

	for(i=0; i < other.m_nAnims; i++)
		m_Anims[i] = other.m_Anims[i];

	m_nAnims = other.m_nAnims;
}

// ------------------------------------------------------------------------
//
// ------------------------------------------------------------------------
bool TransformMaker::SetupTransforms()
{
	if(!SetupCall())
		return false;

	ModelNode *pRoot = m_pModel->GetRootNode();
	if(!pRoot)
		return false;

	Recurse<true>(pRoot->GetNodeIndex(), m_pStartMat);
	return true;
}


bool TransformMaker::SetupMovementEncoding()
{
	if(!SetupCall())
		return false;

	ModelNode *pRoot = m_pModel->GetRootNode();
	if(pRoot)
	{
		uint32 iNode = pRoot->GetNodeIndex();
		LTVector vTrans;
		LTRotation qRot;

		InitTransform(0, iNode, qRot, vTrans);
		for(uint32 i = 1; i < m_nAnims; ++i)
			BlendTransform(i, iNode, qRot, vTrans);

		LTMatrix mTransform;
		qRot.ConvertToMatrix(mTransform);
		mTransform.SetTranslation(vTrans);

		*m_pStartMat = mTransform * *m_pStartMat;
	}

	return true;
}


// ------------------------------------------------------------------------
// SetupCall()
// This sets up the transform maker, fishes out the result transformation
// array out of the model class and puts it into m_pOutput as a handle that is
// going to be used further on.
// the model is there because the transform maker has been initialized with
// a valid animation before this call.
// ------------------------------------------------------------------------
bool TransformMaker::SetupCall()
{
	if(!IsValid())
		return false;

	m_pModel = m_Anims[0].m_pModel;

	if(!m_pStartMat)
	{
		Mat_Identity(&m_mIdent);
		m_pStartMat = &m_mIdent;
	}

	if(!m_pOutput)
	{
		m_pOutput = m_pModel->m_Transforms.GetArray();
	}

	for(uint32 i = 0; i < m_nAnims; ++i)
	{
		m_pWeightSets[i] = i > 0 ? m_pModel->GetWeightSet(m_Anims[i].m_iWeightSet) : LTNULL;

		AnimInfo *pPrevious = m_pModel->GetAnimInfo(m_Anims[i].m_Prev.m_iAnim);
		m_pPreviousNodeMaps[i] = &pPrevious->m_pChildInfo->m_NodeMap;
		m_pPreviousAnims[i] = pPrevious->m_pAnim;

		AnimInfo *pCurrent = m_pModel->GetAnimInfo(m_Anims[i].m_Cur.m_iAnim);
		m_pCurrentNodeMaps[i] = &pCurrent->m_pChildInfo->m_NodeMap;
		m_pCurrentAnims[i] = pCurrent->m_pAnim;
	}

	return true;
}

void TransformMaker::GetPreviousKey(uint32 iAnim, uint32 iNode, uint32 iFrame,
									LTVector &outVec, LTRotation &outQuat)
{
	if(m_pPreviousNodeMaps[iAnim]->IsNodeValid(iNode))
	{
		const NodeKeyFrame &Key = m_pPreviousAnims[iAnim]->m_AnimNodes[m_pPreviousNodeMaps[iAnim]->GetMappedNode(iNode)]->m_KeyFrames[iFrame];
		outVec = Key.m_Translation;
		outQuat = Key.m_Quaternion;
	}
	else
	{
		const ModelNode *pNode = m_pModel->GetNode(iNode);
		outVec = pNode->m_LocalTransform.m_vPos;
		outQuat = pNode->m_LocalTransform.m_rRot;
	}
}


void TransformMaker::GetCurrentKey(uint32 iAnim, uint32 iNode, uint32 iFrame,
								   LTVector &outVec, LTRotation &outQuat)
{
	if(m_pCurrentNodeMaps[iAnim]->IsNodeValid(iNode))
	{
		const NodeKeyFrame &Key = m_pCurrentAnims[iAnim]->m_AnimNodes[m_pCurrentNodeMaps[iAnim]->GetMappedNode(iNode)]->m_KeyFrames[iFrame];
		outVec = Key.m_Translation;
		outQuat = Key.m_Quaternion;
	}
	else
	{
		const ModelNode *pNode = m_pModel->GetNode(iNode);
		outVec = pNode->m_LocalTransform.m_vPos;
		outQuat = pNode->m_LocalTransform.m_rRot;
	}
}


// ------------------------------------------------------------------------
// InitTransform
//
// ------------------------------------------------------------------------
void TransformMaker::InitTransform(uint32 iAnim, uint32 iNode, LTRotation &outQuat,
								   LTVector &outVec)
{
	const AnimTimeRef &TimeRef = m_Anims[iAnim];
	LTRotation qPrevious, qCurrent;
	LTVector vPrevious, vCurrent;

	GetCurrentKey(iAnim, iNode, TimeRef.m_Prev.m_iFrame, vPrevious, qPrevious);
	GetPreviousKey(iAnim, iNode, TimeRef.m_Cur.m_iFrame, vCurrent, qCurrent);

	outQuat.Slerp(qPrevious, qCurrent, TimeRef.m_Percent);
	outVec = vPrevious + (vCurrent - vPrevious) * TimeRef.m_Percent;

	if(m_pModel->IsRootNode(iNode))
	{
		const LTVector &vPrevRot = m_pModel->GetAnim(TimeRef.m_Prev.m_iAnim)->m_vRotation;
		const LTVector &vCurRot = m_pModel->GetAnim(TimeRef.m_Cur.m_iAnim)->m_vRotation;
		LTRotation qPrevOffset(MATH_DEGREES_TO_RADIANS(vPrevRot.x), MATH_DEGREES_TO_RADIANS(vPrevRot.y),
					   MATH_DEGREES_TO_RADIANS(vPrevRot.z));
		LTRotation qCurOffset(MATH_DEGREES_TO_RADIANS(vCurRot.x), MATH_DEGREES_TO_RADIANS(vCurRot.y),
					  MATH_DEGREES_TO_RADIANS(vCurRot.z));

		LTRotation qOffset;
		qOffset.Slerp(qPrevOffset, qCurOffset, TimeRef.m_Percent);
		outQuat = outQuat * qOffset;

		const LTVector &vPrevTrans = m_pModel->GetAnim(TimeRef.m_Prev.m_iAnim)->m_vTranslation;
		const LTVector &vCurTrans = m_pModel->GetAnim(TimeRef.m_Cur.m_iAnim)->m_vTranslation;
		outVec += vPrevTrans + (vCurTrans - vPrevTrans) * TimeRef.m_Percent;
	}
}


void TransformMaker::InitTransformAdditive(uint32 iAnim, uint32 iNode, LTRotation &outQuat,
											LTVector &outVec)
{
	const AnimTimeRef &TimeRef = m_Anims[iAnim];
	LTRotation qPrevious, qCurrent, qBase;
	LTVector vPrevious, vCurrent, vBase;

	GetCurrentKey(iAnim, iNode, TimeRef.m_Prev.m_iFrame, vPrevious, qPrevious);
	GetCurrentKey(iAnim, iNode, 0, vBase, qBase);
	qPrevious = ~qBase * qPrevious;
	vPrevious -= vBase;

	GetPreviousKey(iAnim, iNode, TimeRef.m_Cur.m_iFrame, vCurrent, qCurrent);
	GetPreviousKey(iAnim, iNode, 0, vBase, qBase);
	qCurrent = ~qBase * qCurrent;
	vCurrent -= vBase;

	outQuat.Slerp(qPrevious, qCurrent, TimeRef.m_Percent);
	outVec = vPrevious + (vCurrent - vPrevious) * TimeRef.m_Percent;
}


void TransformMaker::BlendTransform(uint32 iAnim, uint32 iNode, LTRotation &outQuat,
									LTVector &outVec)
{
	LTRotation qTransform;
	LTVector vTransform;
	float fPercent = m_pModel->GetWeightSet(m_Anims[iAnim].m_iWeightSet)->m_Weights[iNode];

	if(fPercent != 0.0f)
	{
		if(fPercent == 2.0f)
		{
			InitTransformAdditive(iAnim, iNode, qTransform, vTransform);
			outQuat = outQuat * qTransform;
			outVec = vTransform + outVec;
		}
		else
		{
			InitTransform(iAnim, iNode, qTransform, vTransform);
			LTRotation qOriginal(outQuat);
			outQuat.Slerp(qOriginal, qTransform, fPercent);
			outVec = (vTransform - outVec) * fPercent + outVec;
		}
	}
}


template <bool bVisitChildren>
void TransformMaker::Recurse(uint32 iNode, LTMatrix *pParentT)
{
	ModelNode *pNode = m_pModel->GetNode(iNode);
	LTMatrix *pMyGlobal = &m_pOutput[iNode];
	*pMyGlobal = *pParentT;

	switch(pNode->m_EvalState)
	{
	case ModelNode::kEval:
		if(m_pModel->GetRootNode()->GetNodeIndex() != iNode)
		{
			LTVector vTrans;
			LTRotation qRot;
			InitTransform(0, iNode, qRot, vTrans);
			for(uint32 i = 1; i < m_nAnims; ++i)
				BlendTransform(i, iNode, qRot, vTrans);

			LTMatrix mLocal;
			qRot.ConvertToMatrix(mLocal);
			if(pNode->m_Flags & MNODE_ROTATIONONLY)
				mLocal.SetTranslation(pNode->m_LocalTransform.m_vPos);
			else
				mLocal.SetTranslation(vTrans);

			*pMyGlobal = *pMyGlobal * mLocal;
		}
		pNode->m_EvalState = ModelNode::kDone;
		break;

	case ModelNode::kDone:
		*pMyGlobal = *m_pModel->GetTransform(pNode->GetNodeIndex());
		break;
	}

	if(bVisitChildren)
	{
		uint32 i = 0;
		while(i < pNode->NumChildren())
		{
			Recurse<true>(pNode->m_Children[i]->GetNodeIndex(), pMyGlobal);
			++i;
		}
	}
}
