// Shapes.h : builds the vertices of simple shapes.

#ifndef __SHAPES_H__
#define __SHAPES_H__

#include <vector>
#include "ltbasetypes.h"

class CShapes
{
public:

	// The tip is at the origin, the cone opens along Z. Triangle fan.
	static bool CreateCone(float fRadius, float fHeight, uint32 dwSides, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals);

	// Along Z. Triangle strip.
	static bool CreateOpenCylinder(float fRadius1, float fRadius2, float fHeight, uint32 dwSides, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals);
	static bool CreateOpenCylinderWireframe(float fRadius1, float fRadius2, float fHeight, uint32 dwSides, std::vector<LTVector>* pVertices);

	// In the XY plane. Triangle strip.
	static bool CreateFlatArc(float fStartAngle, float fEndAngle, float fRadius1, float fRadius2, uint32 dwSides, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals);
	static bool CreateFlatArcWireframe(float fStartAngle, float fEndAngle, float fRadius1, float fRadius2, uint32 dwSides, std::vector<LTVector>* pVertices);

	// Centered at the origin. Triangle strip.
	static bool CreatePlaneYZ(float fWidth, float fHeight, uint32 dwWidthSegments, uint32 dwHeightSegments, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals);
	static bool CreatePlaneYZWireframe(float fWidth, float fHeight, uint32 dwWidthSegments, uint32 dwHeightSegments, std::vector<LTVector>* pVertices);

	// Along Y, fLength is the distance between the centers of the caps. Lines.
	static bool CreateCapsuleWireframe(float fRadius, float fLength, uint32 dwSegments, uint32 dwSides, std::vector<LTVector>* pVertices);
};

#endif // __SHAPES_H__
