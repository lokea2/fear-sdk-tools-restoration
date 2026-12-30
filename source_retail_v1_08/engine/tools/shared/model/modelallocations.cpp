#pragma warning (disable:4786)

#include "bdefs.h"
#include "modelallocations.h"

//-----------------------------------------------------------------------------
// util : WordAlign( size ) => new size 
//-----------------------------------------------------------------------------
static inline uint32 WordAlign(uint32 total)
{
	return (total + 3) & ~3;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
ModelAllocations::ModelAllocations()
{
	Clear();
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void ModelAllocations::Clear()
{
	m_nKeyFrames = 0;
	m_nParentAnims = 0;
	m_nNodes = 0;
	m_nPieces = 0;
	m_nChildModels = 0;
	m_nLODs = 0;
	m_nSockets = 0;
	m_nWeightSets = 0;
	m_nAnimKeys = 0;
	m_nStringTableSize = 0;
	m_nPhysicsWeightSets = 0;
	m_nPhysicsNodes = 0;
	m_nSubPieces = 0;
	m_nBallAndSocketConstraints = 0;
	m_nStiffSpringConstraints = 0;
	m_nHingeConstraints = 0;
	m_nLimitedHingeConstraints = 0;
	m_nRagdollConstraints = 0;
	m_nWheelConstraints = 0;
	m_nPrismaticConstraints = 0;
	m_nAnimData = 0;
}


//-----------------------------------------------------------------------------
// InitFromModel 
// calculate the size of the model.
//-----------------------------------------------------------------------------
bool ModelAllocations::InitFromModel(Model *pModel, uint32 nSubPieces, uint32 nStringTableSize,
									 uint32 nAnimKeys, uint32 nAnimData)
{
	ModelPiece *pPiece;

	Clear();

	m_nParentAnims = pModel->CalcNumParentAnims();
	m_nNodes = pModel->NumNodes();
	m_nChildModels = pModel->NumChildModels();
	m_nSockets = pModel->NumSockets();
	m_nWeightSets = pModel->CalcNumValidWeightSets();
	m_nSubPieces = nSubPieces;
	m_nAnimKeys = nAnimKeys;
	m_nAnimData = nAnimData;

	// Count keyframes.
	for(uint32 iAnim=0; iAnim < m_nParentAnims; iAnim++)
		m_nKeyFrames += pModel->GetAnim(iAnim)->NumKeyFrames();

	if(pModel->m_bExcludeGeom)
	{
		// No geometry or physics is saved.
		m_nPieces = 0;
		m_nLODs = 0;
		m_nPhysicsNodes = 0;
		m_nPhysicsWeightSets = 0;
		m_nBallAndSocketConstraints = 0;
		m_nStiffSpringConstraints = 0;
		m_nHingeConstraints = 0;
		m_nLimitedHingeConstraints = 0;
		m_nRagdollConstraints = 0;
		m_nWheelConstraints = 0;
		m_nPrismaticConstraints = 0;
	}
	else
	{
		// Count geometry.
		m_nPieces = pModel->NumPieces();
		for(uint32 iPiece=0; iPiece < pModel->NumPieces(); iPiece++)
		{
			pPiece = pModel->GetPiece(iPiece);
			m_nLODs += pModel->GetPiece(iPiece)->NumLODs();
		}

		// Count the nodes that have physics shapes.
		m_nPhysicsNodes = 0;
		for(uint32 iNode=0; iNode < pModel->NumNodes(); iNode++)
		{
			if(!pModel->GetNode(iNode)->m_Physics.m_Shapes.empty())
				m_nPhysicsNodes++;
		}

		m_nPhysicsWeightSets = pModel->m_Physics.m_PhysicsWeightSets.size();

		// Count the constraints of each type.
		for(std::vector<CModelConstraint*>::iterator it = pModel->m_Physics.m_Constraints.begin();
			it != pModel->m_Physics.m_Constraints.end(); it++)
		{
			switch((*it)->GetType())
			{
			case CModelConstraint::eConstraint_BallAndSocket:	m_nBallAndSocketConstraints++;	break;
			case CModelConstraint::eConstraint_StiffSpring:		m_nStiffSpringConstraints++;	break;
			case CModelConstraint::eConstraint_Hinge:			m_nHingeConstraints++;			break;
			case CModelConstraint::eConstraint_LimitedHinge:		m_nLimitedHingeConstraints++;	break;
			case CModelConstraint::eConstraint_Ragdoll:			m_nRagdollConstraints++;		break;
			case CModelConstraint::eConstraint_Wheel:			m_nWheelConstraints++;			break;
			case CModelConstraint::eConstraint_Prismatic:		m_nPrismaticConstraints++;		break;
			}
		}
	}

	m_nStringTableSize = nStringTableSize;
	return true;
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void ModelAllocations::Save(ILTOutConverter &str)
{
	str << m_nKeyFrames;
	str << m_nParentAnims;
	str << m_nNodes;
	str << m_nPieces;
	str << m_nChildModels;
	str << m_nLODs;
	str << m_nSockets;
	str << m_nWeightSets;
	str << m_nAnimKeys;
	str << m_nStringTableSize;
	str << m_nPhysicsWeightSets;
	str << m_nPhysicsNodes;
	str << m_nSubPieces;
	str << m_nBallAndSocketConstraints;
	str << m_nStiffSpringConstraints;
	str << m_nHingeConstraints;
	str << m_nLimitedHingeConstraints;
	str << m_nRagdollConstraints;
	str << m_nWheelConstraints;
	str << m_nPrismaticConstraints;
	str << m_nAnimData;
}

