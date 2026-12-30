#ifndef PHYSICS_SHAPE_TYPES_H
#define PHYSICS_SHAPE_TYPES_H

#include <vector>
#include "lttransform.h"

enum EPhysicsShape
{
	ePhysicsShapeNone,
	ePhysicsShapeSphere,
	ePhysicsShapeOBB,
	ePhysicsShapeHull,
	ePhysicsShapeMesh
};

enum EExplicitPhysicsShape
{
	eExplicitSphere,
	eExplicitOBB,
	eExplicitCapsule
};

struct SPrePhysicsShape
{
	float m_fMass;
	float m_fDensity;
	EExplicitPhysicsShape m_eShape;
	LTRigidTransform m_tTransform;
	LTVector m_vDimensions;
};

struct SPhysicsShapeList
{
	EPhysicsShape m_eShape;
	float m_fMass;
	float m_fDensity;
	std::vector<SPrePhysicsShape> m_ShapeList;
};

typedef char PhysicsShapeListSizeCheck[sizeof(SPhysicsShapeList) == 28 ? 1 : -1];
typedef char PrePhysicsShapeSizeCheck[sizeof(SPrePhysicsShape) == 52 ? 1 : -1];

#endif
