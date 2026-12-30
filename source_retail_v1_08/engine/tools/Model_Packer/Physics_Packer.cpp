// Physics_Packer.cpp : model physics packing.

#include "model.h"
#include "ltamgr.h"
#include "Processing.h"
#include "physicsshapes.h"

#include <string>

static void PackPhysicsCapsule(ILTOutConverter& file, const CPhysicsCapsule& Capsule,
	float fMass, float fDensity)
{
	const float fRadius = ClampPhysicsRadius(Capsule.m_fRadius);
	const float fHalfLength = Capsule.m_fLength * 0.5f;
	file << static_cast<uint32>(7);
	file << fMass;
	file << fDensity;
	file << fRadius;
	file << LTVector(0.0f, fHalfLength, 0.0f);
	file << LTVector(0.0f, -fHalfLength, 0.0f);
}

static bool PackModelPhysicsVisibility(Model* pModel, ILTOutConverter& file)
{
	if (!pModel)
		return false;

	const char* pszVisNode = pModel->m_Physics.m_sVisibilityNode.c_str();
	ModelNode* pVisNode = pModel->FindNode(pszVisNode);
	uint32 nVisNode = 0;
	if (!pVisNode)
	{
		ReportWarning("Unable to find model node '%s'. Using first model node as visible node. Note that visibility may not work on this model if it is physically simulated.", pszVisNode);
	}
	else
	{
		nVisNode = pVisNode->GetNodeIndex();
		if (pVisNode->m_Physics.m_Shapes.size() == 0)
			ReportWarning("Node to use for physics visibility '%s'. does not have a rigid body associated with it and therefore visibility will not work with this model if it is physically simulated.", pszVisNode);
	}

	file << nVisNode;
	file << LTMAX(0.0f, pModel->m_Physics.m_fVisibilityRadius);
	return true;
}

static void PackConstraintAngles(float fNegativeDegrees, float fPositiveDegrees,
	float& fMinAngle, float& fMaxAngle)
{
	const float fRadiansPerDegree = 0.017453292f;
	const float fPi = 3.1415927f;
	const float fFullTurn = 6.2831855f;
	fNegativeDegrees = LTCLAMP(fNegativeDegrees, 0.0f, 360.0f) * fRadiansPerDegree;
	float fPositiveAngle = LTCLAMP(fPositiveDegrees, 0.0f, 360.0f) * fRadiansPerDegree;
	if (fNegativeDegrees + fPositiveAngle > fFullTurn)
		fPositiveAngle = fPi - fNegativeDegrees;
	fMinAngle = -fNegativeDegrees;
	fMaxAngle = fPositiveAngle;
}

static bool PackConstraintBodies(ILTOutConverter& file, const CModelConstraint* pConstraint, Model* pModel,
	LTRigidTransform& tInvBody1, LTRigidTransform& tInvBody2)
{
	if (!pConstraint || !pModel)
		return false;

	ModelNode* pNode1 = pModel->FindNode(pConstraint->m_sNode1.c_str());
	ModelNode* pNode2 = pModel->FindNode(pConstraint->m_sNode2.c_str());
	if (!pNode1 || !pNode2 || (pNode1 == pNode2) || pNode1->m_Physics.m_Shapes.empty() || pNode2->m_Physics.m_Shapes.empty())
		return false;

	tInvBody1 = pNode1->m_Physics.m_Shapes.front()->m_tTransform.GetInverse();
	tInvBody2 = pNode2->m_Physics.m_Shapes.front()->m_tTransform.GetInverse();

	file << (uint32)pConstraint->GetType();
	file << (uint32)pNode1->GetNodeIndex();
	file << (uint32)pNode2->GetNodeIndex();
	file << tInvBody1 * pConstraint->m_vPosition1;
	file << tInvBody2 * pConstraint->m_vPosition2;
	return true;
}

static bool PackBallAndSocket(const CPhysicsBallAndSocket* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;
	return true;
}

static bool PackStiffSpring(const CPhysicsStiffSpring* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;

	file << pConstraint->m_fLength;
	return true;
}

static bool PackHinge(const CPhysicsHinge* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;

	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vAxis1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vAxis2).GetUnit();
	return true;
}

static bool PackLimitedHinge(const CPhysicsLimitedHinge* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;

	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vAxis1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vAxis2).GetUnit();
	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vForward1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vForward2).GetUnit();
	file << pConstraint->m_fFriction;

	float fMinAngle, fMaxAngle;
	PackConstraintAngles(pConstraint->m_fAngleMin, pConstraint->m_fAngleMax, fMinAngle, fMaxAngle);
	file << fMinAngle;
	file << fMaxAngle;
	return true;
}

static bool PackRagdoll(const CPhysicsRagdoll* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;

	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vPlaneAxis1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vPlaneAxis2).GetUnit();
	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vTwistAxis1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vTwistAxis2).GetUnit();
	file << MATH_DEGREES_TO_RADIANS(pConstraint->m_fConeMin);
	file << MATH_DEGREES_TO_RADIANS(pConstraint->m_fConeMax);
	file << MATH_DEGREES_TO_RADIANS(LTCLAMP(pConstraint->m_fNegAngle, 0.0f, 90.0f));
	file << MATH_DEGREES_TO_RADIANS(LTCLAMP(pConstraint->m_fPosAngle, 0.0f, 90.0f));

	float fMinAngle, fMaxAngle;
	PackConstraintAngles(pConstraint->m_fTwistMin, pConstraint->m_fTwistMax, fMinAngle, fMaxAngle);
	file << fMinAngle;
	file << fMaxAngle;
	file << LTMAX(0.0f, pConstraint->m_fFriction);
	return true;
}

static bool PackWheel(const CPhysicsWheel* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;

	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vRotationAxis1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vRotationAxis2).GetUnit();
	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vSuspensionAxis2).GetUnit();

	const float fMin = LTMIN(pConstraint->m_fSuspensionMin, pConstraint->m_fSuspensionMax);
	const float fMax = LTMAX(pConstraint->m_fSuspensionMin, pConstraint->m_fSuspensionMax);
	file << LTMAX(0.0f, fMin);
	file << LTMIN(0.0f, fMax);
	file << LTCLAMP(pConstraint->m_fSuspensionStrength, 0.0f, 1.0f);
	file << LTCLAMP(pConstraint->m_fSuspensionDamping, 0.0f, 1.0f);
	return true;
}

static bool PackPrismatic(const CPhysicsPrismatic* pConstraint, Model* pModel, ILTOutConverter& file)
{
	LTRigidTransform tInvBody1, tInvBody2;
	if (!PackConstraintBodies(file, pConstraint, pModel, tInvBody1, tInvBody2))
		return false;

	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vMovementAxis1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vMovementAxis2).GetUnit();
	file << tInvBody1.m_rRot.RotateVector(pConstraint->m_vMovementPerp1).GetUnit();
	file << tInvBody2.m_rRot.RotateVector(pConstraint->m_vMovementPerp2).GetUnit();

	const float fMin = LTMIN(pConstraint->m_fMovementMin, pConstraint->m_fMovementMax);
	const float fMax = LTMAX(pConstraint->m_fMovementMin, pConstraint->m_fMovementMax);
	file << LTMAX(0.0f, fMin);
	file << LTMIN(0.0f, fMax);
	file << LTMAX(0.0f, pConstraint->m_fFriction);
	return true;
}

#line 528
static bool PackModelPhysicsConstraints(Model* pModel, ILTOutConverter& file)
{
	const std::vector<CModelConstraint*>& Constraints = pModel->m_Physics.m_Constraints;
	file << (uint32)Constraints.size();

	for (std::vector<CModelConstraint*>::const_iterator iConstraint = Constraints.begin(); iConstraint != Constraints.end(); ++iConstraint)
	{
		const CModelConstraint* pConstraint = *iConstraint;
		const char* pszType = "Unknown";
		bool bSuccess = false;
		switch (pConstraint->GetType())
		{
		case CModelConstraint::eConstraint_BallAndSocket:
			pszType = "Ball and socket";
			bSuccess = PackBallAndSocket(static_cast<const CPhysicsBallAndSocket*>(pConstraint), pModel, file);
			break;
		case CModelConstraint::eConstraint_StiffSpring:
			pszType = "Stiff spring";
			bSuccess = PackStiffSpring(static_cast<const CPhysicsStiffSpring*>(pConstraint), pModel, file);
			break;
		case CModelConstraint::eConstraint_Hinge:
			pszType = "Hinge";
			bSuccess = PackHinge(static_cast<const CPhysicsHinge*>(pConstraint), pModel, file);
			break;
		case CModelConstraint::eConstraint_LimitedHinge:
			pszType = "Limited hinge";
			bSuccess = PackLimitedHinge(static_cast<const CPhysicsLimitedHinge*>(pConstraint), pModel, file);
			break;
		case CModelConstraint::eConstraint_Ragdoll:
			pszType = "Ragdoll";
			bSuccess = PackRagdoll(static_cast<const CPhysicsRagdoll*>(pConstraint), pModel, file);
			break;
		case CModelConstraint::eConstraint_Wheel:
			pszType = "Wheel";
			bSuccess = PackWheel(static_cast<const CPhysicsWheel*>(pConstraint), pModel, file);
			break;
		case CModelConstraint::eConstraint_Prismatic:
			pszType = "Prismatic";
			bSuccess = PackPrismatic(static_cast<const CPhysicsPrismatic*>(pConstraint), pModel, file);
			break;
		default:
			LTERROR("Error: Unexpected constraint type");
			break;
		}

		if (!bSuccess)
		{
			ReportError("Error packing '%s' constraint that connects the nodes '%s' and '%s'please check to make sure that this constraint connects valid nodes with physical shapes associated with them and that their parameters are valid.",
				pszType, pConstraint->m_sNode1.c_str(), pConstraint->m_sNode2.c_str());
			return false;
		}
	}

	return true;
}
#line 861

bool WriteTableString(ILTOutConverter& file, const char* pszString, const TModelStringTable& StringTable);

static bool PackModelPhysicsWeightSets(ILTOutConverter& file, Model* pModel, const TModelStringTable& StringTable)
{
	const std::vector<CPhysicsWeightSet*>& WeightSets = pModel->m_Physics.m_PhysicsWeightSets;
	file << (uint32)WeightSets.size();

	for (std::vector<CPhysicsWeightSet*>::const_iterator iWeightSet = WeightSets.begin(); iWeightSet != WeightSets.end(); ++iWeightSet)
	{
		const CPhysicsWeightSet* pWeightSet = *iWeightSet;
		if (!pWeightSet)
			return false;

		if (!WriteTableString(file, pWeightSet->m_sName.c_str(), StringTable))
			return false;

		for (uint32 nNode = 0; nNode < pModel->NumNodes(); ++nNode)
		{
			if (pModel->GetNode(nNode)->m_Physics.m_Shapes.size() == 0)
				continue;

			file << (uint8)pWeightSet->m_NodeWeights[nNode].m_bPhysics;
			file << LTCLAMP(pWeightSet->m_NodeWeights[nNode].m_fVelocityGain, 0.0f, 1.0f);
			file << LTCLAMP(pWeightSet->m_NodeWeights[nNode].m_fHierarchyGain, 0.0f, 1.0f);
		}
	}

	return true;
}

static bool PackShapeList(ILTOutConverter& file, ModelNode* pNode,
	float fTotalMassPercent, float fModelMass, float fModelDensity, std::vector<uint32>& CollisionGroups)
{
	if (!pNode)
		return false;

	const SNodePhysicsProperties& Physics = pNode->m_Physics;
	if (Physics.m_Shapes.empty())
		return false;

	if (fTotalMassPercent == 0.0f)
		fTotalMassPercent = 1.0f;

	const CModelPhysicsShape& FirstShape = *Physics.m_Shapes.front();
	const LTRigidTransform tBody = FirstShape.m_tTransform;
	file << tBody;
	file << Physics.m_fCoefficientOfRestitution;
	file << Physics.m_fFriction;

	uint32 nGroup = CollisionGroups.size();
	for (uint32 nCurGroup = 0; nCurGroup < CollisionGroups.size(); ++nCurGroup)
	{
		if (CollisionGroups[nCurGroup] == Physics.m_nCollisionGroup)
		{
			nGroup = nCurGroup;
			break;
		}
	}
	if (nGroup >= CollisionGroups.size())
		CollisionGroups.push_back(Physics.m_nCollisionGroup);
	file << nGroup;

	const LTRigidTransform tInvBody = tBody.GetInverse();
	if (Physics.m_Shapes.size() > 1)
	{
		file << static_cast<uint32>(6);
		file << static_cast<uint32>(Physics.m_Shapes.size());
	}

	for (uint32 i = 0; i < Physics.m_Shapes.size(); ++i)
	{
		const CModelPhysicsShape& Shape = *Physics.m_Shapes[i];
		if (i != 0)
		{
			const LTRigidTransform tShape = tInvBody * Shape.m_tTransform;
			file << static_cast<uint32>(5);
			file << tShape;
		}

		float fMass = Shape.m_fMassPercent / fTotalMassPercent * fModelMass;
		if (fMass < 0.1f)
		{
			ReportError("Found a shape in node '%s' with a mass of %.2fkg. This is abnormally light and can cause issues with the physics. Please either increase the percentage of weight assigned to this shape, or the total mass of the model. This has been increased to be %.2fkg",
				pNode->GetName(), fMass, static_cast<double>(0.1f));
			fMass = 0.1f;
		}
		float fDensity = fModelDensity * Shape.m_fDensityScale;
		if (fDensity < 0.01f)
		{
			ReportError("Found shape on node %s with a density of %.2f where the minimum density used should be at least %.2f.",
				pNode->GetName(), fDensity, static_cast<double>(0.01f));
			fDensity = 0.01f;
		}

		switch (Shape.GetType())
		{
			case CModelPhysicsShape::eShape_Sphere:
			{
				const float fRadius = ClampPhysicsRadius(static_cast<const CPhysicsSphere&>(Shape).m_fRadius);
				file << static_cast<uint32>(3);
				file << fMass;
				file << fDensity;
				file << fRadius;
				break;
			}
			case CModelPhysicsShape::eShape_Box:
			{
				LTVector vHalfDims;
				float fRadius;
				AdjustPhysicsBox(static_cast<const CPhysicsBox&>(Shape).m_vHalfDims, 3.0f, vHalfDims, fRadius);
				file << static_cast<uint32>(2);
				file << fMass;
				file << fDensity;
				file << fRadius;
				file << vHalfDims;
				break;
			}
			case CModelPhysicsShape::eShape_Capsule:
				PackPhysicsCapsule(file, static_cast<const CPhysicsCapsule&>(Shape), fMass, fDensity);
				break;
			default:
				ReportError("Encountered physics shape with an invalid type. Unable to continue packing");
				return false;
		}
	}
	return true;
}

static bool PackModelPhysicsShapes(Model* pModel, ILTOutConverter& file)
{
	float fTotalMassPercent = 0.0f;
	uint32 nBodies = 0;
	for (uint32 i = 0; i < pModel->NumNodes(); ++i)
	{
		ModelNode* pNode = pModel->GetNode(i);
		if (!pNode->m_Physics.m_Shapes.empty())
		{
			for (std::vector<CModelPhysicsShape*>::const_iterator it = pNode->m_Physics.m_Shapes.begin(); it != pNode->m_Physics.m_Shapes.end(); ++it)
				fTotalMassPercent += (*it)->m_fMassPercent;
			++nBodies;
		}
	}

	file << nBodies;
	std::vector<uint32> CollisionGroups;
	for (uint32 i = 0; i < pModel->NumNodes(); ++i)
	{
		ModelNode* pNode = pModel->GetNode(i);
		if (!pNode->m_Physics.m_Shapes.empty())
		{
			file << static_cast<uint8>(pNode->GetNodeIndex());
			PackShapeList(file, pNode, fTotalMassPercent, pModel->m_Physics.m_fWeight,
				pModel->m_Physics.m_fDensity, CollisionGroups);
		}
	}
	return true;
}

bool PackModelPhysics(Model* pModel, ILTOutConverter& file, const TModelStringTable& StringTable)
{
	if (!PackModelPhysicsVisibility(pModel, file))
	{
		ReportError("An error occurred packing the model physics visibility. Unable to continue packing.");
		return false;
	}

	if (!PackModelPhysicsShapes(pModel, file))
	{
		ReportError("An error occurred packing the model physics shapes. Unable to continue packing.");
		return false;
	}

	if (!PackModelPhysicsConstraints(pModel, file))
	{
		ReportError("An error occurred packing the model physics constraints. Unable to continue packing.");
		return false;
	}

	if (!PackModelPhysicsWeightSets(file, pModel, StringTable))
	{
		ReportError("An error occurred packing the model physics weight sets. Unable to continue packing.");
		return false;
	}

	return true;
}
