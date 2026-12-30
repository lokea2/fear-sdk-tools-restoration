//------------------------------------------------------------------
// Shapes.cpp
//
// Creates the points of simple shapes, they are used to display the physics
//------------------------------------------------------------------
#include "bdefs.h"
#include "shapes.h"










//a part of a ring around the Z axis, as a triangle strip
bool CShapes::CreateFlatArc(float fStartAngle, float fEndAngle, float fOuterRadius, float fInnerRadius, uint32 dwSides, TPointList& Points)
{
	LTASSERT(dwSides >= 1, __FUNCTION__);
	if(dwSides < 1)
		return false;

	for(uint32 dwSide = 0; dwSide <= dwSides; dwSide++)
	{
		float fT = (float)dwSide / (float)dwSides;
		float fAngle = (1.0f - fT) * fStartAngle + fT * fEndAngle;
		fAngle += MATH_HALFPI;

		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		Points.push_back(LTVector(fCos * fInnerRadius, fSin * fInnerRadius, 0.0f));
		Points.push_back(LTVector(fCos * fOuterRadius, fSin * fOuterRadius, 0.0f));
	}

	return true;
}

//a rectangle that is perpendicular to the X axis, as a triangle strip
bool CShapes::CreatePlane(float fWidth, float fHeight, uint32 dwWidthPoints, uint32 dwHeightPoints, TPointList& Points)
{
	Points.clear();

	float fWidthStep	= fWidth / (float)(dwWidthPoints + 1);
	float fHeightStep	= fHeight / (float)(dwHeightPoints + 1);

	uint32 dwRow = 0;

	float fHalfWidth	= fWidth * 0.5f;
	float fHalfHeight	= fHeight * 0.5f;

	for(float fY = -fHalfHeight; fY < fHalfHeight; fY += fHeightStep)
	{
		//change the direction of every other row so that the strip is not interrupted
		if(!(dwRow & 1))
		{
			for(float fX = -fHalfWidth; fX < fHalfWidth; fX += fWidthStep)
			{
				Points.push_back(LTVector(0.0f, fX, fY));
				Points.push_back(LTVector(0.0f, fX, fY + fHeightStep));
			}

			Points.push_back(LTVector(0.0f, fHalfWidth, fY));
			Points.push_back(LTVector(0.0f, fHalfWidth, fY + fHeightStep));
		}
		else
		{
			for(float fX = fHalfWidth; fX > -fHalfWidth; fX -= fWidthStep)
			{
				Points.push_back(LTVector(0.0f, fX, fY));
				Points.push_back(LTVector(0.0f, fX, fY + fHeightStep));
			}

			Points.push_back(LTVector(0.0f, -fHalfWidth, fY));
			Points.push_back(LTVector(0.0f, -fHalfWidth, fY + fHeightStep));
		}

		dwRow++;
	}

	return true;
}

//a rectangle that is perpendicular to the X axis, as a list of lines
bool CShapes::CreatePlaneWireframe(float fWidth, float fHeight, uint32 dwWidthPoints, uint32 dwHeightPoints, TPointList& Points)
{
	Points.clear();

	float fWidthStep	= fWidth / (float)(dwWidthPoints + 1);
	float fHeightStep	= fHeight / (float)(dwHeightPoints + 1);

	float fHalfWidth	= fWidth * 0.5f;
	float fHalfHeight	= fHeight * 0.5f;

	for(float fY = -fHalfHeight; fY < fHalfHeight; fY += fHeightStep)
	{
		LTVector vStart(0.0f, -fHalfWidth, fY);
		LTVector vEnd(0.0f, fHalfWidth, fY);
		Points.push_back(vStart);
		Points.push_back(vEnd);
	}

	LTVector vStart2(0.0f, -fHalfWidth, fHalfHeight);
	LTVector vEnd2(0.0f, fHalfWidth, fHalfHeight);
	Points.push_back(vStart2);
	Points.push_back(vEnd2);

	for(float fX = -fHalfWidth; fX < fHalfWidth; fX += fWidthStep)
	{
		LTVector vStart(0.0f, fX, -fHalfHeight);
		LTVector vEnd(0.0f, fX, fHalfHeight);
		Points.push_back(vStart);
		Points.push_back(vEnd);
	}

	LTVector vStart4(0.0f, fHalfWidth, -fHalfHeight);
	LTVector vEnd4(0.0f, fHalfWidth, fHalfHeight);
	Points.push_back(vStart4);
	Points.push_back(vEnd4);

	return true;
}



















//a cylinder along the Z axis, as a triangle strip
bool CShapes::CreateOpenCylinder(float fStartRadius, float fEndRadius, float fLength, uint32 dwSides, TPointList& Points)
{
	LTASSERT(dwSides >= 2, __FUNCTION__);
	if(dwSides < 2)
		return false;

	Points.clear();

	for(uint32 dwSide = 0; dwSide <= dwSides; dwSide++)
	{
		float fAngle = (float)dwSide * MATH_CIRCLE / (float)dwSides;
		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		Points.push_back(LTVector(fCos * fStartRadius, fSin * fStartRadius, 0.0f));
		Points.push_back(LTVector(fCos * fEndRadius, fSin * fEndRadius, fLength));
	}

	return true;
}
















//a cylinder along the Z axis, as a list of lines
bool CShapes::CreateOpenCylinderWireframe(float fStartRadius, float fEndRadius, float fLength, uint32 dwSides, TPointList& Points)
{
	LTASSERT(dwSides >= 2, __FUNCTION__);
	if(dwSides < 2)
		return false;

	Points.clear();

	LTVector vPrevStart, vPrevEnd;

	for(uint32 dwSide = 0; dwSide <= dwSides; dwSide++)
	{
		float fAngle = (float)dwSide * MATH_CIRCLE / (float)dwSides;
		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		LTVector vStart(fCos * fStartRadius, fSin * fStartRadius, 0.0f);
		Points.push_back(vStart);
		LTVector vEnd(fCos * fEndRadius, fSin * fEndRadius, fLength);
		Points.push_back(vEnd);

		if(dwSide != 0)
		{
			Points.push_back(vPrevStart);
			Points.push_back(vStart);
			Points.push_back(vPrevEnd);
			Points.push_back(vEnd);
		}

		vPrevStart = vStart;
		vPrevEnd = vEnd;
	}

	return true;
}


















//a cone along the Z axis, as a triangle fan
bool CShapes::CreateCone(float fRadius, float fHeight, uint32 dwSides, TPointList& Points)
{
	LTASSERT(dwSides >= 2, __FUNCTION__);
	if(dwSides < 2)
		return false;

	Points.clear();

	LTVector vPoint(0.0f, 0.0f, 0.0f);
	Points.push_back(vPoint);

	vPoint.z = fHeight;
	for(uint32 dwSide = 0; dwSide <= dwSides; dwSide++)
	{
		float fAngle = (float)dwSide * MATH_CIRCLE / (float)dwSides;
		vPoint.x = cosf(fAngle) * fRadius;
		vPoint.y = sinf(fAngle) * fRadius;
		Points.push_back(vPoint);
	}

	return true;
}

//a capsule along the Y axis, as a list of lines
bool CShapes::CreateCapsuleWireframe(float fRadius, float fLength, uint32 dwRings, uint32 dwSides, TPointList& Points)
{
	float fHalfLength = fLength * 0.5f;

	LTVector vPoint, vPrev;
	TPointList Previous;
	TPointList Current;

	uint32 dwCapRings = dwSides / 2;
	

	//the upper cap
	for(uint32 dwRing = 0; dwRing < dwCapRings; dwRing++)
	{
		vPoint.y = sinf((float)dwRing * MATH_HALFPI / (float)dwCapRings) * fRadius;
		float fRingRadius = cosf(LTArcSin(vPoint.y / fRadius)) * fRadius;

		vPoint.y += fHalfLength;
		vPrev.y = vPoint.y;
		vPrev.x = fRingRadius;
		vPrev.z = 0.0f;
		Current.resize(0);
		Current.push_back(vPrev);

		for(uint32 dwSide = 1; dwSide <= dwSides; dwSide++)
		{
			float fAngle = (float)dwSide * MATH_CIRCLE / (float)dwSides;
			vPoint.x = cosf(fAngle) * fRingRadius;
			vPoint.z = sinf(fAngle) * fRingRadius;

			Points.push_back(vPrev);
			Points.push_back(vPoint);

			//connect it with the previous ring
			if(dwRing != 0)
			{
				Points.push_back(Previous[dwSide]);
				Points.push_back(vPoint);
			}

			vPrev = vPoint;
			Current.push_back(vPoint);
		}

		Previous = Current;
	}

	for(uint32 dwPoint = 0; dwPoint < Previous.size(); dwPoint++)
	{
		Points.push_back(Previous[dwPoint]);
		Points.push_back(LTVector(0.0f, fHalfLength + fRadius, 0.0f));
	}

	//the body
	for(uint32 dwRing = 0; dwRing < dwRings; dwRing++)
	{
		vPrev.y = vPoint.y = (float)dwRing * fLength / (float)(dwRings - 1) - fHalfLength;
		vPrev.x = fRadius;
		vPrev.z = 0.0f;
		Current.resize(0);
		Current.push_back(vPrev);

		for(uint32 dwSide = 1; dwSide <= dwSides; dwSide++)
		{
			float fAngle = (float)dwSide * MATH_CIRCLE / (float)dwSides;
			vPoint.x = cosf(fAngle) * fRadius;
			vPoint.z = sinf(fAngle) * fRadius;

			Points.push_back(vPrev);
			Points.push_back(vPoint);

			//connect it with the previous ring
			if(dwRing != 0)
			{
				Points.push_back(Previous[dwSide]);
				Points.push_back(vPoint);
			}

			vPrev = vPoint;
			Current.push_back(vPoint);
		}

		Previous = Current;
	}

	//the lower cap
	for(uint32 dwRing = 0; dwRing < dwSides / 2; dwRing++)
	{
		vPoint.y = -(sinf((float)dwRing * MATH_HALFPI / (float)(dwSides / 2)) * fRadius);
		float fRingRadius = cosf(LTArcSin(vPoint.y / fRadius)) * fRadius;

		vPoint.y -= fHalfLength;
		vPrev.y = vPoint.y;
		vPrev.x = fRingRadius;
		vPrev.z = 0.0f;
		Current.resize(0);
		Current.push_back(vPrev);

		for(uint32 dwSide = 1; dwSide <= dwSides; dwSide++)
		{
			float fAngle = (float)dwSide * MATH_CIRCLE / (float)dwSides;
			vPoint.x = cosf(fAngle) * fRingRadius;
			vPoint.z = sinf(fAngle) * fRingRadius;

			Points.push_back(vPrev);
			Points.push_back(vPoint);

			//connect it with the previous ring
			if(dwRing != 0)
			{
				Points.push_back(Previous[dwSide]);
				Points.push_back(vPoint);
			}

			vPrev = vPoint;
			Current.push_back(vPoint);
		}

		Previous = Current;
	}

	for(uint32 dwPoint = 0; dwPoint < Previous.size(); dwPoint++)
	{
		Points.push_back(Previous[dwPoint]);
		Points.push_back(LTVector(0.0f, -fRadius - fHalfLength, 0.0f));
	}

	return true;
}
