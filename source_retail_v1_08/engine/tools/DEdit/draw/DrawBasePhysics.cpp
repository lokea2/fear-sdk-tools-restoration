//------------------------------------------------------------------
// DrawBasePhysics.cpp
//
// Draws the constraints and the shapes of the physics
//------------------------------------------------------------------
#include "bdefs.h"
#include "drawbase.h"
#include "regiondoc.h"
#include "regionview.h"
#include "geomroutines.h"
#include "shapes.h"

//makes a color darker
uint32 ScaleColor(uint32 nAmount, uint32 nColor)
{
	uint32 nR = MulDiv(D3DRGB_GETR(nColor), 255 - nAmount, 255);
	uint32 nG = MulDiv(D3DRGB_GETG(nColor), 255 - nAmount, 255);
	uint32 nB = MulDiv(D3DRGB_GETB(nColor), 255 - nAmount, 255);
	return D3DRGB_255(nR, nG, nB);
}

static void TransformPoints(TPointList& Points, const LTMatrix& mTransform)
{
	for(uint32 i = 0; i < Points.size(); i++)
	{
		Points[i] = mTransform * Points[i];
	}
}



















bool DrawBase::RenderConstraintRagdoll(CWorldNode *pNode)
{
	LTASSERT(pNode, __FUNCTION__);
	if(!pNode)
		return false;

	CPropList* pProps = pNode->GetPropertyList();
	if(!pProps)
		return false;

	bool bValid = true;
	CBaseProp* pProp;

	float fConeAngle = 0.0f;
	pProp = pProps->GetProp("ConeAngle");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fConeAngle = ((CRealProp*)pProp)->m_Value;
		if((fConeAngle < 0.0f) || (fConeAngle > 180.0f))
			bValid = false;
	}

	float fPosConeAngle = 0.0f;
	pProp = pProps->GetProp("PosConeAngle");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fPosConeAngle = ((CRealProp*)pProp)->m_Value;
		if((fPosConeAngle < 0.0f) || (fPosConeAngle > 90.0f))
			bValid = false;
	}

	float fNegConeAngle = 0.0f;
	pProp = pProps->GetProp("NegConeAngle");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fNegConeAngle = ((CRealProp*)pProp)->m_Value;
		if((fNegConeAngle > 0.0f) || (fNegConeAngle < -90.0f))
			bValid = false;
	}

	float fTwistMin = 0.0f;
	pProp = pProps->GetProp("TwistMin");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fTwistMin = ((CRealProp*)pProp)->m_Value;
		if((fTwistMin > 0.0f) || (fTwistMin < -90.0f))
			bValid = false;
	}

	float fTwistMax = 0.0f;
	pProp = pProps->GetProp("TwistMax");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fTwistMax = ((CRealProp*)pProp)->m_Value;
		if((fTwistMax < 0.0f) || (fTwistMax > 90.0f))
			bValid = false;
	}

	LTVector vPos = pNode->GetPos();
	LTVector vAngles = pNode->GetOr();

	LTMatrix mTransform;
	gr_SetupMatrixEuler(vAngles, mTransform.m);
	mTransform.SetTranslation(vPos);

	//the sizes of the cones
	fPosConeAngle = MATH_HALFPI - MATH_DEGREES_TO_RADIANS(fPosConeAngle);
	float fPosCos = cosf(fPosConeAngle);
	float fPosSin = sinf(fPosConeAngle);
	float fPosHeight = fPosCos * 20.0f;
	float fPosRadius = fPosSin * 20.0f;

	fNegConeAngle = MATH_DEGREES_TO_RADIANS(fNegConeAngle) + MATH_HALFPI;
	float fNegCos = cosf(fNegConeAngle);
	float fNegSin = sinf(fNegConeAngle);
	float fNegHeight = fNegCos * 20.0f;
	float fNegRadius = fNegSin * 20.0f;

	fConeAngle = MATH_DEGREES_TO_RADIANS(fConeAngle);
	float fConeCos = cosf(fConeAngle);
	float fConeSin = sinf(fConeAngle);
	float fConeHeight = fConeCos * 25.0f;
	float fConeRadius = fConeSin * 25.0f;

	//the plane of the constraint
	uint32 nColor = bValid ? 0xFF0000C0 : 0xFFFF0000;

	TPointList Plane;
	CShapes::CreatePlane(40.0f, 40.0f, 3, 3, Plane);
	TransformPoints(Plane, mTransform);

	TPointList PlaneLines;
	CShapes::CreatePlaneWireframe(40.0f, 40.0f, 3, 3, PlaneLines);
	TransformPoints(PlaneLines, mTransform);

	RenderPlane(Plane, PlaneLines, nColor);

	//the twist axis
	nColor = bValid ? 0xFFC0C000 : 0xFFFF0000;

	TPointList Axis;
	CShapes::CreateOpenCylinder(1.5f, 1.5f, 25.0f, 10, Axis);
	TransformPoints(Axis, mTransform);

	TPointList AxisLines;
	CShapes::CreateOpenCylinderWireframe(1.5f, 1.5f, 25.0f, 10, AxisLines);
	TransformPoints(AxisLines, mTransform);

	RenderOpenCylinder(Axis, AxisLines, nColor);

	//the limits of the twist
	LTMatrix mOffset;
	mOffset.Identity();
	mOffset.SetTranslation(0.0f, 0.0f, 25.0f);

	nColor = bValid ? 0xFFC000C0 : 0xFFFF0000;

	TPointList Arc;
	CShapes::CreateFlatArc(MATH_DEGREES_TO_RADIANS(fTwistMin), MATH_DEGREES_TO_RADIANS(fTwistMax), 4.0f, 0.0f, 16, Arc);
	TransformPoints(Arc, mOffset);
	TransformPoints(Arc, mTransform);
	RenderFlatArc(Arc, nColor);

	//the cones
	nColor = bValid ? 0xFF00FF00 : 0xFFFF0000;

	TPointList Cone;
	CShapes::CreateCone(fConeRadius, fConeHeight, 16, Cone);
	TransformPoints(Cone, mTransform);
	RenderCone(Cone, nColor);

	nColor = bValid ? 0xFF00C000 : 0xFFFF0000;

	mOffset.SetupRot(LTVector(0.0f, 1.0f, 0.0f), -MATH_HALFPI);

	TPointList NegCone;
	CShapes::CreateCone(fNegRadius, fNegHeight, 16, NegCone);
	TransformPoints(NegCone, mOffset);
	TransformPoints(NegCone, mTransform);
	RenderCone(NegCone, nColor);

	mOffset.SetupRot(LTVector(0.0f, 1.0f, 0.0f), MATH_HALFPI);

	TPointList PosCone;
	CShapes::CreateCone(fPosRadius, fPosHeight, 16, PosCone);
	TransformPoints(PosCone, mOffset);
	TransformPoints(PosCone, mTransform);
	RenderCone(PosCone, nColor);

	return true;
}























bool DrawBase::RenderConstraintLimitedHinge(CWorldNode *pNode)
{
	LTASSERT(pNode, __FUNCTION__);
	if(!pNode)
		return false;

	CPropList* pProps = pNode->GetPropertyList();
	if(!pProps)
		return false;

	uint32 nColor = 0xFF0000FF;
	CBaseProp* pProp;

	float fMinAngle = 0.0f;
	pProp = pProps->GetProp("MinAngle");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fMinAngle = ((CRealProp*)pProp)->m_Value;
	}

	float fMaxAngle = 0.0f;
	pProp = pProps->GetProp("MaxAngle");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fMaxAngle = ((CRealProp*)pProp)->m_Value;
	}

	if((fMinAngle > fMaxAngle) || ((fMaxAngle - fMinAngle) > 360.0f))
		nColor = 0xFFFF0000;

	LTVector vPos = pNode->GetPos();
	LTVector vAngles = pNode->GetOr();

	LTMatrix mTransform;
	gr_SetupMatrixEuler(vAngles, mTransform.m);
	mTransform.SetTranslation(vPos);

	//the axis
	TPointList Axis;
	CShapes::CreateOpenCylinder(0.5f, 0.5f, 25.0f, 10, Axis);
	TransformPoints(Axis, mTransform);

	TPointList AxisLines;
	CShapes::CreateOpenCylinderWireframe(0.5f, 0.5f, 25.0f, 10, AxisLines);
	TransformPoints(AxisLines, mTransform);

	RenderOpenCylinder(Axis, AxisLines, 0xFF0000FF);

	//the limits
	TPointList Arc;
	CShapes::CreateFlatArc(MATH_DEGREES_TO_RADIANS(fMinAngle), MATH_DEGREES_TO_RADIANS(fMaxAngle), 20.0f, 16.0f, 16, Arc);
	TransformPoints(Arc, mTransform);
	RenderFlatArc(Arc, nColor);

	if(m_pView->IsPerspectiveViewType())
		nColor = ScaleColor(200, nColor);

	DrawLine(vPos, Arc[0], nColor);
	DrawLine(vPos, Arc[Arc.size() - 2], nColor);

	return true;
}





bool DrawBase::RenderConstraintWheel(CWorldNode *pNode)
{
	LTASSERT(pNode, __FUNCTION__);
	if(!pNode)
		return false;

	CPropList* pProps = pNode->GetPropertyList();
	if(!pProps)
		return false;

	bool bValid = true;
	CBaseProp* pProp;

	float fMin = 0.0f;
	pProp = pProps->GetProp("SuspensionMin");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fMin = ((CRealProp*)pProp)->m_Value;
		if(fMin > 0.0f)
			bValid = false;
	}

	float fMax = 0.0f;
	pProp = pProps->GetProp("SuspensionMax");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fMax = ((CRealProp*)pProp)->m_Value;
		if(fMax < 0.0f)
			bValid = false;
	}

	LTVector vPos = pNode->GetPos();
	LTVector vAngles = pNode->GetOr();

	LTMatrix mTransform;
	gr_SetupMatrixEuler(vAngles, mTransform.m);
	mTransform.SetTranslation(vPos);

	//the axis
	uint32 nColor = bValid ? 0xFF0000FF : 0xFFFF0000;

	TPointList Axis;
	CShapes::CreateOpenCylinder(0.5f, 0.5f, 25.0f, 10, Axis);
	TransformPoints(Axis, mTransform);

	TPointList AxisLines;
	CShapes::CreateOpenCylinderWireframe(0.5f, 0.5f, 25.0f, 10, AxisLines);
	TransformPoints(AxisLines, mTransform);

	RenderOpenCylinder(Axis, AxisLines, nColor);

	//the line that it moves along
	float fMaxDist = LTMAX(fabsf(fMin), fabsf(fMax)) * 1.1f;

	LTMatrix mOffset;
	mOffset.SetupRot(LTVector(1.0f, 0.0f, 0.0f), -MATH_HALFPI);
	mOffset.SetTranslation(0.0f, -fMaxDist, 0.0f);

	nColor = bValid ? 0xFF00FF00 : 0xFFFF0000;

	TPointList Rail;
	CShapes::CreateOpenCylinder(0.5f, 0.5f, fMaxDist * 2.0f, 10, Rail);
	TransformPoints(Rail, mOffset);
	TransformPoints(Rail, mTransform);

	TPointList RailLines;
	CShapes::CreateOpenCylinderWireframe(0.5f, 0.5f, fMaxDist * 2.0f, 10, RailLines);
	TransformPoints(RailLines, mOffset);
	TransformPoints(RailLines, mTransform);

	RenderOpenCylinder(Rail, RailLines, nColor);

	//the wheel
	nColor = bValid ? 0xFFFFFF00 : 0xFFFF0000;

	LTMatrix mMaxOffset;
	mMaxOffset.Identity();
	mMaxOffset.SetTranslation(0.0f, 0.0f, 11.0f);

	mOffset.Identity();
	mOffset.SetTranslation(0.0f, 0.0f, 13.5f);

	TPointList FrontSide;
	CShapes::CreateFlatArc(0.0f, MATH_CIRCLE, 10.0f, 2.0f, 16, FrontSide);
	TPointList BackSide;
	BackSide.insert(BackSide.begin(), FrontSide.begin(), FrontSide.end());

	TransformPoints(FrontSide, mMaxOffset);
	TransformPoints(FrontSide, mTransform);
	RenderFlatArc(FrontSide, nColor);

	TransformPoints(BackSide, mOffset);
	TransformPoints(BackSide, mTransform);
	RenderFlatArc(BackSide, nColor);

	TPointList Tire;
	CShapes::CreateOpenCylinder(10.0f, 10.0f, 2.5f, 16, Tire);
	TransformPoints(Tire, mMaxOffset);
	TransformPoints(Tire, mTransform);

	TPointList TireLines;
	CShapes::CreateOpenCylinderWireframe(10.0f, 10.0f, 2.5f, 16, TireLines);
	TransformPoints(TireLines, mMaxOffset);
	TransformPoints(TireLines, mTransform);

	RenderOpenCylinder(Tire, TireLines, nColor);

	//the limits
	LTMatrix mRotation;
	mRotation.SetupRot(LTVector(0.0f, 0.0f, 1.0f), MATH_HALFPI);

	mMaxOffset.Identity();
	mMaxOffset.SetTranslation(0.0f, fMax, 0.0f);

	mOffset.Identity();
	mOffset.SetTranslation(0.0f, fMin, 0.0f);

	nColor = bValid ? 0xFFFF00FF : 0xFFFF0000;

	TPointList MaxPlane, MinPlane;
	CShapes::CreatePlane(20.0f, 20.0f, 3, 3, MaxPlane);
	MinPlane.insert(MinPlane.begin(), MaxPlane.begin(), MaxPlane.end());

	TPointList MaxPlaneLines, MinPlaneLines;
	CShapes::CreatePlaneWireframe(20.0f, 20.0f, 3, 3, MaxPlaneLines);
	MinPlaneLines.insert(MinPlaneLines.begin(), MaxPlaneLines.begin(), MaxPlaneLines.end());

	TransformPoints(MaxPlane, mRotation);
	TransformPoints(MaxPlane, mMaxOffset);
	TransformPoints(MaxPlane, mTransform);
	TransformPoints(MaxPlaneLines, mRotation);
	TransformPoints(MaxPlaneLines, mMaxOffset);
	TransformPoints(MaxPlaneLines, mTransform);
	RenderPlane(MaxPlane, MaxPlaneLines, nColor);

	TransformPoints(MinPlane, mRotation);
	TransformPoints(MinPlane, mOffset);
	TransformPoints(MinPlane, mTransform);
	TransformPoints(MinPlaneLines, mRotation);
	TransformPoints(MinPlaneLines, mOffset);
	TransformPoints(MinPlaneLines, mTransform);
	RenderPlane(MinPlane, MinPlaneLines, nColor);

	return true;
}
















bool DrawBase::RenderConstraintPrismatic(CWorldNode *pNode)
{
	LTASSERT(pNode, __FUNCTION__);
	if(!pNode)
		return false;

	CPropList* pProps = pNode->GetPropertyList();
	if(!pProps)
		return false;

	bool bValid = true;
	CBaseProp* pProp;
	uint32 nColor;

	float fMin = 0.0f;
	pProp = pProps->GetProp("MovementMin");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fMin = ((CRealProp*)pProp)->m_Value;
		if(fMin > 0.0f)
			bValid = false;
	}

	float fMax = 0.0f;
	pProp = pProps->GetProp("MovementMax");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fMax = ((CRealProp*)pProp)->m_Value;
		if(fMax < 0.0f)
			bValid = false;
	}

	LTVector vPos = pNode->GetPos();
	LTVector vAngles = pNode->GetOr();

	LTMatrix mTransform;
	gr_SetupMatrixEuler(vAngles, mTransform.m);
	mTransform.SetTranslation(vPos);

	//the line that it moves along
	float fMaxDist = LTMAX(fabsf(fMin), fabsf(fMax)) * 1.1f;

	LTMatrix mOffset;
	mOffset.SetupRot(LTVector(1.0f, 0.0f, 0.0f), -MATH_HALFPI);
	mOffset.SetTranslation(0.0f, -fMaxDist, 0.0f);

	nColor = bValid ? 0xFF00FF00 : 0xFFFF0000;

	TPointList Rail;
	CShapes::CreateOpenCylinder(0.5f, 0.5f, fMaxDist * 2.0f, 10, Rail);
	TransformPoints(Rail, mOffset);
	TransformPoints(Rail, mTransform);

	TPointList RailLines;
	CShapes::CreateOpenCylinderWireframe(0.5f, 0.5f, fMaxDist * 2.0f, 10, RailLines);
	TransformPoints(RailLines, mOffset);
	TransformPoints(RailLines, mTransform);

	RenderOpenCylinder(Rail, RailLines, nColor);

	//the limits
	LTMatrix mRotation;
	mRotation.SetupRot(LTVector(0.0f, 0.0f, 1.0f), MATH_HALFPI);

	LTMatrix mMaxOffset;
	mMaxOffset.Identity();
	mMaxOffset.SetTranslation(0.0f, fMax, 0.0f);

	mOffset.Identity();
	mOffset.SetTranslation(0.0f, fMin, 0.0f);

	nColor = bValid ? 0xFFFF00FF : 0xFFFF0000;

	TPointList MaxPlane, MinPlane;
	CShapes::CreatePlane(20.0f, 20.0f, 3, 3, MaxPlane);
	MinPlane.insert(MinPlane.begin(), MaxPlane.begin(), MaxPlane.end());

	TPointList MaxPlaneLines, MinPlaneLines;
	CShapes::CreatePlaneWireframe(20.0f, 20.0f, 3, 3, MaxPlaneLines);
	MinPlaneLines.insert(MinPlaneLines.begin(), MaxPlaneLines.begin(), MaxPlaneLines.end());

	TransformPoints(MaxPlane, mRotation);
	TransformPoints(MaxPlane, mMaxOffset);
	TransformPoints(MaxPlane, mTransform);
	TransformPoints(MaxPlaneLines, mRotation);
	TransformPoints(MaxPlaneLines, mMaxOffset);
	TransformPoints(MaxPlaneLines, mTransform);
	RenderPlane(MaxPlane, MaxPlaneLines, nColor);

	TransformPoints(MinPlane, mRotation);
	TransformPoints(MinPlane, mOffset);
	TransformPoints(MinPlane, mTransform);
	TransformPoints(MinPlaneLines, mRotation);
	TransformPoints(MinPlaneLines, mOffset);
	TransformPoints(MinPlaneLines, mTransform);
	RenderPlane(MinPlane, MinPlaneLines, nColor);

	return true;
}

//draws a triangle strip and its edges
bool DrawBase::RenderFlatArc(TPointList& Points, uint32 nColor)
{

	if(m_pView->IsPerspectiveViewType())
	{
		SetCull(false);
		for(uint32 i = 0; i < Points.size() - 2; i++)
		{
			LTVector vTri[3];

			//every other triangle of the strip has the opposite direction
			vTri[0] = Points[i];
			if(i & 1)
			{
				vTri[1] = Points[i + 1];
				vTri[2] = Points[i + 2];
			}
			else
			{
				vTri[2] = Points[i + 1];
				vTri[1] = Points[i + 2];
			}

			LTVector vNormal = (vTri[1] - vTri[0]).Cross(vTri[2] - vTri[0]);
			vNormal.Normalize();

			DrawFlatPoly2(vTri, 3, vNormal, nColor);
		}
		SetCull(true);

		uint32 nLineColor = ScaleColor(200, nColor);
		for(uint32 i = 0; i < Points.size() - 3; i += 2)
		{
			DrawLine(Points[i], Points[i + 2], nLineColor);
			DrawLine(Points[i + 1], Points[i + 3], nLineColor);
		}

		for(uint32 i = 0; i < Points.size() - 1; i += 2)
		{
			DrawLine(Points[i], Points[i + 1], nLineColor);
		}
	}
	else
	{
		for(uint32 i = 0; i < Points.size() - 3; i += 2)
		{
			DrawLine(Points[i], Points[i + 2], nColor);
			DrawLine(Points[i + 1], Points[i + 3], nColor);
		}

		for(uint32 i = 0; i < Points.size() - 1; i += 2)
		{
			DrawLine(Points[i], Points[i + 1], nColor);
		}
	}

	return true;
}

//draws a triangle strip and a list of lines
bool DrawBase::RenderPlane(TPointList& Points, TPointList& Lines, uint32 nColor)
{
	uint32 i;

	if(m_pView->IsPerspectiveViewType())
	{
		SetCull(false);
		for(i = 0; i < Points.size() - 2; i++)
		{
			LTVector vTri[3];

			//every other triangle of the strip has the opposite direction
			vTri[0] = Points[i];
			if(i & 1)
			{
				vTri[1] = Points[i + 1];
				vTri[2] = Points[i + 2];
			}
			else
			{
				vTri[2] = Points[i + 1];
				vTri[1] = Points[i + 2];
			}

			LTVector vNormal = (vTri[1] - vTri[0]).Cross(vTri[2] - vTri[0]);
			vNormal.Normalize();

			DrawFlatPoly2(vTri, 3, vNormal, nColor);
		}
		SetCull(true);

		uint32 nLineColor = ScaleColor(200, nColor);
		for(i = 0; i < Lines.size(); i += 2)
		{
			DrawLine(Lines[i], Lines[i + 1], nLineColor);
		}
	}
	else
	{
		for(i = 0; i < Lines.size(); i += 2)
		{
			DrawLine(Lines[i], Lines[i + 1], nColor);
		}
	}

	return true;
}

//draws a triangle strip and a list of lines
bool DrawBase::RenderOpenCylinder(TPointList& Points, TPointList& Lines, uint32 nColor)
{
	uint32 i;

	if(m_pView->IsPerspectiveViewType())
	{
		SetCull(false);
		for(i = 0; i < Points.size() - 2; i++)
		{
			LTVector vTri[3];

			vTri[0] = Points[i];

			//every other triangle of the strip has the opposite direction
			if(i & 1)
			{
				vTri[1] = Points[i + 1];
				vTri[2] = Points[i + 2];
			}
			else
			{
				vTri[2] = Points[i + 1];
				vTri[1] = Points[i + 2];
			}

			LTVector vNormal = (vTri[1] - vTri[0]).Cross(vTri[2] - vTri[0]);
			vNormal.Normalize();

			DrawFlatPoly2(vTri, 3, vNormal, nColor);
		}
		SetCull(true);

		uint32 nLineColor = ScaleColor(200, nColor);
		for(i = 0; i < Lines.size(); i += 2)
		{
			DrawLine(Lines[i], Lines[i + 1], nLineColor);
		}
	}
	else
	{
		for(i = 0; i < Lines.size(); i += 2)
		{
			DrawLine(Lines[i], Lines[i + 1], nColor);
		}
	}

	return true;
}

//draws a triangle fan and its edges
bool DrawBase::RenderCone(TPointList& Points, uint32 nColor)
{
	if(m_pView->IsPerspectiveViewType())
	{
		SetCull(false);
		for(uint32 i = 1; i < Points.size() - 1; i++)
		{
			uint32 nNext = i + 1;
			LTVector vTri[3];
			vTri[0] = Points[0];
			vTri[1] = Points[i];
			vTri[2] = Points[nNext];

			LTVector vNormal = (vTri[1] - vTri[0]).Cross(vTri[2] - vTri[0]);
			vNormal.Normalize();

			DrawFlatPoly2(vTri, 3, vNormal, nColor);
		}
		SetCull(true);

		uint32 nLineColor = ScaleColor(200, nColor);
		for(uint32 i = 1; i < Points.size(); i++)
		{
			DrawLine(Points[0], Points[i], nLineColor);
			if(i < Points.size() - 1)
				DrawLine(Points[i], Points[i + 1], nLineColor);
		}
	}
	else
	{
		for(uint32 i = 1; i < Points.size(); i++)
		{
			DrawLine(Points[0], Points[i], nColor);
			if(i < Points.size() - 1)
				DrawLine(Points[i], Points[i + 1], nColor);
		}
	}

	return true;
}

//draws a list of lines
bool DrawBase::RenderWireframe(TPointList& Lines, uint32 nColor)
{
	for(uint32 i = 0; i < Lines.size(); i += 2)
	{
		DrawLine(Lines[i], Lines[i + 1], nColor);
	}

	return true;
}



























bool DrawBase::RenderShapeCapsule(CWorldNode *pNode)
{
	LTASSERT(pNode, __FUNCTION__);
	if(!pNode)
		return false;

	CPropList* pProps = pNode->GetPropertyList();
	if(!pProps)
		return false;

	bool bValid = true;
	CBaseProp* pProp;

	float fRadius = 0.0f;
	pProp = pProps->GetProp("Radius");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fRadius = ((CRealProp*)pProp)->m_Value;
	}

	if(fRadius <= 0.0f)
		bValid = false;

	float fLength = 0.0f;
	pProp = pProps->GetProp("Length");
	if(pProp && (pProp->GetType() == LT_PT_REAL))
	{
		fLength = ((CRealProp*)pProp)->m_Value;
	}

	if(fLength < 0.0f)
		bValid = false;

	LTVector vPos = pNode->GetPos();
	LTVector vAngles = pNode->GetOr();

	LTMatrix mTransform;
	gr_SetupMatrixEuler(vAngles, mTransform.m);
	mTransform.SetTranslation(vPos);

	uint32 nRings = LTMIN(20, LTMAX(2, (int)(fLength * 5.0f / fRadius)));
	uint32 nColor = bValid ? 0xFF0000FF : 0xFFFF0000;

	TPointList Capsule;
	CShapes::CreateCapsuleWireframe(fRadius, fLength, nRings, 10, Capsule);
	TransformPoints(Capsule, mTransform);
	RenderWireframe(Capsule, nColor);

	return true;
}
