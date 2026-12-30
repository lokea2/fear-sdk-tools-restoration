// physicsshapes.h : the physics shape and constraint types read from the LTA
// (modelphysics.cpp) and packed by Physics_Packer.cpp. Retail keeps them out of
// the headers that model.h pulls in (ltaModel's code depends on it); the file
// name is not known.

#ifndef __PHYSICSSHAPES_H__
#define __PHYSICSSHAPES_H__

#include "modelphysics.h"

class CModelPhysicsShape
{
public:
	enum EType { eShape_Sphere, eShape_Box, eShape_Capsule };

	CModelPhysicsShape() : m_fMassPercent(0.1f), m_fDensityScale(1.0f), m_bShapeFlag(false)
	{
		m_tTransform.Init();
	}

	virtual ~CModelPhysicsShape() {}
	virtual EType GetType() const = 0;
	virtual void Write(CLTANodeBuilder& Builder) const = 0;
	virtual bool Read(CLTANode* pNode) = 0;

	std::string m_sName;
	float m_fMassPercent;
	float m_fDensityScale;
	LTRigidTransform m_tTransform;
	// The retail constructors clear this flag. The LTA readers and writers do not use it.
	bool m_bShapeFlag;
};

class CPhysicsSphere : public CModelPhysicsShape
{
public:
	CPhysicsSphere();
	virtual EType GetType() const { return eShape_Sphere; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	float m_fRadius;
};

class CPhysicsBox : public CModelPhysicsShape
{
public:
	CPhysicsBox();
	virtual EType GetType() const { return eShape_Box; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	LTVector m_vHalfDims;
};

class CPhysicsCapsule : public CModelPhysicsShape
{
public:
	CPhysicsCapsule();
	virtual EType GetType() const { return eShape_Capsule; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	float m_fLength;
	float m_fRadius;
};

class CPhysicsBallAndSocket : public CModelConstraint
{
public:
	virtual ~CPhysicsBallAndSocket() {}
	virtual EType GetType() const { return eConstraint_BallAndSocket; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);
};

class CPhysicsStiffSpring : public CModelConstraint
{
public:
	CPhysicsStiffSpring() : m_fLength(1.0f) {}
	virtual ~CPhysicsStiffSpring() {}
	virtual EType GetType() const { return eConstraint_StiffSpring; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	float m_fLength;
};

class CPhysicsHinge : public CModelConstraint
{
public:
	CPhysicsHinge();
	virtual ~CPhysicsHinge() {}
	virtual EType GetType() const { return eConstraint_Hinge; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	LTVector m_vAxis1;
	LTVector m_vAxis2;
};

class CPhysicsLimitedHinge : public CModelConstraint
{
public:
	CPhysicsLimitedHinge();
	virtual ~CPhysicsLimitedHinge() {}
	virtual EType GetType() const { return eConstraint_LimitedHinge; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	LTVector m_vAxis1;
	LTVector m_vAxis2;
	LTVector m_vForward1;
	LTVector m_vForward2;
	float m_fAngleMin;
	float m_fAngleMax;
	float m_fFriction;
};

class CPhysicsRagdoll : public CModelConstraint
{
public:
	CPhysicsRagdoll();
	virtual ~CPhysicsRagdoll() {}
	virtual EType GetType() const { return eConstraint_Ragdoll; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	LTVector m_vPlaneAxis1;
	LTVector m_vPlaneAxis2;
	LTVector m_vTwistAxis1;
	LTVector m_vTwistAxis2;
	float m_fTwistMin;
	float m_fTwistMax;
	float m_fConeMin;
	float m_fConeMax;
	float m_fFriction;
	float m_fPosAngle;
	float m_fNegAngle;
	float m_fConeHalfRange;
};

class CPhysicsWheel : public CModelConstraint
{
public:
	CPhysicsWheel();
	virtual ~CPhysicsWheel() {}
	virtual EType GetType() const { return eConstraint_Wheel; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	LTVector m_vRotationAxis1;
	LTVector m_vRotationAxis2;
	LTVector m_vSuspensionAxis2;
	float m_fSuspensionMin;
	float m_fSuspensionMax;
	float m_fSuspensionStrength;
	float m_fSuspensionDamping;
};

class CPhysicsPrismatic : public CModelConstraint
{
public:
	CPhysicsPrismatic();
	virtual ~CPhysicsPrismatic() {}
	virtual EType GetType() const { return eConstraint_Prismatic; }
	virtual void Write(CLTANodeBuilder& Builder) const;
	virtual bool Read(CLTANode* pNode);

	LTVector m_vMovementAxis1;
	LTVector m_vMovementAxis2;
	LTVector m_vMovementPerp1;
	LTVector m_vMovementPerp2;
	float m_fMovementMin;
	float m_fMovementMax;
	float m_fFriction;
};

#endif // __PHYSICSSHAPES_H__
