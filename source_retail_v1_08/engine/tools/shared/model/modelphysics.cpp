// modelphysics.cpp : physics data of a model (LTA reading and writing).

#include "modelphysics.h"
#include "ltanode.h"
#include "model.h"
#include "ltamgr.h"
#include "Processing.h"
#include "physicsshapes.h"

#include <string>

CPhysicsWeightSet::SNodeWeight::SNodeWeight() :
	m_bPhysics(false),
	m_fVelocityGain(1.0f),
	m_fHierarchyGain(0.0f)
{
}

//determines if this is a list that starts with the given name
static bool IsNamedList(CLTANode* pNode, const char* pszName)
{
	if (!pNode || !pNode->IsList() || pNode->GetNumElements() <= 0)
		return false;

	CLTANode* pName = pNode->GetElement(0);
	if (!pName->IsAtom() || !LTStrIEquals(pszName, pName->GetValue()))
		return false;

	return true;
}

//finds a list with the given number of values behind its name
static CLTANode* FindPhysicsList(CLTANode* pNode, const char* pszName, uint32 nValues)
{
	CLTANode* pList = CLTAUtil::ShallowFindList(pNode, pszName);
	if (!pList || !pList->IsList() || pList->GetNumElements() <= nValues)
		return NULL;

	for (uint32 i = 0; i < nValues; i++)
	{
		if (!pList->GetElement(i + 1)->IsAtom())
			return NULL;
	}
	return pList;
}

static const char* ReadPhysicsString(CLTANode* pNode, const char* pszName, const char* pszDefault)
{
	CLTANode* pList = FindPhysicsList(pNode, pszName, 1);
	if (pList)
		return pList->GetElement(1)->GetValue();
	return pszDefault;
}

static float ReadPhysicsFloat(CLTANode* pNode, const char* pszName, float fDefault)
{
	CLTANode* pList = FindPhysicsList(pNode, pszName, 1);
	if (pList)
		return GetFloat(pList->GetElement(1));
	return fDefault;
}

static int32 ReadPhysicsInt(CLTANode* pNode, const char* pszName, int32 nDefault)
{
	CLTANode* pList = FindPhysicsList(pNode, pszName, 1);
	if (pList)
		return atoi(pList->GetElement(1)->GetValue());
	return nDefault;
}

static LTVector ReadPhysicsVector(CLTANode* pNode, const char* pszName, const LTVector& vDefault)
{
	CLTANode* pList = FindPhysicsList(pNode, pszName, 3);
	if (pList)
		return LTVector(GetFloat(pList->GetElement(1)), GetFloat(pList->GetElement(2)), GetFloat(pList->GetElement(3)));
	return vDefault;
}

static LTRotation ReadPhysicsRotation(CLTANode* pNode, const char* pszName, const LTRotation& rDefault)
{
	CLTANode* pList = FindPhysicsList(pNode, pszName, 4);
	if (pList)
		return LTRotation(GetFloat(pList->GetElement(1)), GetFloat(pList->GetElement(2)), GetFloat(pList->GetElement(3)), GetFloat(pList->GetElement(4)));
	return rDefault;
}

static void WritePhysicsValue(CLTANodeBuilder& Builder, const char* pszName, const char* pszValue, bool bString = true)
{
	Builder.Push(pszName);
	Builder.AddValue(pszValue, bString);
	Builder.Pop();
}

static void WritePhysicsValue(CLTANodeBuilder& Builder, const char* pszName, const LTVector& vValue)
{
	Builder.Push(pszName);
	Builder.AddTextValue(vValue.x);
	Builder.AddTextValue(vValue.y);
	Builder.AddTextValue(vValue.z);
	Builder.Pop();
}

static void WritePhysicsValue(CLTANodeBuilder& Builder, const char* pszName, const LTRotation& rValue)
{
	Builder.Push(pszName);
	Builder.AddTextValue(rValue.m_Quat[LTRotation::QX]);
	Builder.AddTextValue(rValue.m_Quat[LTRotation::QY]);
	Builder.AddTextValue(rValue.m_Quat[LTRotation::QZ]);
	Builder.AddTextValue(rValue.m_Quat[LTRotation::QW]);
	Builder.Pop();
}

static void WritePhysicsValue(CLTANodeBuilder& Builder, const char* pszName, float fValue)
{
	Builder.Push(pszName);
	Builder.AddTextValue(fValue);
	Builder.Pop();
}

static void WritePhysicsValue(CLTANodeBuilder& Builder, const char* pszName, int32 nValue)
{
	Builder.Push(pszName);
	Builder.AddValue(nValue);
	Builder.Pop();
}

void CModelPhysicsShape::Write(CLTANodeBuilder& Builder) const
{
	WritePhysicsValue(Builder, "name", m_sName.c_str());
}

bool CModelPhysicsShape::Read(CLTANode* pNode)
{
	m_sName = ReadPhysicsString(pNode, "name", "");
	return true;
}


CPhysicsSphere::CPhysicsSphere() : m_fRadius(0.0f)
{
}

CPhysicsBox::CPhysicsBox() : m_vHalfDims(0.0f, 0.0f, 0.0f)
{
}

CPhysicsCapsule::CPhysicsCapsule() : m_fLength(0.0f), m_fRadius(0.0f)
{
}

void CPhysicsSphere::Write(CLTANodeBuilder& Builder) const
{
	CModelPhysicsShape::Write(Builder);
	WritePhysicsValue(Builder, "type", "sphere");
	WritePhysicsValue(Builder, "radius", m_fRadius);
	WritePhysicsValue(Builder, "mass-percent", m_fMassPercent);
	WritePhysicsValue(Builder, "density-scale", m_fDensityScale);
	WritePhysicsValue(Builder, "offset", m_tTransform.m_vPos);
}

void CPhysicsBox::Write(CLTANodeBuilder& Builder) const
{
	CModelPhysicsShape::Write(Builder);
	WritePhysicsValue(Builder, "type", "box");
	WritePhysicsValue(Builder, "half-dims", m_vHalfDims);
	WritePhysicsValue(Builder, "mass-percent", m_fMassPercent);
	WritePhysicsValue(Builder, "density-scale", m_fDensityScale);
	WritePhysicsValue(Builder, "offset", m_tTransform.m_vPos);
	WritePhysicsValue(Builder, "orientation", m_tTransform.m_rRot);
}

void CPhysicsCapsule::Write(CLTANodeBuilder& Builder) const
{
	CModelPhysicsShape::Write(Builder);
	WritePhysicsValue(Builder, "type", "capsule");
	WritePhysicsValue(Builder, "length", m_fLength);
	WritePhysicsValue(Builder, "radius", m_fRadius);
	WritePhysicsValue(Builder, "mass-percent", m_fMassPercent);
	WritePhysicsValue(Builder, "density-scale", m_fDensityScale);
	WritePhysicsValue(Builder, "offset", m_tTransform.m_vPos);
	WritePhysicsValue(Builder, "orientation", m_tTransform.m_rRot);
}

bool CPhysicsSphere::Read(CLTANode* pNode)
{
	m_fRadius = ReadPhysicsFloat(pNode, "radius", 0.0f);
	m_fMassPercent = ReadPhysicsFloat(pNode, "mass-percent", 0.1f);
	m_fDensityScale = ReadPhysicsFloat(pNode, "density-scale", 1.0f);
	m_tTransform.m_vPos = ReadPhysicsVector(pNode, "offset", LTVector(0.0f, 0.0f, 0.0f));
	m_tTransform.m_rRot.Init();
	return CModelPhysicsShape::Read(pNode);
}

bool CPhysicsBox::Read(CLTANode* pNode)
{
	const LTRotation rIdentity;
	m_vHalfDims = ReadPhysicsVector(pNode, "half-dims", LTVector(0.0f, 0.0f, 0.0f));
	m_fMassPercent = ReadPhysicsFloat(pNode, "mass-percent", 0.1f);
	m_fDensityScale = ReadPhysicsFloat(pNode, "density-scale", 1.0f);
	m_tTransform.m_vPos = ReadPhysicsVector(pNode, "offset", LTVector(0.0f, 0.0f, 0.0f));
	m_tTransform.m_rRot = ReadPhysicsRotation(pNode, "orientation", rIdentity);
	return CModelPhysicsShape::Read(pNode);
}

bool CPhysicsCapsule::Read(CLTANode* pNode)
{
	const LTRotation rIdentity;
	m_fLength = ReadPhysicsFloat(pNode, "length", 0.0f);
	m_fRadius = ReadPhysicsFloat(pNode, "radius", 0.0f);
	m_fMassPercent = ReadPhysicsFloat(pNode, "mass-percent", 0.1f);
	m_fDensityScale = ReadPhysicsFloat(pNode, "density-scale", 1.0f);
	m_tTransform.m_vPos = ReadPhysicsVector(pNode, "offset", LTVector(0.0f, 0.0f, 0.0f));
	m_tTransform.m_rRot = ReadPhysicsRotation(pNode, "orientation", rIdentity);
	return CModelPhysicsShape::Read(pNode);
}


CModelPhysicsShape* CreatePhysicsShape(const char* pszType)
{
	if (LTStrICmp(pszType, "box") == 0)
		return new CPhysicsBox;
	if (LTStrICmp(pszType, "sphere") == 0)
		return new CPhysicsSphere;
	if (LTStrICmp(pszType, "capsule") == 0)
		return new CPhysicsCapsule;
	return NULL;
}


CModelConstraint::CModelConstraint() : m_bConstraintFlag(false)
{
}

void CModelConstraint::Write(CLTANodeBuilder& Builder) const
{
	WritePhysicsValue(Builder, "name", m_sName.c_str());
	WritePhysicsValue(Builder, "node1", m_sNode1.c_str());
	WritePhysicsValue(Builder, "position1", m_vPosition1);
	WritePhysicsValue(Builder, "node2", m_sNode2.c_str());
	WritePhysicsValue(Builder, "position2", m_vPosition2);
	WritePhysicsValue(Builder, "shape1", m_sShape1.c_str());
	WritePhysicsValue(Builder, "shape2", m_sShape2.c_str());
}

bool CModelConstraint::Read(CLTANode* pNode)
{
	m_sName = ReadPhysicsString(pNode, "name", "");
	m_sNode1 = ReadPhysicsString(pNode, "node1", "");
	m_vPosition1 = ReadPhysicsVector(pNode, "position1", LTVector(0.0f, 0.0f, 0.0f));
	m_sNode2 = ReadPhysicsString(pNode, "node2", "");
	m_vPosition2 = ReadPhysicsVector(pNode, "position2", LTVector(0.0f, 0.0f, 0.0f));
	m_sShape1 = ReadPhysicsString(pNode, "shape1", "");
	m_sShape2 = ReadPhysicsString(pNode, "shape2", "");
	return true;
}


void CPhysicsBallAndSocket::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "ball-and-socket");
}

bool CPhysicsBallAndSocket::Read(CLTANode* pNode)
{
	return CModelConstraint::Read(pNode);
}

void CPhysicsStiffSpring::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "stiff-spring");
	WritePhysicsValue(Builder, "spring-length", m_fLength);
}

bool CPhysicsStiffSpring::Read(CLTANode* pNode)
{
	m_fLength = ReadPhysicsFloat(pNode, "spring-length", 1.0f);
	return CModelConstraint::Read(pNode);
}

CPhysicsHinge::CPhysicsHinge() :
	m_vAxis1(0.0f, 1.0f, 0.0f),
	m_vAxis2(0.0f, 1.0f, 0.0f)
{
}

void CPhysicsHinge::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "hinge");
	WritePhysicsValue(Builder, "hinge-axis1", m_vAxis1);
	WritePhysicsValue(Builder, "hinge-axis2", m_vAxis2);
}

bool CPhysicsHinge::Read(CLTANode* pNode)
{
	m_vAxis1 = ReadPhysicsVector(pNode, "hinge-axis1", LTVector(0.0f, 1.0f, 0.0f));
	m_vAxis2 = ReadPhysicsVector(pNode, "hinge-axis2", LTVector(0.0f, 1.0f, 0.0f));
	return CModelConstraint::Read(pNode);
}

CPhysicsLimitedHinge::CPhysicsLimitedHinge() :
	m_vAxis1(0.0f, 1.0f, 0.0f),
	m_vAxis2(0.0f, 1.0f, 0.0f),
	m_vForward1(1.0f, 0.0f, 0.0f),
	m_vForward2(1.0f, 0.0f, 0.0f),
	m_fAngleMin(45.0f),
	m_fAngleMax(45.0f),
	m_fFriction(0.0f)
{
}

void CPhysicsLimitedHinge::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "limited-hinge");
	WritePhysicsValue(Builder, "hinge-axis1", m_vAxis1);
	WritePhysicsValue(Builder, "hinge-axis2", m_vAxis2);
	WritePhysicsValue(Builder, "hinge-forward1", m_vForward1);
	WritePhysicsValue(Builder, "hinge-forward2", m_vForward2);
	WritePhysicsValue(Builder, "angle-min", m_fAngleMin);
	WritePhysicsValue(Builder, "angle-max", m_fAngleMax);
	WritePhysicsValue(Builder, "friction", m_fFriction);
}

bool CPhysicsLimitedHinge::Read(CLTANode* pNode)
{
	m_vAxis1 = ReadPhysicsVector(pNode, "hinge-axis1", LTVector(0.0f, 1.0f, 0.0f));
	m_vAxis2 = ReadPhysicsVector(pNode, "hinge-axis2", LTVector(0.0f, 1.0f, 0.0f));
	m_vForward1 = ReadPhysicsVector(pNode, "hinge-forward1", LTVector(1.0f, 0.0f, 0.0f));
	m_vForward2 = ReadPhysicsVector(pNode, "hinge-forward2", LTVector(1.0f, 0.0f, 0.0f));
	m_fAngleMin = ReadPhysicsFloat(pNode, "angle-min", 45.0f);
	m_fAngleMax = ReadPhysicsFloat(pNode, "angle-max", 45.0f);
	m_fFriction = ReadPhysicsFloat(pNode, "friction", 0.0f);
	return CModelConstraint::Read(pNode);
}

CPhysicsRagdoll::CPhysicsRagdoll() :
	m_vPlaneAxis1(0.0f, 1.0f, 0.0f),
	m_vPlaneAxis2(0.0f, 1.0f, 0.0f),
	m_vTwistAxis1(1.0f, 0.0f, 0.0f),
	m_vTwistAxis2(1.0f, 0.0f, 0.0f),
	m_fTwistMin(45.0f),
	m_fTwistMax(45.0f),
	m_fConeMin(45.0f),
	m_fConeMax(45.0f),
	m_fPosAngle(45.0f),
	m_fNegAngle(45.0f),
	m_fConeHalfRange(0.0f)
{
}

void CPhysicsRagdoll::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "ragdoll");
	WritePhysicsValue(Builder, "plane-axis1", m_vPlaneAxis1);
	WritePhysicsValue(Builder, "plane-axis2", m_vPlaneAxis2);
	WritePhysicsValue(Builder, "twist-axis1", m_vTwistAxis1);
	WritePhysicsValue(Builder, "twist-axis2", m_vTwistAxis2);
	WritePhysicsValue(Builder, "twist-min", m_fTwistMin);
	WritePhysicsValue(Builder, "twist-max", m_fTwistMax);
	WritePhysicsValue(Builder, "cone-min", m_fConeMin);
	WritePhysicsValue(Builder, "cone-max", m_fConeMax);
	WritePhysicsValue(Builder, "pos-angle", m_fPosAngle);
	WritePhysicsValue(Builder, "neg-angle", m_fNegAngle);
	WritePhysicsValue(Builder, "friction", m_fFriction);
}

bool CPhysicsRagdoll::Read(CLTANode* pNode)
{
	m_vPlaneAxis1 = ReadPhysicsVector(pNode, "plane-axis1", LTVector(0.0f, 1.0f, 0.0f));
	m_vPlaneAxis2 = ReadPhysicsVector(pNode, "plane-axis2", LTVector(0.0f, 1.0f, 0.0f));
	m_vTwistAxis1 = ReadPhysicsVector(pNode, "twist-axis1", LTVector(1.0f, 0.0f, 0.0f));
	m_vTwistAxis2 = ReadPhysicsVector(pNode, "twist-axis2", LTVector(1.0f, 0.0f, 0.0f));
	m_fTwistMin = ReadPhysicsFloat(pNode, "twist-min", 45.0f);
	m_fTwistMax = ReadPhysicsFloat(pNode, "twist-max", 45.0f);
	m_fConeMin = ReadPhysicsFloat(pNode, "cone-min", 0.0f);
	m_fConeMax = ReadPhysicsFloat(pNode, "cone-max", 0.0f);
	m_fPosAngle = ReadPhysicsFloat(pNode, "pos-angle", 45.0f);
	m_fNegAngle = ReadPhysicsFloat(pNode, "neg-angle", 45.0f);
	m_fFriction = ReadPhysicsFloat(pNode, "friction", 0.0f);
	m_fConeHalfRange = (m_fConeMax - m_fConeMin) * 0.5f;
	return CModelConstraint::Read(pNode);
}

CPhysicsWheel::CPhysicsWheel() :
	m_vRotationAxis1(0.0f, 1.0f, 0.0f),
	m_vRotationAxis2(0.0f, 1.0f, 0.0f),
	m_vSuspensionAxis2(1.0f, 0.0f, 0.0f),
	m_fSuspensionMin(0.0f),
	m_fSuspensionMax(0.0f),
	m_fSuspensionStrength(0.0f),
	m_fSuspensionDamping(0.0f)
{
}

void CPhysicsWheel::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "wheel");
	WritePhysicsValue(Builder, "rotation-axis1", m_vRotationAxis1);
	WritePhysicsValue(Builder, "rotation-axis2", m_vRotationAxis2);
	WritePhysicsValue(Builder, "suspension-axis2", m_vSuspensionAxis2);
	WritePhysicsValue(Builder, "suspension-min", m_fSuspensionMin);
	WritePhysicsValue(Builder, "suspension-max", m_fSuspensionMax);
	WritePhysicsValue(Builder, "suspension-strength", m_fSuspensionStrength);
	WritePhysicsValue(Builder, "suspension-damping", m_fSuspensionDamping);
}

bool CPhysicsWheel::Read(CLTANode* pNode)
{
	m_vRotationAxis1 = ReadPhysicsVector(pNode, "rotation-axis1", LTVector(0.0f, 1.0f, 0.0f));
	m_vRotationAxis2 = ReadPhysicsVector(pNode, "rotation-axis2", LTVector(0.0f, 1.0f, 0.0f));
	m_vSuspensionAxis2 = ReadPhysicsVector(pNode, "suspension-axis2", LTVector(1.0f, 0.0f, 0.0f));
	m_fSuspensionMin = ReadPhysicsFloat(pNode, "suspension-min", 0.0f);
	m_fSuspensionMax = ReadPhysicsFloat(pNode, "suspension-max", 0.0f);
	m_fSuspensionStrength = ReadPhysicsFloat(pNode, "suspension-strength", 0.0f);
	m_fSuspensionDamping = ReadPhysicsFloat(pNode, "suspension-damping", 0.0f);
	return CModelConstraint::Read(pNode);
}

CPhysicsPrismatic::CPhysicsPrismatic() :
	m_vMovementAxis1(0.0f, 1.0f, 0.0f),
	m_vMovementAxis2(0.0f, 1.0f, 0.0f),
	m_vMovementPerp1(1.0f, 0.0f, 0.0f),
	m_vMovementPerp2(1.0f, 0.0f, 0.0f),
	m_fMovementMin(0.0f),
	m_fMovementMax(0.0f),
	m_fFriction(0.0f)
{
}

void CPhysicsPrismatic::Write(CLTANodeBuilder& Builder) const
{
	CModelConstraint::Write(Builder);
	WritePhysicsValue(Builder, "type", "prismatic");
	WritePhysicsValue(Builder, "movement-axis1", m_vMovementAxis1);
	WritePhysicsValue(Builder, "movement-axis2", m_vMovementAxis2);
	WritePhysicsValue(Builder, "movement-perp1", m_vMovementPerp1);
	WritePhysicsValue(Builder, "movement-perp2", m_vMovementPerp2);
	WritePhysicsValue(Builder, "movement-min", m_fMovementMin);
	WritePhysicsValue(Builder, "movement-max", m_fMovementMax);
	WritePhysicsValue(Builder, "friction", m_fFriction);
}

bool CPhysicsPrismatic::Read(CLTANode* pNode)
{
	m_vMovementAxis1 = ReadPhysicsVector(pNode, "movement-axis1", LTVector(0.0f, 1.0f, 0.0f));
	m_vMovementAxis2 = ReadPhysicsVector(pNode, "movement-axis2", LTVector(0.0f, 1.0f, 0.0f));
	m_vMovementPerp1 = ReadPhysicsVector(pNode, "movement-perp1", LTVector(1.0f, 0.0f, 0.0f));
	m_vMovementPerp2 = ReadPhysicsVector(pNode, "movement-perp2", LTVector(1.0f, 0.0f, 0.0f));
	m_fMovementMin = ReadPhysicsFloat(pNode, "movement-min", 0.0f);
	m_fMovementMax = ReadPhysicsFloat(pNode, "movement-max", 0.0f);
	m_fFriction = ReadPhysicsFloat(pNode, "friction", 0.0f);
	return CModelConstraint::Read(pNode);
}

CModelConstraint* CreatePhysicsConstraint(const char* pszType)
{
	if (LTStrICmp(pszType, "ball-and-socket") == 0)
		return new CPhysicsBallAndSocket;
	if (LTStrICmp(pszType, "stiff-spring") == 0)
		return new CPhysicsStiffSpring;
	if (LTStrICmp(pszType, "hinge") == 0)
		return new CPhysicsHinge;
	if (LTStrICmp(pszType, "limited-hinge") == 0)
		return new CPhysicsLimitedHinge;
	if (LTStrICmp(pszType, "ragdoll") == 0)
		return new CPhysicsRagdoll;
	if (LTStrIEquals(pszType, "wheel"))
		return new CPhysicsWheel;
	if (LTStrIEquals(pszType, "prismatic"))
		return new CPhysicsPrismatic;
	return NULL;
}


CModelPhysics::CModelPhysics() :
	m_fVisibilityRadius(0.0f),
	m_fWeight(1.0f),
	m_fDensity(1.1f)
{
}

CModelPhysics::~CModelPhysics()
{
	FreeConstraints();
	FreeWeightSets();
}

void CModelPhysics::FreeConstraints()
{
	for (std::vector<CModelConstraint*>::iterator it = m_Constraints.begin(); it != m_Constraints.end(); it++)
		delete *it;
	m_Constraints.clear();
}

void CModelPhysics::FreeWeightSets()
{
	for (std::vector<CPhysicsWeightSet*>::iterator it = m_PhysicsWeightSets.begin(); it != m_PhysicsWeightSets.end(); it++)
		delete *it;
	m_PhysicsWeightSets.clear();
}

bool CModelPhysics::ReadConstraint(CLTANode* pNode)
{
	const char* pszType = ReadPhysicsString(pNode, "type", NULL);
	if (!pszType)
		return false;

	CModelConstraint* pConstraint = CreatePhysicsConstraint(pszType);
	if (!pConstraint)
		return false;

	if (!pConstraint->Read(pNode))
	{
		delete pConstraint;
		return false;
	}

	m_Constraints.push_back(pConstraint);
	return true;
}

bool CModelPhysics::ReadWeightSets(Model* pModel, CLTANode* pNode)
{
	FreeWeightSets();

	for (uint32 i = 1; i < pNode->GetNumElements(); ++i)
	{
		CLTANode* pEntry = pNode->GetElement(i);
		if (!IsNamedList(pEntry, "physics-weight-set"))
			continue;

		CPhysicsWeightSet* pSet = new CPhysicsWeightSet;
		if (!pSet)
			return false;

		if (!pSet->Read(pModel, pEntry))
		{
			delete pSet;
			return false;
		}
		m_PhysicsWeightSets.push_back(pSet);
	}
	return true;
}

SNodePhysicsProperties::SNodePhysicsProperties() :
	m_fCoefficientOfRestitution(0.4f),
	m_fFriction(0.5f),
	m_nCollisionGroup(0)
{
}

SNodePhysicsProperties::~SNodePhysicsProperties()
{
	FreeShapes();
}

void SNodePhysicsProperties::FreeShapes()
{
	for (std::vector<CModelPhysicsShape*>::iterator it = m_Shapes.begin(); it != m_Shapes.end(); it++)
		delete *it;
	m_Shapes.clear();
}

void SNodePhysicsProperties::AddShape(CModelPhysicsShape* pShape)
{
	if (pShape)
		m_Shapes.push_back(pShape);
}

bool SNodePhysicsProperties::ReadShape(CLTANode* pNode)
{
	const char* pszType = ReadPhysicsString(pNode, "type", NULL);
	if (!pszType)
		return false;

	CModelPhysicsShape* pShape = CreatePhysicsShape(pszType);
	if (!pShape)
		return false;

	if (!pShape->Read(pNode))
	{
		delete pShape;
		return false;
	}

	AddShape(pShape);
	return true;
}

void SNodePhysicsProperties::Read(CLTANode* pNode)
{
	m_fCoefficientOfRestitution = ReadPhysicsFloat(pNode, "cor", 0.4f);
	m_fFriction = ReadPhysicsFloat(pNode, "friction", 0.5f);
	m_nCollisionGroup = ReadPhysicsInt(pNode, "collision-group", 0);
}

void CModelPhysics::ReadProperties(CLTANode* pNode)
{
	m_fWeight = ReadPhysicsFloat(pNode, "model-weight", 1.0f);
	m_fDensity = ReadPhysicsFloat(pNode, "model-density", 1.1f);
	m_sVisibilityNode = ReadPhysicsString(pNode, "vis-node", "");
	m_fVisibilityRadius = ReadPhysicsFloat(pNode, "vis-radius", 0.0f);
}

CPhysicsWeightSet::~CPhysicsWeightSet()
{
}

void CPhysicsWeightSet::SetNumNodes(uint32 nNumNodes)
{
	m_NodeWeights.resize(nNumNodes, SNodeWeight());
}

bool CPhysicsWeightSet::Read(Model* pModel, CLTANode* pNode)
{
	SetNumNodes(pModel->NumNodes());
	SetName(ReadPhysicsString(pNode, "name", "INVALID"));

	CLTANode* pNodeList = CLTAUtil::ShallowFindList(pNode, "node-list");
	if (pNodeList)
	{
		for (uint32 nNode = 1; nNode < pNodeList->GetNumElements(); ++nNode)
		{
			CLTANode* pWeight = pNodeList->GetElement(nNode);
			if (!IsNamedList(pWeight, "node-weight"))
				continue;

			const char* pszNode = ReadPhysicsString(pWeight, "node", "");
			uint32 nNodeIndex = 0;
			if (pModel->FindNode(pszNode, &nNodeIndex))
			{
				m_NodeWeights[nNodeIndex].m_bPhysics = ReadPhysicsInt(pWeight, "physics", 0) != 0;
				m_NodeWeights[nNodeIndex].m_fVelocityGain = ReadPhysicsFloat(pWeight, "velocity-gain", 1.0f);
				m_NodeWeights[nNodeIndex].m_fHierarchyGain = ReadPhysicsFloat(pWeight, "hierarchy-gain", 0.0f);
			}
		}
	}
	return true;
}

void SNodePhysicsProperties::Write(CLTANodeBuilder& Builder) const
{
	WritePhysicsValue(Builder, "cor", m_fCoefficientOfRestitution);
	WritePhysicsValue(Builder, "friction", m_fFriction);
	WritePhysicsValue(Builder, "collision-group", (int32)m_nCollisionGroup);
}

void CModelPhysics::WriteProperties(CLTANodeBuilder& Builder) const
{
	WritePhysicsValue(Builder, "model-weight", m_fWeight);
	WritePhysicsValue(Builder, "model-density", m_fDensity);
	WritePhysicsValue(Builder, "vis-node", m_sVisibilityNode.c_str());
	WritePhysicsValue(Builder, "vis-radius", m_fVisibilityRadius);
}

void SNodePhysicsProperties::WriteShapes(CLTANodeBuilder& Builder) const
{
	for (std::vector<CModelPhysicsShape*>::const_iterator it = m_Shapes.begin(); it != m_Shapes.end(); it++)
	{
		Builder.Push("physics-shape");
		(*it)->Write(Builder);
		Builder.Pop();
	}
}

void CModelPhysics::WriteConstraints(CLTANodeBuilder& Builder) const
{
	for (std::vector<CModelConstraint*>::const_iterator it = m_Constraints.begin(); it != m_Constraints.end(); it++)
	{
		if (!*it)
			continue;

		Builder.Push("constraint");
		(*it)->Write(Builder);
		Builder.Pop();
	}
}

void CPhysicsWeightSet::Write(Model* pModel, CLTANodeBuilder& Builder) const
{
	WritePhysicsValue(Builder, "name", GetName());

	Builder.Push("node-list");
	for (uint32 nNode = 0; nNode < m_NodeWeights.size(); nNode++)
	{
		Builder.Push("node-weight");
		WritePhysicsValue(Builder, "node", pModel->m_FlatNodeList.GetArray()[nNode]->GetName());
		WritePhysicsValue(Builder, "physics", (int32)m_NodeWeights[nNode].m_bPhysics);
		WritePhysicsValue(Builder, "velocity-gain", m_NodeWeights[nNode].m_fVelocityGain);
		WritePhysicsValue(Builder, "hierarchy-gain", m_NodeWeights[nNode].m_fHierarchyGain);
		Builder.Pop();
	}
	Builder.Pop();
}

void CModelPhysics::WriteWeightSets(Model* pModel, CLTANodeBuilder& Builder) const
{
	for (std::vector<CPhysicsWeightSet*>::const_iterator it = m_PhysicsWeightSets.begin(); it != m_PhysicsWeightSets.end(); it++)
	{
		CPhysicsWeightSet* pSet = *it;
		if (!pSet)
			continue;

		Builder.Push("physics-weight-set");
		pSet->Write(pModel, Builder);
		Builder.Pop();
	}
}
