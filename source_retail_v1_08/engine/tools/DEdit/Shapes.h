//------------------------------------------------------------------
// Shapes.h
//
// Creates the points of simple shapes, they are used to display the physics
//------------------------------------------------------------------
#ifndef __SHAPES_H__
#define __SHAPES_H__

#include "ltbasedefs.h"
#include <vector>

typedef std::vector<LTVector> TPointList;

class CShapes
{
public:

	//a part of a ring around the Z axis, as a triangle strip
	static bool CreateFlatArc(float fStartAngle, float fEndAngle, float fOuterRadius, float fInnerRadius, uint32 dwSides, TPointList& Points);

	//a rectangle that is perpendicular to the X axis, as a triangle strip and as a list of lines
	static bool CreatePlane(float fWidth, float fHeight, uint32 dwWidthPoints, uint32 dwHeightPoints, TPointList& Points);
	static bool CreatePlaneWireframe(float fWidth, float fHeight, uint32 dwWidthPoints, uint32 dwHeightPoints, TPointList& Points);

	//a cylinder along the Z axis, as a triangle strip and as a list of lines
	static bool CreateOpenCylinder(float fStartRadius, float fEndRadius, float fLength, uint32 dwSides, TPointList& Points);
	static bool CreateOpenCylinderWireframe(float fStartRadius, float fEndRadius, float fLength, uint32 dwSides, TPointList& Points);

	//a cone along the Z axis, as a triangle fan
	static bool CreateCone(float fRadius, float fHeight, uint32 dwSides, TPointList& Points);

	//a capsule along the Y axis, as a list of lines
	static bool CreateCapsuleWireframe(float fRadius, float fLength, uint32 dwRings, uint32 dwSides, TPointList& Points);
};

#endif
