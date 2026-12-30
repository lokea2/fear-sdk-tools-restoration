// Havok (third-party physics library): mass properties of a convex vertex
// hull, from the volume integrals of B. Mirtich's polyhedral mass properties
// method.
#ifndef HK_INERTIA_TENSOR_COMPUTER_H
#define HK_INERTIA_TENSOR_COMPUTER_H

#include "hkmath_fpu.h"

struct hkGeometry;

struct hkMassProperties
{
	hkMassProperties() : m_volume(0), m_mass(0)
	{
		m_centerOfMass.setZero4();
		m_inertiaTensor.setZero();
	}

	hkReal m_volume;
	hkReal m_mass;
	hkVector4 m_centerOfMass;
	hkMatrix3 m_inertiaTensor;
};

class hkInertiaTensorComputer
{
public:
	// fails (returns 1) for a mass that is not positive
	static int __cdecl computeVertexHullVolumeMassProperties(const hkReal *vertexIn, int striding, int numVertices, hkReal mass, hkMassProperties &result);
	static int __cdecl computeGeometryVolumeMassProperties(const hkGeometry *geom, hkReal mass, hkMassProperties &result);
};

#endif
