// Havok (third-party physics library): the MOPP compiler's fitting tolerances.
#include "mopp_compiler_parts.h"

// @retail 0x1006b800
hkReal hkMoppCompilerInput::getAbsoluteFitToleranceOfTriangles() const
{
	return m_absoluteFitToleranceOfTriangles;
}

// @retail 0x1006b810
hkReal hkMoppCompilerInput::getRelativeFitToleranceOfInternalNodes() const
{
	return m_relativeFitToleranceOfInternalNodes;
}

// @retail 0x1006b820
hkReal hkMoppCompilerInput::getAbsoluteFitToleranceOfInternalNodes() const
{
	return m_absoluteFitToleranceOfInternalNodes;
}

// @retail 0x1006b830
hkMoppCompilerInput::hkMoppCompilerInput()
	: hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED)
{
	m_absoluteFitToleranceOfTriangles = 0.3f;
	m_relativeFitToleranceOfInternalNodes = 0.4f;
	m_absoluteFitToleranceOfInternalNodes = 0.1f;
	m_absoluteFitToleranceOfAxisAlignedTriangles(0) = 0.05f;
	m_absoluteFitToleranceOfAxisAlignedTriangles.y = 0.05f;
	m_absoluteFitToleranceOfAxisAlignedTriangles.z = 0.05f;
	m_absoluteFitToleranceOfAxisAlignedTriangles.w = 0.0f;
	m_useShapeKeys = true;
	m_enablePrimitiveSplitting = true;
}

// retail 0x1006b8a0, folded with hkTriangleShape::getFirstVertex (both copy the
// vector at +0x10)
hkVector4 hkMoppCompilerInput::getAbsoluteFitToleranceOfAxisAlignedTriangles() const
{
	return m_absoluteFitToleranceOfAxisAlignedTriangles;
}
