// ------------------------------------------------------------------------
// model.cpp
// implementation details of models
// ------------------------------------------------------------------------
#include "bdefs.h"
#include "model.h"
#include "model_ops.h"
#include "transformmaker.h"

#include <set>
#include "resourceextensions.h"

#pragma warning (disable:4786)

#define MAX_SKELETON_NODES	256
#define NUM_RADIUS_TWEENS	25
#define DEFAULT_MODEL_VIS_RADIUS	50.0f

#define DEFAULT_MODEL_AMBIENT_LIGHT	0.25f
#define DEFAULT_MODEL_DIR_LIGHT		0.75f


// ------------------------------------------------------------------------
// globals, and console vars 
// ------------------------------------------------------------------------

// Used so we can track if the filename is allocated or not.
static char *g_pNoModelFilename = "";
float g_CV_DefaultDrawIndexedDist = 500.0f;


// Global value to track model memory usage
unsigned long g_ModelMemory = 0;

// ------------------------------------------------------------------------
// File scope classes 
// ------------------------------------------------------------------------


// Used in ParseCommandString.
class SimpleFloatVar
{
public:
	char	*m_pName;
	float	*m_pVal;
};


class TransformMap
{
public:
				TransformMap() {}

				TransformMap(ModelNode *pNode, uint32 transform)
				{
					m_ScratchData = pNode->GetScratchData();
					m_OldTransform = m_NewTransform = transform;
				}

	uint32		m_ScratchData;
	uint32		m_OldTransform;
	uint32		m_NewTransform;
};


// ------------------------------------------------------------------------ //
// Helpers.
// ------------------------------------------------------------------------ //

static TransformMap* FindTransformMapByOldIndex(CMoArray<TransformMap> &tMap, uint32 index)
{
	uint32 i;
	for(i=0; i < tMap.GetSize(); i++)
	{
		if(tMap[i].m_OldTransform == index)
			return &tMap[i];
	}
	return LTNULL;
}

// Applies pMat to pRoot and adjusts pRoot's children so they end up the same as they were.
static void ApplyMatrixToKeyframes(AnimNode *pRoot, const LTMatrix *pTransform, uint32 iKey)
{
	LTMatrix outMat, myRot;
	uint32 i;
	AnimNode *pChild;
	LTVector right, up, forward, pos;
	NodeKeyFrame *pKeyframe;

	// Apply it to the root.
	pRoot->m_KeyFrames[iKey].m_Quaternion.ConvertToMatrix(myRot);
	MatMul(&outMat, pTransform, &myRot);
	pRoot->m_KeyFrames[iKey].m_Quaternion.ConvertFromMatrix(outMat);

	for(i=0; i < pRoot->m_pNode->NumChildren(); i++)
	{
		pChild = pRoot->m_Children[i];
		pKeyframe = &pChild->m_KeyFrames[iKey];

		pKeyframe->m_Quaternion.ConvertToMatrix(myRot);
		MatMul(&outMat, pTransform, &myRot);
		pKeyframe->m_Quaternion.ConvertFromMatrix(outMat);

		Mat_GetBasisVectors(myRot, right, up, forward);
		pos.Init();
		pos += right * pKeyframe->m_Translation.x;
		pos += up * pKeyframe->m_Translation.y;
		pos += forward * pKeyframe->m_Translation.z;

		Mat_GetBasisVectors(outMat, right, up, forward);
		pKeyframe->m_Translation.x = right.Dot(pos);
		pKeyframe->m_Translation.y = up.Dot(pos);
		pKeyframe->m_Translation.z = forward.Dot(pos);
	}
}


static bool CreateDummyAnimNodes(Model *pModel, ModelAnim *pAnim, 
	ModelNode *pNode, AnimNode *pAnimNode, AnimNode *pParentAnimNode)
{
	uint32 i;
	AnimNode *pNewNode;

	pAnimNode->m_pNode = pNode;
	pAnimNode->m_pParentNode = pParentAnimNode;
	
	pAnimNode->m_KeyFrames.SetSize(1);
	pAnimNode->m_KeyFrames[0].m_Translation.Init();
	pAnimNode->m_KeyFrames[0].m_Quaternion.Init();

	for(i=0; i < pNode->NumChildren(); i++)
	{
		pNewNode = new AnimNode(pAnim, pAnimNode);
		pAnimNode->m_Children.Append(pNewNode);

		if(!CreateDummyAnimNodes(pModel, pAnim, pNode->m_Children[i], 
			pNewNode, pAnimNode))
		{
			return false;
		}
	}

	return true;
}


static void _ChangeVertexWeightReferences(Model *pModel, 
	PieceLOD *pPiece, 
	uint32 iVert,
	uint32 iReplaceWith)
{
	uint32 iNode;
	
	for(iNode=0; iNode < pModel->NumNodes(); iNode++)
	{
		pModel->GetNode(iNode)->ChangeVertexReferences(pPiece, iVert, iReplaceWith);		
	}
}


bool VerifyChildModel_R(ModelNode *pParentNode, ModelNode *pChildNode, ModelNode* &pErrNode)
{
	uint32 i;

	if(pParentNode->NumChildren() != pChildNode->NumChildren())
	{
		pErrNode = pParentNode;
		return false;
	}

	for(i=0; i < pParentNode->NumChildren(); i++)
	{
		if(!VerifyChildModel_R(pParentNode->GetChild(i), pChildNode->GetChild(i), pErrNode))
			return false;
	}

	return true;
}



// ------------------------------------------------------------------------ //
// Exposed helpers.
// ------------------------------------------------------------------------ //

// ------------------------------------------------------------------------ //
// AnimTimeRef.
// ------------------------------------------------------------------------ //

AnimTimeRef::AnimTimeRef(Model* pModel, const FrameLocator& Frame) :
	m_pModel(pModel),
	m_Prev(Frame),
	m_Cur(Frame),
	m_Percent(0.0f),
	m_iWeightSet(INVALID_MODEL_WEIGHTSET)
{
}

bool AnimTimeRef::IsValid()
{
	return m_pModel && 
		m_Prev.m_iAnim < m_pModel->m_Anims && 
		m_Cur.m_iAnim < m_pModel->m_Anims &&
		m_Prev.m_iFrame < m_pModel->GetAnim(m_Prev.m_iAnim)->m_KeyFrames &&
		m_Cur.m_iFrame < m_pModel->GetAnim(m_Cur.m_iAnim)->m_KeyFrames &&
		m_Percent >= 0.0f && m_Percent <= 1.0f;
}

// ------------------------------------------------------------------------ //
// NewVertexWeight.
// ------------------------------------------------------------------------ //

NewVertexWeight::NewVertexWeight()
{
	m_Vec[0] = m_Vec[1] = m_Vec[2] = m_Vec[3] = 0.0f;
	m_iNode = 0;
}


// ------------------------------------------------------------------------ //
// ModelVert.
// ------------------------------------------------------------------------ //

ModelVert::ModelVert()
{
	m_Weights = LTNULL;
	m_nWeights = 0;
	m_Vec.Init();
	m_Normal.Init();
}


// ------------------------------------------------------------------------ //
// ChildModel.
// ------------------------------------------------------------------------ //

CNodeMap::CNodeMap() :
	m_nNumNodes(0),
	m_pNodes(LTNULL)
{
}

CNodeMap::~CNodeMap()
{
	Term();
}

ChildInfo::ChildInfo()
{
	m_bEmbedded = false;
	m_AnimOffset = 0;
	m_pModel = LTNULL;
	m_pParentModel = LTNULL;
}

ChildInfo::~ChildInfo()
{
}

bool CNodeMap::Init(Model *pParentModel, Model *pChildModel)
{
	uint32 i;
	ModelNode *pNode;

	Term();

	if(!pParentModel)
		return false;

	m_nNumNodes = pParentModel->NumNodes();
#line 185
	LT_MEM_TRACK_ALLOC(m_pNodes = new uint32[m_nNumNodes], LT_MEM_TYPE_MODEL);
#line 594
	if(!m_pNodes)
	{
		Term();
		return false;
	}

	if(!pChildModel)
	{
		for(i=0; i < m_nNumNodes; i++)
			m_pNodes[i] = (uint32)-1;

		return true;
	}

	for(i=0; i < m_nNumNodes; i++)
	{
		const char *pName = pParentModel->GetNode(i)->GetName();
		pNode = pChildModel->FindNode(pName);
		if(pNode)
			m_pNodes[i] = pNode->m_NodeIndex;
		else
			m_pNodes[i] = (uint32)-1;
	}

	return true;
}


// ------------------------------------------------------------------------ //
// AnimKeyFrame.
// ------------------------------------------------------------------------ //

AnimKeyFrame::AnimKeyFrame()
{
	m_Time = 0;
	m_pString = LTNULL;
}

AnimKeyFrame::~AnimKeyFrame()
{
	delete [] m_pString;
}

AnimKeyFrame::AnimKeyFrame(const AnimKeyFrame &Other) :
	m_Time(Other.m_Time),
	m_pString(LTNULL)
{
	SetString(Other.GetString());
}

AnimKeyFrame& AnimKeyFrame::operator=(const AnimKeyFrame &Other)
{
	m_Time = Other.m_Time;
	SetString(Other.GetString());
	return *this;
}

bool AnimKeyFrame::SetString(const char *pszString)
{
	delete [] m_pString;
	m_pString = LTNULL;
	if(pszString && pszString[0])
	{
		m_pString = LTStrDup(pszString);
	}
	return true;
}

const char* AnimKeyFrame::GetString() const
{
	return m_pString ? m_pString : "";
}


// ------------------------------------------------------------------------ //
// AnimNode.
// 
// ------------------------------------------------------------------------ //

// ------------------------------------------------------------------------
// Constructor
// ------------------------------------------------------------------------
AnimNode::AnimNode()
	: m_nVertexAnimTarget(0)
{
	Clear();
}

AnimNode::AnimNode(ModelAnim *pAnim, AnimNode *pParent)
{
	Clear();
	m_pAnim = pAnim;
	m_nVertexAnimTarget = 0;
	m_pParentNode = pParent;
}

AnimNode::~AnimNode()
{
	Term();
}

void AnimNode::Clear()
{
	m_pAnim = LTNULL;
	m_pParentNode = LTNULL;
	m_pNode = LTNULL;
	m_KeyFrames = CMoArray<NodeKeyFrame, NoCache>(0);
}

void AnimNode::Term()
{
	m_KeyFrames.Term();
	DeleteAndClearArray(m_Children);
}


void AnimNode::SetAnim(ModelAnim *pAnim)
{
	m_pAnim = pAnim;
}


AnimNode* AnimNode::AllocateSameKind(ModelAnim *pAnim, AnimNode *pParent)
{
	return new AnimNode(pAnim, pParent);
}


bool AnimNode::FillAnimNodeList(uint32 &curNodeIndex)
{
	unsigned long i;

	if(!m_pAnim->m_AnimNodes || curNodeIndex >= GetModel()->NumNodes())
	{
#line 359
		ASSERT(false);
#line 710
		return false;
	}

	m_pAnim->m_AnimNodes[curNodeIndex] = this;
	++curNodeIndex;

	for(i=0; i < NumChildren(); i++)
	{
		if(!m_Children[i]->FillAnimNodeList(curNodeIndex))
			return false;
	}

	return true;
}


bool AnimNode::SetNodePointers(ModelNode *pNode)
{
	uint32 i;

	m_pNode = pNode;

	if(m_Children.GetSize() != pNode->m_Children.GetSize())
	{
#line 382
		ASSERT(false);
		return false;
	}

	for(i=0; i < m_Children; i++)
	{
		m_Children[i]->SetNodePointers(pNode->m_Children[i]);
	}

	return true;
}


Model* AnimNode::GetModel()
{
	return m_pAnim->GetModel();
}


//determines if two values differ by no more than the tolerance (our name, taken from EditBrush.cpp)
bool IsNearlyEqual(float fValue1, float fValue2, float fTolerance)
{
	return (float)fabs(fValue1 - fValue2) <= fTolerance;
}

bool AnimNode::IsKeyFrameRedundant(uint32 iKeyFrame, uint32 iPrev, uint32 iNext,
	float fPercent, float fPositionTolerance, float fRotationTolerance)
{
	const LTRigidTransform Prev(m_KeyFrames[iPrev].m_Translation, m_KeyFrames[iPrev].m_Quaternion);
	const LTRigidTransform Next(m_KeyFrames[iNext].m_Translation, m_KeyFrames[iNext].m_Quaternion);

	LTRigidTransform Interpolated;
	Interpolated.Interpolate(Prev, Next, fPercent);
	if (!m_KeyFrames[iKeyFrame].m_Translation.NearlyEquals(Interpolated.m_vPos, fPositionTolerance))
		return false;

	for (uint32 i = 0; i < 4; ++i)
	{
		if (!IsNearlyEqual(m_KeyFrames[iKeyFrame].m_Quaternion.m_Quat[i], Interpolated.m_rRot.m_Quat[i], fRotationTolerance))
			return false;
	}

	for (uint32 i = 0; i < NumChildren(); ++i)
	{
		if (!m_Children[i]->IsKeyFrameRedundant(iKeyFrame, iPrev, iNext,
			fPercent, fPositionTolerance, fRotationTolerance))
			return false;
	}
	return true;
}

bool AnimNode::RemoveKeyFrame(uint32 iKeyFrame)
{
	uint32 i;

#line 403
	ASSERT(iKeyFrame < NumKeyFrames());
#line 760

	// Slide our keyframes back one.
	m_KeyFrames.Remove(iKeyFrame);

	// Recurse.
	for(i=0; i < m_Children; i++)
	{
		if(!m_Children[i]->RemoveKeyFrame(iKeyFrame))
			return false;
	}

	return true;
}


uint32 AnimNode::NumKeyFrames()
{
	return m_pAnim->NumKeyFrames();
}


// ---------------------------------------------------------------------------
// GetVertexAnimMemSize();
// returns the total memory (in bytes) size of the vertex animation held in 
// in this node.
// return 0 if there's nothing.
// ---------------------------------------------------------------------------
int		AnimNode::GetVertexAnimMemSize()         
{
	int size =0;
	
	// quick check to see if this is a vertex anim node.
	if( m_nVertexAnimTarget == 0 )
		return 0 ;

	return size ;
}

bool AnimNode::CopyKeyFrame(uint32 iKeyFrame, AnimNode *pDest)
{
	uint32 i;
	AnimNode *pNewChild;


	if(iKeyFrame >= NumKeyFrames())
	{
#line 429
		ASSERT(false);
		return false;
	}


	// Add the keyframe.
#line 435
	ASSERT(!pDest->m_KeyFrames);
	pDest->m_KeyFrames.SetSize(1);
	if(!pDest->m_KeyFrames)
		return false;

	pDest->m_KeyFrames[0] = m_KeyFrames[iKeyFrame];

	// Recurse.
	for(i=0; i < m_Children; i++)
	{
		pNewChild = AllocateSameKind(m_pAnim, pDest);
		if(!pNewChild)
			return false;

		if(!m_Children[i]->CopyKeyFrame(iKeyFrame, pNewChild) || !pDest->m_Children.Append(pNewChild))
		{
			delete pNewChild;
			return false;
		}
	}

	return true;
}


bool AnimNode::PasteKeyFrame(AnimNode *pSrc, uint32 iBefore)
{
	uint32 i;


	// Make sure we're compatible.
	if(!pSrc->m_KeyFrames || pSrc->m_Children.GetSize() != m_Children.GetSize())
		return false;

	//clamp the position to insert to the number of keys
	uint32 nPasteLocation = LTMIN(iBefore, m_KeyFrames.GetSize());

	// Add to the keyframe array.
	m_KeyFrames.Insert(nPasteLocation, pSrc->m_KeyFrames[0]);

	// Recurse.
	for(i=0; i < m_Children; i++)
	{
		if(!m_Children[i]->PasteKeyFrame(pSrc->m_Children[i], iBefore))
			return false;
	}

	return true;
}

NodeKeyFrame *AnimNode::GetKeyFrame( uint32 time )
{
	/*
	if time is greater than or equal to last-kf and less then last-kf +1 then 
	return last-kf 
	else if time greater or equal to last-kf +1
		while
			if time is equal or greater then last-kf +1 and less then last-kf +2 then 
			last-kf = last-kf +1 
			return last-kf ;
	else if time less then last-kf 
		set last-kf = 0 ;
		search forward for proximate key.
 

// naive search for keyf.
	uint32 cur_key=1;
	uint32 size = m_KeyFrames.GetSize();

	if( size >= 2)
	{
		NodeKeyFrame *pNKF0 = m_KeyFrames[0];
		
		while(cur_key<= (size-1))
		{
			NodeKeyFrame *pNKF1 = m_KeyFrames[cur_key];

			if( pNKF0->m_Time >= time && pNKF1->m_Time < time )
				break;
			else
			{
				cur_key++ ;
				pNKF0 = pNKF1 ;
				pNKF1 = m_KeyFrames[ cur_key ] ;
			}
		}

		return pNKF0;
	}
 */
	
	return NULL ;
}

// ------------------------------------------------------------------------ //
// ModelAnim functions.
// ------------------------------------------------------------------------ //

ModelAnim::ModelAnim(Model *pModel)
{
	m_pModel = pModel;
	m_AnimNodes = LTNULL;
	m_ModelEditWeightSet = INVALID_MODEL_WEIGHTSET;
	m_InterpolationMS = 200;
	m_vDims.Init(128.0f, 16.0f, 16.0f);
	m_vTranslation.Init();
	m_vRotation.Init();
	m_fVisRadius = 50.0f;

	m_pRootNode = &m_DefaultRootNode;
	m_pRootNode->SetAnim(this);
}


ModelAnim::~ModelAnim()
{
	Term();
}


void ModelAnim::Term()
{
	if(m_AnimNodes)
	{
		delete [] m_AnimNodes;
		m_AnimNodes = LTNULL;
	}

	m_KeyFrames.Term();
	m_DefaultRootNode.Term();
	DeleteRootNode();
}


void ModelAnim::SetRootNode(AnimNode *pNode)
{
	DeleteRootNode();

	m_pRootNode = pNode;
}


void ModelAnim::SetModel(Model *pModel)
{
	m_pModel = pModel;

	// Resetup the AnimNode's ModelNode pointers.
	GetRootNode()->SetNodePointers(m_pModel->GetRootNode());
}


ModelAnim* ModelAnim::AllocateSameKind(Model *pModel)
{
	return new ModelAnim(pModel);
}


void ModelAnim::DeleteRootNode()
{
	if(m_pRootNode && m_pRootNode != &m_DefaultRootNode)
	{
		delete m_pRootNode;
	}

	m_pRootNode = &m_DefaultRootNode;
}


bool ModelAnim::PrecalcNodeLists(bool bRebuild)
{
	uint32 curNodeIndex;

	if(!bRebuild && m_AnimNodes)
		return true;

	if(m_AnimNodes)
	{
		delete [] m_AnimNodes;
	}

	m_AnimNodes = new AnimNode*[m_pModel->NumNodes()];
	if(!m_AnimNodes)
		return false;

	curNodeIndex = 0;
	return GetRootNode()->FillAnimNodeList(curNodeIndex);
}


ModelAnim* ModelAnim::CopyKeyFrame(uint32 iKeyFrame)
{
	ModelAnim *pRet;

	pRet = LTNULL;

	if(iKeyFrame >= NumKeyFrames())
	{
#line 619
		ASSERT(false);
		goto Error;
	}

	pRet = AllocateSameKind(m_pModel);
	if(!pRet)
		goto Error;

	// Copy our keyframe.
	if(!pRet->m_KeyFrames.Append(m_KeyFrames[iKeyFrame]))
	{
		goto Error;
	}

	// Recursively add keyframes.
	pRet->SetRootNode(GetRootNode()->AllocateSameKind(pRet, LTNULL)); // So it's the same class..
	if(!GetRootNode()->CopyKeyFrame(iKeyFrame, pRet->GetRootNode()))
		goto Error;

	return pRet;

// Errors go here.
Error:;

	if(pRet)
		delete pRet;

	return LTNULL;
}


bool ModelAnim::PasteKeyFrame(ModelAnim *pFrame, uint32 iBefore)
{
	if(!pFrame || pFrame->NumKeyFrames() == 0)
		return false;

	if(!GetRootNode()->PasteKeyFrame(pFrame->GetRootNode(), iBefore))
		return false;

	uint32 nPasteLocation = LTMIN(iBefore, m_KeyFrames.GetSize());

	// NOTE: it MUST do this last so the AnimNodes have a correct keyframe count
	// while they do their paste.
	if(!m_KeyFrames.Insert(nPasteLocation, pFrame->m_KeyFrames[0]))
		return false;
	
	return true;
}


ModelAnim* ModelAnim::CutKeyFrame(uint32 iKeyFrame)
{
	ModelAnim *pRet;

	pRet = CopyKeyFrame(iKeyFrame);
	if(pRet)
	{
		if(RemoveKeyFrame(iKeyFrame))
		{
			return pRet;
		}
		else
		{
			delete pRet;
		}
	}

	return false;
}


void ModelAnim::RemoveRedundantKeyFrames(float fPositionTolerance, float fRotationTolerance)
{
	if (NumKeyFrames() < 3)
		return;

	for (uint32 i = 1; i < NumKeyFrames() - 1; ++i)
	{
		if (!LTStrEmpty(m_KeyFrames[i].GetString()))
			continue;

		const uint32 iPrev = i - 1;
		const uint32 iNext = iPrev + 2;
		const uint32 nPrevTime = m_KeyFrames[iPrev].m_Time;
		const uint32 nTime = m_KeyFrames[i].m_Time;
		const uint32 nNextTime = m_KeyFrames[iNext].m_Time;
		const float fPercent = float(nTime - nPrevTime) / float(nNextTime - nPrevTime);
		if (GetRootNode()->IsKeyFrameRedundant(i, iPrev, iNext, fPercent,
			fPositionTolerance, fRotationTolerance))
			RemoveKeyFrame(i);
	}
}

bool ModelAnim::RemoveKeyFrame(uint32 iKeyFrame)
{
	uint32 i, nShortenedBy;

	// there must be at least two keyframes in an animation
	if(m_KeyFrames.GetSize() <= 2)
	{
		return false;
	}

	// if it's the first or last frame, adjust the animation time
	if(iKeyFrame == 0)
	{
		nShortenedBy = m_KeyFrames[1].m_Time;
		for(i = 1; i < m_KeyFrames; i++)
		{
			m_KeyFrames[i].m_Time -= nShortenedBy;
		}
	}
	
	// now remove the actual translation and rotation keyframe from each model node
	if(!GetRootNode()->RemoveKeyFrame(iKeyFrame))
		return false;

	// Remove it from our list of keyframes.
	// This MUST come last so the AnimNodes have a correct keyframe count while
	// they remove their keyframes.
	m_KeyFrames.Remove(iKeyFrame);

	return true;
}

uint32 ModelAnim::GetAnimTime()
{
	if(m_KeyFrames.GetSize() > 0)
		return m_KeyFrames.Last().m_Time;
	else
		return 0;
}


bool ModelAnim::CopyAnimNode(AnimNode* pDest, const CNodeMap& NodeMap, ModelAnim* pSrc)
{
#line 842
	ASSERT( !pDest->m_KeyFrames );
#line 1151
	const uint32 nKeyFrames = pSrc->NumKeyFrames();
	if (!pDest->m_KeyFrames.SetSize(nKeyFrames))
		return false;

	if (NodeMap.IsNodeValid(pDest->m_pNode->GetNodeIndex()))
	{
		AnimNode* pSrcNode = pSrc->m_AnimNodes[NodeMap.GetMappedNode(pDest->m_pNode->GetNodeIndex())];
		for (uint32 nCurrFrame = 0; nCurrFrame < nKeyFrames; nCurrFrame++)
		{
			pDest->m_KeyFrames[nCurrFrame] = pSrcNode->m_KeyFrames[nCurrFrame];
		}
	}
	else
	{
		for (uint32 nCurrFrame = 0; nCurrFrame < nKeyFrames; nCurrFrame++)
		{
			pDest->m_KeyFrames[nCurrFrame].m_Time = pSrc->m_KeyFrames[nCurrFrame].m_Time;
			pDest->m_KeyFrames[nCurrFrame].m_Translation = pDest->m_pNode->GetLocalTranslation();
			pDest->m_KeyFrames[nCurrFrame].m_Quaternion = pDest->m_pNode->GetLocalRotation();
		}
	}

	// recurse through children
	if (!pDest->m_Children.SetSizeInit(pDest->m_pNode->NumChildren(), LTNULL))
		return false;

	for (uint32 nCurrChild = 0; nCurrChild < pDest->m_pNode->NumChildren(); nCurrChild++)
	{
		AnimNode* pChild = new AnimNode(pDest->GetAnim(), pDest);
		if (!pChild)
			return false;

		pChild->m_pNode = pDest->m_pNode->m_Children[nCurrChild];

		if (!CopyAnimNode(pChild, NodeMap, pSrc))
		{
			delete pChild;
			DeleteAndClearArray(pDest->m_Children);
			return false;
		}

		pDest->m_Children[nCurrChild] = pChild;
	}

	return true;
}


bool ModelAnim::CopyAnim(ModelAnim* pSrc, const CNodeMap& NodeMap)
{
	Term();

	if (!pSrc)
		return false;

	m_Name = pSrc->m_Name;
	m_fVisRadius = pSrc->m_fVisRadius;
	m_vDims = pSrc->m_vDims;
	m_vTranslation = pSrc->m_vTranslation;
	m_vRotation = pSrc->m_vRotation;
	m_ModelEditWeightSet = pSrc->m_ModelEditWeightSet;
	m_InterpolationMS = pSrc->m_InterpolationMS;

	// copy keyframes
	const uint32 nKeyFrames = pSrc->m_KeyFrames.GetSize();
	if (!m_KeyFrames.SetSize(nKeyFrames))
	{
		Term();
		return false;
	}

	for (uint32 nCurrKeyFrame = 0; nCurrKeyFrame < nKeyFrames; nCurrKeyFrame++)
	{
		AnimKeyFrame& DestKeyFrame = m_KeyFrames[nCurrKeyFrame];
		const AnimKeyFrame& SrcKeyFrame = pSrc->m_KeyFrames[nCurrKeyFrame];
		DestKeyFrame.m_Time = SrcKeyFrame.m_Time;
		if (!DestKeyFrame.SetString(SrcKeyFrame.GetString()))
		{
			Term();
			return false;
		}
	}

	// copy the transform tree
	GetRootNode()->m_pNode = m_pModel->GetRootNode();
	if (!CopyAnimNode(GetRootNode(), NodeMap, pSrc))
	{
		Term();
		return false;
	}

	if (!PrecalcNodeLists())
	{
		Term();
		return false;
	}

	return true;
}



// ------------------------------------------------------------------------ //
// AnimInfo.
// ------------------------------------------------------------------------ //

AnimInfo::AnimInfo()
{
	m_pAnim = LTNULL;
	m_pChildInfo = LTNULL;
}
		
		
Model* AnimInfo::GetAnimOwner()
{
	if(m_pChildInfo->m_pModel == m_pAnim->GetModel())
	{
		return m_pChildInfo->m_pModel;
	}
	else
	{
#line 971
		ASSERT(false);
#line 1247
		return LTNULL;
	}
}



// ------------------------------------------------------------------------ //
// ModelNode.
// ------------------------------------------------------------------------ //

ModelNode::ModelNode()
{
	Clear();
	m_pModel = LTNULL;
	m_ScratchData = 0;
}

ModelNode::ModelNode(Model *pModel)
{
	Clear();
	m_pModel = pModel;
	m_ScratchData = 0;
}

ModelNode::~ModelNode()
{
	Term();
}


void ModelNode::Term()
{
	DeleteAndClearArray(m_Children);
	Clear();
}


void ModelNode::Clear()
{
	m_NodeIndex = 0;
	m_Flags = 0;
	m_mGlobalTransform.Identity();
	m_mInvGlobalTransform.Identity();
	m_EvalState = kIgnore ;
	m_LocalTransform.m_vPos.Init();
	m_LocalTransform.m_rRot.Identity();
}


void ModelNode::SetModel(Model *pModel)
{
	uint32 i;


	m_pModel = pModel;

	for(i=0; i < NumChildren(); i++)
	{
		GetChild(i)->SetModel(pModel);
	}
}


uint32 ModelNode::CalcNumNodes()
{
	int total;
	unsigned long i;

	total = 1;
	for(i=0; i < NumChildren(); i++)
	{
		total += m_Children[i]->CalcNumNodes();
	}

	return total;
}


bool ModelNode::FillNodeList(uint32 &curNodeIndex)
{
	unsigned long i;

	if(curNodeIndex >= m_pModel->m_FlatNodeList.GetSize())
		return false;

	m_NodeIndex = (unsigned short)curNodeIndex;
	m_pModel->m_FlatNodeList[curNodeIndex] = this;
	++curNodeIndex;

	for(i=0; i < NumChildren(); i++)
	{
		if(!m_Children[i]->FillNodeList(curNodeIndex))
			return false;
	}

	return true;
}


void ModelNode::SetParent_R(uint32 iParent)
{
	uint32 i;

	m_iParentNode = iParent;
	
	for(i=0; i < NumChildren(); i++)
	{
		GetChild(i)->SetParent_R(m_NodeIndex);
	}
}


void ModelNode::SetBaseTransform(const LTMatrix &localMat, const LTMatrix &parentGlobalMat)
{
	m_mGlobalTransform = localMat;
	m_mInvGlobalTransform = ~localMat;

	LTMatrix local = parentGlobalMat * localMat;
	local.GetTranslation(m_LocalTransform.m_vPos);
	m_LocalTransform.m_rRot.ConvertFromMatrix(local);
}



// ------------------------------------------------------------------------ //
// PieceLOD.
// ------------------------------------------------------------------------ //

PieceLOD::PieceLOD(Model *pModel)
{					 
	Init(pModel);
}


PieceLOD::PieceLOD()
{					 
	Init(LTNULL);
}


void PieceLOD::Init(Model *pModel)
{
	m_pModel= pModel;
	m_nMaterialIndex = 0;
	m_bTranslucent = false;
	m_bCastShadow = true;
}

PieceLOD::~PieceLOD()
{	
	m_Tris.Term();
	m_Verts.Term();
}

// copy the material info from another piece lod
bool PieceLOD::SetMaterialInfo( const PieceLOD& sourceLOD )
{
	m_nMaterialIndex = sourceLOD.m_nMaterialIndex;
	return true;
}

// ------------------------------------------------------------------------
// CalcUsedNodeList()
// Generate a list of nodes used by this geometry. These nodes must be the 
// most distal nodes in the hierarchy. These distal or the leaves in the sub
// tree used by the geometry is all we need to form an evaluation path between
// the root and the leaf.
// ------------------------------------------------------------------------
void PieceLOD::CalcUsedNodeList()
{
	uint32 iVert, iWeight ;
	ModelVert *pVert ;

	std::set<uint32>			node_set ;

	for(iVert=0; iVert < m_Verts; iVert++)
	{
		pVert = &m_Verts[iVert];

		for(iWeight=0; iWeight < pVert->m_nWeights; iWeight++)
			node_set.insert(pVert->m_Weights[iWeight].m_iNode);
	}

	std::set<uint32>::iterator set_it = node_set.begin() ;
	
	// create set of terminal nodes for finding paths.
	for( ; set_it != node_set.end() ; set_it++ )
	{
		uint32 iNode  = *set_it ;
		ModelNode *pModelNode = m_pModel->GetNode(iNode);
	
		// check if children are in the set.
		// if none of the children are in the set, add the node to the final list.
		uint32 nChildren = pModelNode->m_Children.GetSize();
		uint32 iChild ;
		bool   IsTerminalNode = true ;
		for( iChild = 0 ; iChild < nChildren ; iChild++ )
		{		
			// if we find a child that is in the set, quit the search.
			if( node_set.find( pModelNode->m_Children[iChild]->m_NodeIndex ) != node_set.end() )
			{	
				IsTerminalNode = false  ;
				continue ;
			}
		}
		
		// if all the children didn't have a parent in the mesh's bone list, add this node
		// as a terminal node.
		if(IsTerminalNode)
		{
			m_UsedNodeList.push_back(*set_it);	
		}
	}	
}

// ------------------------------------------------------------------------ //
// ModelPiece.
// ------------------------------------------------------------------------ //

ModelPiece::ModelPiece(Model *pModel)
{
	m_pModel = pModel;
}


ModelPiece::~ModelPiece()
{
	Term();
}


void ModelPiece::Term()
{
	m_LODs.Term();
}


// ------------------------------------------------------------------------
// AddNullLOD
// adds a new LOD that has no associated shape. For more info see AddLOD
//
// return 1 on success, 0 on fail.
// it will fail if at_dist is < 0
// ------------------------------------------------------------------------
uint32 ModelPiece::AddNullLOD(float at_dist, bool append_only )
{
	PieceLOD LOD(GetModel());
	LOD.SetName("NULL");

	return AddLOD(LOD, at_dist, append_only);
}


// ------------------------------------------------------------------------
// AddLOD
// puts the new lod at the distance specified, if the dist is beyond the last
// one, append it.
// if append_only is true (defaults to false) then the lod is appended no
// matter what the distance is (must call SortLODs() before use)
//
// return 1 on success, 0 on fail.
// it will fail if at_dist is < 0
// ------------------------------------------------------------------------
uint32 ModelPiece::AddLOD( PieceLOD &pPiece , float at_dist, bool append_only )
{
	if( at_dist < 0 ) 
		return 0;

	if( !append_only )
	{
		for( uint32 i = 0 ; i < m_LODDists.GetSize() ; ++i )
		{
			if(at_dist <= m_LODDists[i] )
			{  
				m_LODs.Insert(i, pPiece);
				m_LODDists.Insert(i,at_dist);
				return 1;
			}
		}
	}

	// ok then, append it to the end.
	PieceLOD lod ;
	m_LODs.Append(lod);
	m_LODs.Last() = pPiece ;
	m_LODDists.Append(at_dist);

	return 1;
}


// removes the specified LOD and slides higher LODs down
bool ModelPiece::RemoveLOD( uint32 iLOD )
{
	uint32 numLODs = m_LODs.GetSize();

	// only one remaining LOD or the specified LOD was out of range
	if( (numLODs <= 1) || (iLOD >= m_LODs.GetSize()) )
		return false;

#line 1258
	ASSERT( m_LODs.GetSize() == m_LODDists.GetSize() );
	m_LODs.Remove( iLOD );
	m_LODDists.Remove( iLOD );

	return true;
}


// sets the distance for the specified lod
// caller should call SortLODs after setting LOD distances to make
// sure that the lods are in the correct order
// returns false if the lod or dist aren't valid
bool ModelPiece::SetLODDist( uint32 lod, float dist )
{
	if( (dist < 0.0f) || (lod >= m_LODs.GetSize()) )
		return false;

	m_LODDists[lod] = dist;

	return true;
}


// sorts lod pieces by distance
bool ModelPiece::SortLODs( void )
{
	CMoArray<PieceLOD, NoCache>	sorted;
	CMoArray<float, NoCache> sortedDists; 

	for( uint32 i = 0; i < m_LODs.GetSize(); i++ )
	{
		bool inserted = false;
		float dist = m_LODDists[i];
#line 1291
		ASSERT( dist >= 0.0f );

		for( uint32 j = 0; j < sortedDists.GetSize(); j++ )
		{
			if( dist <= sortedDists[j] )
			{
				sorted.Insert( j, m_LODs[i] );
				sortedDists.Insert( j, dist );
				inserted = true;
				break;
			}
		}

		// append it to the end if not inserted
		if( !inserted )
		{
			PieceLOD lod;
			sorted.Append( lod );
			sorted.Last() = m_LODs[i];
			sortedDists.Append( dist );
		}
	}

	m_LODs.CopyArray( sorted );
	m_LODDists.CopyArray( sortedDists );

	return true;
}


// remap node indices to match the node indices of destModel
// returns false if matching nodes aren't found
bool PieceLOD::RemapNodeIndices( Model* destModel )
{
	uint32 numNodes, newIndex, i, j;
	bool retVal = true;

	numNodes = m_pModel->NumNodes();
#line 1328
	ASSERT( numNodes );

	// array mapping node indices in one model to those in the destination model
	uint32* mapping = new uint32[numNodes];

	for( i = 0; i < numNodes; i++ )
	{
		ModelNode* node = m_pModel->GetNode( i );
		const char* nodeName = node->GetName();

		// check for the matching node in the destination model
		if( destModel->FindNode( nodeName, &newIndex ) )
			mapping[i] = newIndex;		// good mapping found
		else
			mapping[i] = 0xffffffff;	// no mapping found
	}

	for( i = 0; retVal && (i < m_Verts); i++ )
	{
		for( j = 0; j < m_Verts[i].m_nWeights; j++ )
		{
			// remap the node index
			uint32& weightNode = m_Verts[i].m_Weights[j].m_iNode;
#line 1351
			ASSERT( weightNode < numNodes );
			weightNode = mapping[weightNode];

			// found a node that doesn't match any in the destination
			if( weightNode == 0xffffffff )
			{
				retVal = false;
				break;
			}
		}
	}

	delete [] mapping;

	return retVal;
}


// ------------------------------------------------------------------------ //
// WeightSet.
// ------------------------------------------------------------------------ //

WeightSet::WeightSet(Model *pModel)
{
	m_pModel = pModel;
}

WeightSet::~WeightSet()
{
	m_Weights.Term();
}

bool WeightSet::InitWeights(uint32 nWeights)
{
	return m_Weights.SetSizeInit(nWeights, 0.0f);
}


// ------------------------------------------------------------------------ //
// ModelSocket
// ------------------------------------------------------------------------ //

ModelSocket::ModelSocket()
{
	m_Transform.Init();
	m_iNode = 0;
	m_pAttachment = LTNULL;
}




// ------------------------------------------------------------------------ //
// Model functions.
// ------------------------------------------------------------------------ //

Model::Model()
{
	m_pFilename = g_pNoModelFilename;

	m_nTotalVerts = 0;
	m_RefCount = 0;
	m_FlatNodeList = LTNULL;
	m_Transforms = LTNULL;

	m_DefaultRootNode.SetModel(this);

	m_SelfChildModel.m_pParentModel = m_SelfChildModel.m_pModel = this;

	m_CompressionType  = 0;
	m_bExcludeGeom = false;
	m_fMinBoneWeight = 0.05f;
	m_fAdditiveVisibleRadius = 0.0f;

	m_ChildModels.push_back(&m_SelfChildModel);
}


Model::~Model()
{
#line 1605
	ASSERT(m_RefCount == 0);
#line 1810
	Term(true);
}
						  

void Model::Term(bool bDeleteChildModels)
{
	m_DefaultRootNode.Term();
	DeleteAndClearArray(m_Pieces);

	TermAnims();
	TermChildModels(bDeleteChildModels);
	DeleteAndClearArray(m_Sockets);
	DeleteAndClearArray(m_WeightSets);
	m_Transforms.Term();

	m_VertexWeights.Term();

	m_FlatNodeList.Term();

	FreeFilename();


	m_nTotalVerts = 0;
}


void Model::TermAnims()
{
	uint32 i;
	ModelAnim *pAnim;

	// Delete all the anims we own.
	for(i=0; i < m_Anims; i++)
	{
		pAnim = GetAnim(i);

		if(pAnim->GetModel() == this)
		{
			delete pAnim;
		}
	}

	m_Anims.Term();
}


void Model::TermChildModels(bool bDeleteChildModels)
{
	for (uint32 i = 1; i < m_ChildModels.size(); ++i)
	{
		ChildInfo* pChildModel = m_ChildModels[i];
		if (!pChildModel)
			continue;

		if (pChildModel->m_pModel)
		{
#line 1659
			LTASSERT(pChildModel->m_pModel != this, "Error: Multiple self referring child models");
#line 1935
			if (bDeleteChildModels && pChildModel->m_pModel->IsFreeable())
				delete pChildModel->m_pModel;
		}

		delete pChildModel;
	}

	m_ChildModels.resize(1);
}

bool Model::AddWeightSet(WeightSet *pSet)
{
	return m_WeightSets.Append(pSet) == LTTRUE;
}


void Model::RemoveWeightSet(uint32 index)
{
	if(index >= NumWeightSets())
	{
#line 1683
		ASSERT(false);
		return;
	}

	delete m_WeightSets[index];
	m_WeightSets.Remove(index);
}

// ------------------------------------------------------------------------
// PrecalcNodeLists( )
// returns false on fure anywhere in list below
// 1. resizes m_Transforms ; 
// 2. builds the flat node list
// 3. sets an offset value for every piece.
// 4. calls PrecalcNodeListys on all animation nodes.
// 5. finds the number of verts and num tris the model contains.
// ------------------------------------------------------------------------
bool Model::PrecalcNodeLists(bool bRebuild)
{
	uint32 i, curOffset;
	ModelAnim *pAnim;

	
	// BuildTransformList must be called first.
	if(!BuildTransformList(bRebuild) || !BuildFlatNodeList(bRebuild))
	{
		return false;
	}

	for(i=0; i < m_Anims; i++)
	{
		pAnim = GetAnim(i);

		if(pAnim->GetModel() == this)
		{
			if(!pAnim->PrecalcNodeLists(bRebuild))
				return false;
		}
	}

	m_nTotalVerts = CalcNumVerts();
	m_nTotalTris = CalcNumTris();
	MarkNodesUsedByPieces();
	return true;
}


bool Model::BuildTransformList(bool bRebuild)
{
	uint32 nNodes;

	if(!bRebuild && m_Transforms.GetSize() == GetRootNode()->CalcNumNodes())
		return true;

	m_Transforms.Term();


	nNodes = GetRootNode()->CalcNumNodes();
	if (!m_Transforms.SetSize(nNodes))
		return false;
	
	return true;
}


bool Model::BuildFlatNodeList(bool bRebuild)
{
	uint32 nNodes, curNodeIndex;


	if(!bRebuild && m_FlatNodeList.GetSize() == NumNodes())
		return true;
			
	m_FlatNodeList.Term();

	// Figure out how many there are.
	nNodes = NumNodes();
	if(!m_FlatNodeList.SetSizeInit(nNodes, LTNULL))
		return false;

	// Fill in the list.
	curNodeIndex = 0;
	if(!GetRootNode()->FillNodeList(curNodeIndex))
		return false;

	
	GetRootNode()->SetParent_R(NODEPARENT_NONE);
	return true;
}

void Model::ResetNodeEvalState()
{
	for( uint32 i = 0 ; i < m_FlatNodeList.GetSize() ; i++ )
	{
		m_FlatNodeList[i]->m_EvalState = ModelNode::kIgnore;
	}
}


void Model::SetupNodeEvalStateFromPieces(float lod_dist)
{
	uint32 iPiece, iParent ;
	ModelPiece *pPiece ;

	for( iPiece = 0 ; iPiece < NumPieces() ; iPiece++ )
	{
		pPiece = GetPiece(iPiece);
		if(!pPiece)
			continue;

		PieceLOD *pLOD = pPiece->GetLOD(lod_dist);
		if(!pLOD)
			continue;

		for( uint32 iNodeCnt = 0 ; iNodeCnt < pLOD->m_UsedNodeList.size() ; iNodeCnt++)
		{

			uint32 iNode = pLOD->m_UsedNodeList[ iNodeCnt ];
			m_FlatNodeList[ iNode ]->m_EvalState = ModelNode::kEval ;

			iParent = m_FlatNodeList[ iNode ]->m_iParentNode;
			
			while(iParent != NODEPARENT_NONE)
			{
				if( m_FlatNodeList[ iParent ]->m_EvalState != ModelNode::kEval  ) 
				{
					m_FlatNodeList[ iParent ]->m_EvalState = ModelNode::kEval ;
					iParent = m_FlatNodeList[ iParent ]->m_iParentNode ;
				}
				else
					break;	
			}
		}
	}
}

void Model::MarkNodesUsedByPieces()
{
	for(uint32 iPiece=0; iPiece < NumPieces(); iPiece++)
	{
		ModelPiece *pPiece = GetPiece(iPiece);
		if(pPiece)
		{
			for(uint32 iLOD=0; iLOD < pPiece->NumLODs(); iLOD++)
			{
				PieceLOD *pLOD = pPiece->GetLOD(iLOD);
				if(pLOD)
				{
					for(uint32 iNodeCnt=0; iNodeCnt < pLOD->m_UsedNodeList.size(); iNodeCnt++)
					{
						m_FlatNodeList[ pLOD->m_UsedNodeList[iNodeCnt] ]->m_ScratchData = 1;
					}
				}
			}
		}
	}
}

void Model::SetupNodeEvalStateFromUnusedNodes()
{
	for( uint32 i = 0 ; i < m_FlatNodeList.GetSize() ; i++ )
	{
		if(!m_FlatNodeList[i]->GetScratchData())
			m_FlatNodeList[i]->m_EvalState = ModelNode::kEval;
	}
}

void Model::SetupNodeEvalStateFromNode( uint32 iNode )
{
	if( m_FlatNodeList[ iNode ]->m_EvalState == ModelNode::kEval ) 
		return ;

	uint32 iParent ;
	m_FlatNodeList[ iNode ]->m_EvalState = ModelNode::kEval ;

	iParent = m_FlatNodeList[ iNode ]->m_iParentNode ;
	while(iParent != NODEPARENT_NONE)
	{
		// if the parent node hasn't been evaled or asked to be evaled, evaluate it.
		if( m_FlatNodeList[ iParent ]->m_EvalState == ModelNode::kIgnore )
		{
			m_FlatNodeList[ iParent ]->m_EvalState = ModelNode::kEval ;
			iParent = m_FlatNodeList[ iParent ]->m_iParentNode ;
		}
		else
			break;	
	}
}



ModelPiece* Model::FindPiece(const char *pName, uint32 *index)
{
	uint32 i;
	ModelPiece *pPiece;

	for(i=0; i < NumPieces(); i++)
	{
		pPiece = GetPiece(i);

		if(stricmp(pName, pPiece->GetName()) == 0)
		{
			if(index)
				*index = i;

			return pPiece;
		}
	}

	return LTNULL;
}


WeightSet* Model::FindWeightSet(const char *pName, uint32 *index)
{
	uint32 i;
	WeightSet *pSet;

	for(i=0; i < NumWeightSets(); i++)
	{
		pSet = GetWeightSet(i);

		if(stricmp(pName, pSet->GetName()) == 0)
		{
			if(index)
				*index = i;
			
			return pSet;
		}
	}

	return LTNULL;
}


ModelNode* Model::FindNode(const char *pName, uint32 *index)
{
	uint32 i;

	for(i=0; i < NumNodes(); i++)
	{
		if(LTStrIEquals(m_FlatNodeList[i]->GetName(), pName))
		{
			if(index)
				*index = i;
			
			return m_FlatNodeList[i];
		}
	}

	return LTNULL;
}


ModelNode* Model::FindParent(ModelNode *pNode, ModelNode *pRoot, uint32 *index)
{
	uint32 i;
	ModelNode *pTest;

	for(i=0; i < pRoot->NumChildren(); i++)
	{
		if(pRoot->m_Children[i] == pNode)
		{
			if(index)
				*index = i;

			return pRoot;
		}
	
		pTest = FindParent(pNode, pRoot->m_Children[i], index);
		if(pTest)
			return pTest;
	}					 
	
	return LTNULL;
}


void Model::UnrotateAnimNode(ModelAnim *pAnim, AnimNode *pAnimNode)
{
	uint32 j;
	LTVector pos, *pUp, *pRight, *pForward;
	LTMatrix mat;
	NodeKeyFrame *pKeyframe;

	for(j=0; j < pAnim->m_KeyFrames; j++)
	{
		pKeyframe = &pAnimNode->m_KeyFrames[j];
		pKeyframe->m_Quaternion.ConvertToMatrix(mat);
		
		// Adjust the translation to compensate..
		pRight = (LTVector*)&mat.m[0][0];
		pUp = (LTVector*)&mat.m[1][0];
		pForward = (LTVector*)&mat.m[2][0];
		pos.Init();
		pos += *pRight * pKeyframe->m_Translation.x;
		pos += *pUp * pKeyframe->m_Translation.y;
		pos += *pForward * pKeyframe->m_Translation.z;
		
		// Apply this matrix to all the other nodes on this keyframe.
		ApplyMatrixToKeyframes(pAnimNode, &mat, j);

		// Reset the root node's rotation.
		//THIS SEEMS TO MESS UP THE TRANSLATIONS..??! VEC_COPY(pKeyframe->m_Translation, pos);
		pKeyframe->m_Quaternion.Init();
	}
}


void Model::UnrotateNode(ModelNode *pNode)
{
	uint32 i;

	for(i=0; i < m_Anims; i++)
	{
		ModelAnim *pAnim = GetAnimIfOwner(i);
		if(pAnim)
		{
			UnrotateAnimNode(pAnim, pAnim->m_AnimNodes[pNode->GetNodeIndex()]);
		}
	}
}


AnimInfo* Model::AddAnim(ModelAnim *pAnim, ChildInfo *pInfo)
{
	AnimInfo info, *pNewAnim;
	uint32 offset;

	if(pInfo->m_pModel)
		offset = pInfo->m_AnimOffset + pInfo->m_pModel->CalcNumParentAnims();
	else
		offset = pInfo->m_AnimOffset;

	info.m_pAnim = pAnim;
	info.m_pChildInfo = pInfo;

	if(m_Anims.Insert(offset, info))
	{
		pNewAnim = &m_Anims[offset];
#line 2023
		ASSERT(pNewAnim->m_pAnim == pAnim);
#line 2468
		return pNewAnim;
	}
	else
	{
		return LTNULL;
	}
}

// adds an animation behind another one of the same child model, or where
// AddAnim puts it if there is no such animation
AnimInfo* Model::AddAnimAfter(ModelAnim *pAnim, ModelAnim *pPrevAnim, ChildInfo *pInfo)
{
	for(uint32 i=0; i < m_Anims.GetSize(); i++)
	{
		if(m_Anims[i].m_pAnim == pPrevAnim && m_Anims[i].m_pChildInfo == pInfo)
		{
			AnimInfo info;

			info.m_pAnim = pAnim;
			info.m_pChildInfo = pInfo;
			if(m_Anims.Insert(i + 1, info))
				return &m_Anims[i + 1];

			return LTNULL;
		}
	}

	return AddAnim(pAnim, pInfo);
}


bool Model::AddDummyAnimation(char *pName)
{
	ModelAnim *pAnim;
	AnimKeyFrame frame;
	AnimInfo *pInfo;


	pAnim = new ModelAnim(this);
	if(!pAnim)
		return false;

	pInfo = AddAnim(pAnim, &m_SelfChildModel);
	if(!pInfo)
	{
		delete pAnim;
		return false;
	}

	pAnim->SetName(pName);
	
	frame.m_Time = 1;
	pAnim->m_KeyFrames.Append(frame);

	pAnim->SetRootNode(new AnimNode(pAnim, LTNULL));
	if(!CreateDummyAnimNodes(this, pAnim, GetRootNode(), pAnim->GetRootNode(), LTNULL))
		return false;

	// Update other data.
	pAnim->PrecalcNodeLists();

	return true;
}


ModelAnim* Model::FindAnim(char *pName, uint32 *index, AnimInfo **ppInfo)
{
	uint32 i;
	ModelAnim *pAnim;

	for(i=0; i < m_Anims; i++)
	{
		pAnim = GetAnim(i);

		if(LTStrIEquals(pAnim->GetName(), pName))
		{
			if(index)
				*index = i;
			
			if(ppInfo)
				*ppInfo = &m_Anims[i];

			return pAnim;
		}
	}

	return LTNULL;
}


ModelAnim* Model::FindAnim(ModelAnim *pAnim, uint32 *index, AnimInfo **ppInfo)
{
	for (uint32 i = 0; i < m_Anims.GetSize(); ++i)
	{
		AnimInfo &Info = m_Anims[i];
		ModelAnim *pCandidate = Info.m_pAnim;
		if (this == Info.GetAnimOwner() && pAnim == pCandidate)
		{
			if (index)
				*index = i;
			if (ppInfo)
				*ppInfo = &Info;
			return pCandidate;
		}
	}

	return LTNULL;
}

AnimInfo* Model::FindAnimInfo(char *pAnimName, Model *pOwner, uint32 *index)
{
	uint32 i;
	AnimInfo *pInfo;

	
	for(i=0; i < m_Anims; i++)
	{
		pInfo = &m_Anims[i];
	
		if(pInfo->m_pAnim->GetModel() == pOwner)
		{
			if(LTStrIEquals(pInfo->m_pAnim->GetName(), pAnimName))
			{
				if(index)
					*index = i;

				return pInfo;
			}
		}
	}

	return LTNULL;
}


bool Model::ForceAnimOrder()
{
	CMoArray<AnimInfo,NoCache> newAnimList;
	uint32 i, iOut;

	if(!newAnimList.SetSize(m_Anims.GetSize()))
		return false;

	// Make sure our animations are the first in the list.
	iOut = 0;
	for(i=0; i < m_Anims; i++)
	{
		if(m_Anims[i].IsParentModel())
		{
			newAnimList[iOut] = m_Anims[i];
			iOut++;
		}
	}

	for(i=0; i < m_Anims; i++)
	{
		if(!m_Anims[i].IsParentModel())
		{
			newAnimList[iOut] = m_Anims[i];
			iOut++;
		}
	}
	
	return m_Anims.CopyArray(newAnimList) == LTTRUE;
}


inline void _MatVMul_Deform(LTVector *pDest, LTMatrix *pMat, LTVector *pSrc)
{
	// Making this assumption makes the matrix multiply faster.
	ASSERT(fabs(pMat->m[3][0]) < 0.0001 && fabs(pMat->m[3][1]) < 0.0001 && 
		fabs(pMat->m[3][2]) < 0.0001 && fabs(1.0 - pMat->m[3][3]) < 0.0001);
	
	pDest->x = (pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3]);
	pDest->y = (pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3]);
	pDest->z = (pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3]);
}


bool Model::MakeUniqueAnimName(char *pBase, char *pName, uint32 nNameLen)
{
	uint32 i;

	if(!FindAnim(pBase))
	{
		LTStrCpy(pName, pBase, nNameLen);
		return true;
	}

	for(i=0; i < 32768; i++)
	{
		LTSNPrintF(pName, nNameLen, "%s%d", pBase, i);
		if(!FindAnim(pName))
		{
			return true;
		}
	}

	return false;
}


// ------------------------------------------------------------------------
bool Model::AlternateGetVertexPositions(GVPStruct *pStruct, bool bSetupTransforms,
	bool bNormals, bool bUnweighted, bool bMovementEncoding, void **ppEnd)
{
	uint32 iPiece, iVert, iWeight;
	TransformMaker tMaker;
	ResetNodeEvalState();

	SetupNodeEvalStateFromPieces(pStruct->m_CurrentLODDist);
	SetupNodeEvalStateFromUnusedNodes();

	if (!pStruct->m_Vertices)
		return false;
	if (pStruct->m_nAnims > MAX_GVP_ANIMS)
		return false;
	uint8 *pOut = static_cast<uint8 *>(pStruct->m_Vertices);

	if (bSetupTransforms)
	{
		tMaker.SetupFromGVPStruct(pStruct);
		if (bMovementEncoding && !tMaker.SetupMovementEncoding())
			return false;
		if (!tMaker.SetupTransforms())
			return false;
	}

	LTMatrix *pTransforms = m_Transforms.GetArray();
	for(iPiece = 0; iPiece < NumPieces(); ++iPiece)
	{
		ModelPiece *pPiece = GetPiece(iPiece);
		if(!pPiece)
			continue;

		PieceLOD *pLOD = pPiece->GetLOD(pStruct->m_CurrentLODDist);
		if(!pLOD)
			continue;

		for(iVert = 0; iVert < pLOD->NumVerts(); ++iVert)
		{
			const ModelVert *pVert = &pLOD->m_Verts[iVert];
			TVert *pDest = static_cast<TVert *>(static_cast<void *>(pOut));

			if(pVert->m_nWeights > 0 && !bUnweighted)
			{
				float vTemp[4];
				vTemp[0] = vTemp[1] = vTemp[2] = vTemp[3] = 0.0f;
				for(iWeight = 0; iWeight < pVert->m_nWeights; ++iWeight)
				{
					const NewVertexWeight *pWeight = &pVert->m_Weights[iWeight];
#line 1502
					ASSERT(pWeight->m_iNode < NumNodes());
#line 2844
					MatVMul_Add(vTemp, &pTransforms[pWeight->m_iNode], pWeight->m_Vec);
				}

				vTemp[3] = 1.0f / vTemp[3];
				pDest->m_vPos.x = vTemp[0] * vTemp[3];
				pDest->m_vPos.y = vTemp[1] * vTemp[3];
				pDest->m_vPos.z = vTemp[2] * vTemp[3];

				if(bNormals)
				{
					vTemp[0] = vTemp[1] = vTemp[2] = vTemp[3] = 0.0f;
					for(iWeight = 0; iWeight < pVert->m_nWeights; ++iWeight)
					{
						const NewVertexWeight *pWeight = &pVert->m_Weights[iWeight];
#line 1523
						ASSERT(pWeight->m_iNode < NumNodes());
#line 2860
						const float WeightedNormal[4] = { pVert->m_Normal.x * pWeight->m_Vec[3],
							pVert->m_Normal.y * pWeight->m_Vec[3], pVert->m_Normal.z * pWeight->m_Vec[3], 0.0f };
						ModelNode *pNode = GetNode(pWeight->m_iNode);
						const LTMatrix mGlobal = pNode->GetInvGlobalTransform();
						const LTMatrix mNormalTransform = pTransforms[pWeight->m_iNode] * mGlobal;
						MatVMul_Add_3x3(vTemp, &mNormalTransform, WeightedNormal);
					}

					const float fInvLength = 1.0f / sqrtf(vTemp[0] * vTemp[0] +
						vTemp[1] * vTemp[1] + vTemp[2] * vTemp[2]);
					vTemp[0] *= fInvLength;
					vTemp[1] *= fInvLength;
					vTemp[2] *= fInvLength;
					pDest->m_vNormal = LTVector(vTemp[0], vTemp[1], vTemp[2]);
				}
			}
			else
			{
				pDest->m_vPos = pVert->m_Vec;
				pDest->m_vNormal = pVert->m_Normal;
			}

			pOut += pStruct->m_VertexStride;
		}
	}

	if(ppEnd)
		*ppEnd = pOut;
	return true;
}

float ModelAnim::CalculateVisibleRadius(bool bMovementEncoding)
{
	uint32 nAnim = 0;
	float fMaxRadius = 0.0f;

	if (GetModel() && GetModel()->FindAnim(this, &nAnim, NULL))
	{
		CMoArray<TVert> Verts;
		if (!Verts.SetSize(GetModel()->GetTotalNumVerts() * 2))
			return 0.0f;

		for (uint16 nKeyFrame = 0; nKeyFrame < NumKeyFrames(); ++nKeyFrame)
		{
			FrameLocator Frame((uint16)nAnim, nKeyFrame, m_KeyFrames[nKeyFrame].m_Time);




			AnimTimeRef TimeRef(m_pModel, Frame);
			GVPStruct GVP;
			GVP.m_nAnims = 1;
			GVP.m_Anims[0] = TimeRef;
			GVP.m_VertexStride = sizeof(TVert);
			GVP.m_Vertices = Verts.GetArray();
			GVP.m_iLOD = PIECELOD_BASE;
			GVP.m_CurrentLODDist = 0.0f;
			GVP.m_BaseTransform.Identity();

			float fFrameRadius = 0.0f;
			TVert* pEnd;
			if (m_pModel->AlternateGetVertexPositions(&GVP, true, false, false, bMovementEncoding, (void**)&pEnd))
			{
				for (TVert* pVert = Verts.GetArray(); pVert < pEnd; ++pVert)
					fFrameRadius = LTMAX(fFrameRadius, pVert->m_vPos.MagSqr());
				fFrameRadius = (float)sqrt(fFrameRadius);
			}

			fMaxRadius = LTMAX(fMaxRadius, fFrameRadius);
		}

	}

	return fMaxRadius;
}

// BOOL GetVertexPositions( GVPStruct , bool setup-transforms, weight )
//
// This is the 'reference' function for how to get the vertex positions on a given 
// frame of animation.
// ------------------------------------------------------------------------	
bool Model::GetVertexPositions(GVPStruct *pStruct, bool bSetupTransforms, bool bWeight)
{
	uint32 i, j, k;
	ModelPiece *pPiece;
	uint8 *pCurOut;
	TransformMaker tMaker;
	float vTemp[4];
	ModelVert *pVert;
	LTMatrix *pTransforms;
	NewVertexWeight *pWeight;
	PieceLOD *pLOD;

	// Validate..
	if(!pStruct->m_Vertices)
		return false;

	if(pStruct->m_nAnims > MAX_GVP_ANIMS)
		return false;

	if(bSetupTransforms)
	{
		tMaker.SetupFromGVPStruct(pStruct);
		if(!tMaker.SetupTransforms())
			return false;
	}

	pTransforms = m_Transforms.GetArray();
	
	// Copy the vertex positions over.
	pCurOut = (uint8*)pStruct->m_Vertices;
	for(i=0; i < NumPieces(); i++)
	{
		pPiece = GetPiece(i);
		pLOD = pPiece->GetLOD(pStruct->m_iLOD);

		for(j=0; j < pLOD->m_Verts; j++)
		{
			pVert = &pLOD->m_Verts[j];

			// Apply all the weights.
			if(pVert->m_nWeights > 0)
			{
				vTemp[0] = vTemp[1] = vTemp[2] = vTemp[3] = 0.0f;
				for(k=0; k < pVert->m_nWeights; k++)
				{
					pWeight = &pVert->m_Weights[k];
#line 2293
					ASSERT(pWeight->m_iNode < NumNodes());
					MatVMul_Add(vTemp, &pTransforms[pWeight->m_iNode], pWeight->m_Vec);
				}

				// Divide by w.
				vTemp[3] = 1.0f / vTemp[3];
				((LTVector*)pCurOut)->x = vTemp[0] * vTemp[3];
				((LTVector*)pCurOut)->y = vTemp[1] * vTemp[3];
				((LTVector*)pCurOut)->z = vTemp[2] * vTemp[3];
			}
			else
			{
				((LTVector*)pCurOut)->Init();
			}

			pCurOut += pStruct->m_VertexStride;
		}
	}

	return true;
}


uint32 Model::CalcNumTris(uint32 iLOD)
{
	uint32 i, total;
	PieceLOD *pLOD;

	total = 0;
	for(i=0; i < NumPieces(); i++)
	{
		pLOD = GetPiece(i)->GetLOD(iLOD);
		if(pLOD)
		{
			total += pLOD->m_Tris;
		}
		else
		{
#line 2331
			ASSERT(false);
#line 2781
		}
	}

	return total;
}

uint32 Model::CalcNumVerts()
{
	uint32 i,j, total;

	total = 0;
	for(i=0; i < NumPieces(); i++)
		for(j=0; j< GetPiece(i)->NumLODs() ; j++ )
		total += GetPiece(i)->GetLOD(j)->m_Verts.GetSize();

	return total;
}


uint32 Model::CalcNumVertexWeights()
{
	uint32 i, j, iLOD, total;
	ModelPiece *pPiece;
	PieceLOD *pLOD;
	
	total = 0;
	for(i=0; i < NumPieces(); i++)
	{
		pPiece = GetPiece(i);

		for(iLOD=0; iLOD < pPiece->NumLODs(); iLOD++)
		{
			pLOD = pPiece->GetLOD(iLOD);
			
			for(j=0; j < pLOD->m_Verts; j++)
			{
				total += pLOD->m_Verts[j].m_nWeights;
			}
		}
	}
	
	return total;
}


uint32 Model::CalcNumChildModelAnims(bool bIncludeSelf)
{
	uint32 i, total;
	ChildInfo *pChildModel;

	total = 0;
	for(i=0; i < NumChildModels(); i++)
	{
		pChildModel = GetChildModel(i);

		if(!pChildModel->m_pModel)
			continue;

		if(pChildModel == GetSelfChildModel() && !bIncludeSelf)
			continue;

		total += pChildModel->m_pModel->NumAnims();
	}

	return total;
}


uint32 Model::CalcNumParentAnims()
{
	uint32 i, total;

	total = 0;
	for(i=0; i < m_Anims; i++)
	{
		if(GetAnim(i)->m_pModel == this)
			++total;
	}

	return total;
}


const char* Model::GetFilename()
{
	return m_pFilename;
}


bool Model::SetFilename(const char *pInFilename)
{
	FreeFilename();

	m_pFilename = LTStrDup(pInFilename);
	return m_pFilename != LTNULL;
}


void Model::FreeFilename()
{
	if(m_pFilename != g_pNoModelFilename)
	{
		delete [] m_pFilename;
	}

	m_pFilename = g_pNoModelFilename;
}


bool Model::VerifyChildModelTree(Model *pChild, ModelNode* &pErrNode)
{
	return VerifyChildModel_R(GetRootNode(), pChild->GetRootNode(), pErrNode) == LTTRUE;
}


bool Model::BuildChildNodeMaps()
{
	bool bSuccess = true;
	for(uint32 i = 0; i < m_ChildModels.size(); ++i)
	{
		ChildInfo *pChild = m_ChildModels[i];
		if(!pChild->m_NodeMap.Init(this, pChild->m_pModel))
			bSuccess = false;
	}
	return bSuccess;
}


ChildInfo* Model::AddChildModel( Model *pChild, const char *pFilename, bool bEmbedded )
{
	ChildInfo *pChildModel;
	AnimInfo *pAnim;
	uint32 i;

	
	if(FindChildModel(pChild))
		return LTNULL;

	// Add it..
	pChildModel = new ChildInfo;
	if(!pChildModel)
		return LTNULL;

	pChildModel->m_sFilename = pFilename;

	if(!pChildModel->m_NodeMap.Init(this, pChild))
	{
		delete pChildModel;
		return LTNULL;
	}

	// Add it to the list.
	m_ChildModels.push_back(pChildModel);

	// Set it up.
	pChildModel->m_pParentModel = this;
	pChildModel->m_pModel = pChild;
	pChildModel->m_AnimOffset = 0;
	pChildModel->m_bEmbedded = bEmbedded;

	if(pChild)
	{
		pChild->AddRef();

		pChildModel->m_AnimOffset = m_Anims.GetSize();
		if(!m_Anims.NiceSetSize(m_Anims.GetSize() + pChild->m_Anims.GetSize()))
		{
			return LTNULL;
		}

		for(i=0; i < pChild->m_Anims; i++)
		{
			pAnim = GetAnimInfo(pChildModel->m_AnimOffset+i);
			*pAnim = pChild->m_Anims[i];
			pAnim->m_pChildInfo = pChildModel;
		}
	}

	return pChildModel;
}

// ------------------------------------------------------------------------
// Add ChildModel as References 
// ------------------------------------------------------------------------
ChildInfo* Model::AddChildModelRef( const char *pFilename, bool bEmbedded )
{
	ChildInfo *pChildModel;
	uint32 index ;

	
	// Check if there's already a child by filenames.
	if(FindChildModelByFilename((char*)pFilename, &index) != LTNULL)
		return LTNULL;


	// Add it..
	pChildModel = new ChildInfo;
	if(!pChildModel)
		return LTNULL;

	pChildModel->m_sFilename = pFilename;

	// Add it to the list.
	m_ChildModels.push_back(pChildModel);

	// Set it up.
	pChildModel->m_pParentModel = this;
	pChildModel->m_pModel = LTNULL; // danger here, the child model is technically broken.
	pChildModel->m_AnimOffset = 0;
	pChildModel->m_bEmbedded = bEmbedded;

	return pChildModel;
}

// ------------------------------------------------------------------------
// RemoveChildModel
// ------------------------------------------------------------------------
bool Model::RemoveChildModel(uint32 index)
{
	uint32 i;
	ChildInfo *pInfo;

	if(index >= m_ChildModels.size() || index == 0)
		return false;

	pInfo = m_ChildModels[index];

	// Remove any animations referencing this child model.
	for(i=0; i < m_Anims; i++)
	{
		if(m_Anims[i].m_pChildInfo == pInfo)
		{
			m_Anims.Remove(i);
			--i;
		}
	}

	// Delete and remove it from the list.
	delete pInfo;

	m_ChildModels.erase(m_ChildModels.begin() + index);
	
	return true;
}


bool Model::InitChildInfo(uint32 index, ChildInfo *pChildModel, Model *pModel, char *pFilename)
{
	if(index >= m_ChildModels.size())
		return false;

	pChildModel->m_sFilename = pFilename;
	pChildModel->m_pParentModel = this;
	pChildModel->m_pModel = pModel;
	pChildModel->m_AnimOffset = 0;

	if(pModel)
	{
		if(pModel != this)
		{
			pModel->AddRef();
		}
	}

	m_ChildModels[index] = pChildModel;
	return true;
}


ChildInfo* Model::FindChildModel(Model *pModel)
{
	uint32 i;

	for(i=0; i < NumChildModels(); i++)
	{
		if(GetChildModel(i)->m_pModel == pModel)
			return GetChildModel(i);
	}
	
	return LTNULL;
}


ChildInfo* Model::FindChildModelByFilename(char *pFilename, uint32 *index)
{
	uint32 i;
	ChildInfo *pInfo;

	for(i=0; i < NumChildModels(); i++)
	{
		pInfo = GetChildModel(i);

		if(LTStrEquals(pInfo->m_sFilename.c_str(), pFilename))
		{
			if(index)
				*index = i;

			return pInfo;
		}
	}
	
	return LTNULL;
}


ModelSocket* Model::FindSocket(const char *pName, uint32 *index)
{
	uint32 i;
	ModelSocket *pSocket;


	for(i=0; i < NumSockets(); i++)
	{
		pSocket = GetSocket(i);

		if(stricmp(pSocket->GetName(), pName) == 0)
		{
			if(index)
				*index = i;

			return pSocket;
		}
	}

	return LTNULL;
}


bool Model::AddSocket(ModelSocket *pSocket)
{
	return m_Sockets.Append(pSocket) == LTTRUE;
}


bool Model::RemoveSocket(uint32 index)
{
	if(index >= m_Sockets.GetSize())
		return false;

	delete m_Sockets[index];
	m_Sockets.Remove(index);
	return true;
}


bool Model::GetSocketTransform(ModelSocket *pSocket, LTMatrix *pSocketTransform)
{
	LTMatrix offsetTransform, *pTransform;
	ModelNode *pNode;


	if(pSocket->m_iNode >= NumNodes())
		return false;

	pNode = GetNode(pSocket->m_iNode);
	if(!pNode)
		return false;

	pTransform = GetTransform(pNode->GetNodeIndex());
	pSocket->m_Transform.m_rRot.ConvertToMatrix(offsetTransform);
	offsetTransform.Scale(pSocket->m_Transform.m_fScale, pSocket->m_Transform.m_fScale, pSocket->m_Transform.m_fScale);
	offsetTransform.SetTranslation(pSocket->m_Transform.m_vPos);

	MatMul(pSocketTransform, pTransform, &offsetTransform);
	return true;
}


