// gl_physicsrender.cpp : draws the physics constraints of a model with OpenGL.

#include "precompile.h"
#include "gl_modelrender.h"
#include "gl_physicsrender.h"
#include "physicsshapes.h"

// ------------------------------------------------------------------------
// SetConstraintColor
// the color of a selected constraint is inverted
// ------------------------------------------------------------------------
void SetConstraintColor(const float* pColor, bool bSelected)
{
	if(bSelected)
		glColor4f(1.0f - pColor[0], 1.0f - pColor[1], 1.0f - pColor[2], pColor[3]);
	else
		glColor4fv(pColor);
}

// ------------------------------------------------------------------------
bool DrawConstraintRagdoll_Render(const CPhysicsRagdoll* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2, bool bSelected)
{
#line 49
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 53
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_Ragdoll, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_Ragdoll)
		return false;

	// into the space of the constraint
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	LTMatrix mNode = *pModel->GetTransform(pNode1->GetNodeIndex());

	LTVector vTwist = pConstraint->m_vTwistAxis1;
	vTwist.Normalize();
	LTVector vPlane = pConstraint->m_vPlaneAxis1;
	vPlane.Normalize();
	LTVector vCross = vTwist.Cross(vPlane);

	LTMatrix mLocal;
	mLocal.SetBasisVectors(&vPlane, &vCross, &vTwist);
	mLocal.SetTranslation(VEC_EXPAND(pConstraint->m_vPosition1));

	LTMatrix mConstraint = mNode * mLocal;

	float gl_mat[16];
	ltmat_to_glmat(mConstraint, gl_mat);
	glMultMatrixf(gl_mat);

	float fPosAngle = pConstraint->m_fPosAngle * (MATH_PI / 180.0f);
	fPosAngle = MATH_HALFPI - fPosAngle;
	float fPosCos = cosf(fPosAngle);
	float fPosSin = sinf(fPosAngle);
	fPosSin *= 2.0f;

	float fNegAngle = pConstraint->m_fNegAngle * (MATH_PI / 180.0f);
	fNegAngle = MATH_HALFPI - fNegAngle;
	float fNegCos = cosf(fNegAngle);
	float fNegSin = sinf(fNegAngle);
	fNegSin *= 2.0f;

	float fConeAngle = (pConstraint->m_fConeMax - -pConstraint->m_fConeMin) * 0.5f * (MATH_PI / 180.0f);
	float fConeCos = cosf(fConeAngle);
	float fConeSin = sinf(fConeAngle);
	fConeSin *= 3.0f;

	float fConeOffset = (pConstraint->m_fConeMax - pConstraint->m_fConeMin) * 0.5f;

	glRotatef(-pConstraint->m_fConeHalfRange, -1.0f, 0.0f, 0.0f);

	// the plane
	float aPlaneColor[4] = { 0.0f, 0.0f, 0.75f, 1.0f };
	SetConstraintColor(aPlaneColor, bSelected);
	DrawPlaneYZ(4.0f, 4.0f, 3, 3);

	// the twist axis
	float aAxisColor[4] = { 0.75f, 0.75f, 0.0f, 1.0f };
	SetConstraintColor(aAxisColor, bSelected);
	DrawOpenCylinder(0.15f, 0.15f, 3.0f, 10);

	// the twist limits
	float aTwistColor[4] = { 0.75f, 0.0f, 0.75f, 1.0f };
	SetConstraintColor(aTwistColor, bSelected);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
	glTranslatef(0.0f, 0.0f, 3.0f);
	DrawFlatArc(-MATH_DEGREES_TO_RADIANS(pConstraint->m_fTwistMin), MATH_DEGREES_TO_RADIANS(pConstraint->m_fTwistMax), 0.4f, 0.0f, 16);
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	// the cone
	float aConeColor[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
	SetConstraintColor(aConeColor, bSelected);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glRotatef(fConeOffset, -1.0f, 0.0f, 0.0f);
	DrawCone(fConeSin, fConeCos * 3.0f, 16);
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	// the cones on both sides of the plane
	float aSideColor[4] = { 0.0f, 0.75f, 0.0f, 1.0f };
	SetConstraintColor(aSideColor, bSelected);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
	DrawCone(fNegSin, fNegCos * 2.0f, 16);
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	SetConstraintColor(aSideColor, bSelected);
	glPushMatrix();
	glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	DrawCone(fPosSin, fPosCos * 2.0f, 16);
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	return true;
}

// ------------------------------------------------------------------------
// DrawConstraintRagdoll
// ------------------------------------------------------------------------
bool DrawConstraintRagdoll(const CPhysicsRagdoll* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2)
{
#line 180
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 184
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_Ragdoll, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_Ragdoll)
		return false;

	StateSet stateDepth(GL_DEPTH_TEST, TRUE);
	glDepthFunc(GL_LEQUAL);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	glDepthFunc(GL_LEQUAL);
	DrawConstraintRagdoll_Render(pConstraint, pModel, pNode1, pNode2, pConstraint->m_bConstraintFlag);
	glDepthMask(GL_TRUE);

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	return true;
}

// finds the shape with the given name
CModelPhysicsShape* FindShape(const std::vector<CModelPhysicsShape*>& Shapes, const char* pszName)
{
	for(uint32 i=0; i < Shapes.size(); i++)
	{
		if(Shapes[i] && LTStrEquals(Shapes[i]->m_sName.c_str(), pszName))
			return Shapes[i];
	}
	return NULL;
}

// the position of a shape in the space of the model
bool GetShapePosition(Model* pModel, ModelNode* pNode, CModelPhysicsShape* pShape, LTVector& vPos)
{
	const LTMatrix& mNode = *pModel->GetTransform(pNode->GetNodeIndex());
	LTRigidTransform tNode;
	tNode.FromMatrixNoScale(mNode);
	LTRigidTransform tShape = tNode * pShape->m_tTransform;
	vPos = tShape.m_vPos;
	return true;
}

// ------------------------------------------------------------------------
bool DrawConstraintLimitedHinge_Render(const CPhysicsLimitedHinge* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2, bool bSelected)
{
#line 271
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 275
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_LimitedHinge, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_LimitedHinge)
		return false;

#line 280
	LTASSERT(!pNode1->m_Physics.m_Shapes.empty(), __FUNCTION__);
	if(pNode1->m_Physics.m_Shapes.empty())
		return false;

#line 283
	LTASSERT(!pNode2->m_Physics.m_Shapes.empty(), __FUNCTION__);
	if(pNode2->m_Physics.m_Shapes.empty())
		return false;

	CModelPhysicsShape* pShape1 = FindShape(pNode1->m_Physics.m_Shapes, pConstraint->m_sShape1.c_str());
	if(!pShape1)
		pShape1 = pNode1->m_Physics.m_Shapes[0];

	CModelPhysicsShape* pShape2 = FindShape(pNode2->m_Physics.m_Shapes, pConstraint->m_sShape2.c_str());
	if(!pShape2)
		pShape2 = pNode2->m_Physics.m_Shapes[0];

	LTVector vPos1, vPos2;
	GetShapePosition(pModel, pNode1, pShape1, vPos1);
	GetShapePosition(pModel, pNode2, pShape2, vPos2);

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateTexture1D(GL_TEXTURE_1D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);

	// into the space of the constraint
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	LTMatrix mNode = *pModel->GetTransform(pNode1->GetNodeIndex());

	LTVector vAxis = pConstraint->m_vAxis1;
	vAxis.Normalize();
	LTVector vForward = pConstraint->m_vForward1;
	vForward.Normalize();
	LTVector vCross = vForward.Cross(vAxis);

	LTMatrix mLocal;
	mLocal.SetBasisVectors(&vForward, &vCross, &vAxis);
	mLocal.SetTranslation(VEC_EXPAND(pConstraint->m_vPosition1));

	LTMatrix mConstraint = mNode * mLocal;

	float gl_mat[16];
	ltmat_to_glmat(mConstraint, gl_mat);
	glMultMatrixf(gl_mat);

	// the shapes in this space, where Z is the axis of the hinge
	LTVector vLocal1 = ~mConstraint * vPos1;
	LTVector vLocal2 = ~mConstraint * vPos2;

	LTVector vDir1 = vLocal1;
	vDir1.Normalize();
	LTVector vDir2 = vLocal2;
	vDir2.Normalize();

	LTVector vHinge(0.0f, 0.0f, 1.0f);
	LTVector vCenter1(0.0f, 0.0f, vLocal1.Mag() * vDir1.Dot(vHinge));
	LTVector vCenter2(0.0f, 0.0f, vLocal2.Mag() * vDir2.Dot(vHinge));

	LTVector vRadius1 = vLocal1 - vCenter1;
	LTVector vRadius2 = vLocal2 - vCenter2;
	float fRadius1 = vRadius1.Mag();
	float fRadius2 = vRadius2.Mag();

	float aArcColor[4] = { 0.0f, 0.0f, 0.75f, 1.0f };
	float aArmColor[4] = { 1.0f, 1.0f, 0.0f, 1.0f };
	float aHingeColor[4] = { 1.0f, 0.0f, 1.0f, 1.0f };
	float aForwardColor[4] = { 1.0f, 0.0f, 0.0f, 1.0f };

	LTVector vMin(0.0f, 0.0f, 0.0f);
	LTVector vMax(0.0f, 0.0f, 0.0f);
	vMin.z = min(vMin.z, min(vCenter1.z, vCenter2.z));
	vMax.z = max(vMax.z, max(vCenter1.z, vCenter2.z));

	// the limits as arcs at both shapes
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

		LTVector vX1 = vRadius1;
	vX1.Normalize();
	LTVector vZ1 = vHinge;
	LTVector vY1 = vZ1.Cross(vX1);

	LTMatrix mArc1;
	mArc1.SetBasisVectors(&vX1, &vY1, &vZ1);
	mArc1.SetTranslation(vCenter1);

	float gl_arc1[16];
	ltmat_to_glmat(mArc1, gl_arc1);
	glMultMatrixf(gl_arc1);

	SetConstraintColor(aArcColor, bSelected);
	DrawFlatArc(MATH_DEGREES_TO_RADIANS(pConstraint->m_fAngleMin), -MATH_DEGREES_TO_RADIANS(pConstraint->m_fAngleMax), fRadius1, fRadius1 * 0.8f, 16);

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glPushMatrix();

		LTVector vX2 = vRadius2;
	vX2.Normalize();
	LTVector vZ2 = vHinge;
	LTVector vY2 = vZ2.Cross(vX2);

	LTMatrix mArc2;
	mArc2.SetBasisVectors(&vX2, &vY2, &vZ2);
	mArc2.SetTranslation(vCenter2);

	float gl_arc2[16];
	ltmat_to_glmat(mArc2, gl_arc2);
	glMultMatrixf(gl_arc2);

	SetConstraintColor(aArcColor, bSelected);
	DrawFlatArc(-MATH_DEGREES_TO_RADIANS(pConstraint->m_fAngleMin), MATH_DEGREES_TO_RADIANS(pConstraint->m_fAngleMax), fRadius2, fRadius2 * 0.8f, 16);

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	// the hinge
	glLineWidth(2.0f);
	SetConstraintColor(aHingeColor, bSelected);
	glBegin(GL_LINES);
		glVertex3f(VEC_EXPAND(vMin));
		glVertex3f(VEC_EXPAND(vMax));
	glEnd();

	// the forward direction
	SetConstraintColor(aForwardColor, bSelected);
	glBegin(GL_LINES);
		glVertex3f(0.0f, 0.0f, 0.0f);
		glVertex3f(max(fRadius1, fRadius2) * 1.2f, 0.0f, 0.0f);
	glEnd();
	glLineWidth(1.0f);

	// from the hinge to the shapes
	SetConstraintColor(aArmColor, bSelected);
	glBegin(GL_LINES);
		glVertex3f(0.0f, 0.0f, vCenter1.z);
		glVertex3f(VEC_EXPAND(vLocal1));
		glVertex3f(0.0f, 0.0f, vCenter2.z);
		glVertex3f(VEC_EXPAND(vLocal2));
	glEnd();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	return true;
}

// ------------------------------------------------------------------------
// DrawConstraintLimitedHinge
// ------------------------------------------------------------------------
bool DrawConstraintLimitedHinge(const CPhysicsLimitedHinge* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2)
{
#line 470
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 474
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_LimitedHinge, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_LimitedHinge)
		return false;

	StateSet stateDepth(GL_DEPTH_TEST, TRUE);
	glDepthFunc(GL_LEQUAL);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	glDepthFunc(GL_LEQUAL);
	DrawConstraintLimitedHinge_Render(pConstraint, pModel, pNode1, pNode2, pConstraint->m_bConstraintFlag);

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	return true;
}

// ------------------------------------------------------------------------
bool DrawConstraintBallAndSocket_Render(const CPhysicsBallAndSocket* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2, bool bSelected)
{
#line 501
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 505
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_BallAndSocket, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_BallAndSocket)
		return false;

#line 510
	LTASSERT(!pNode1->m_Physics.m_Shapes.empty(), __FUNCTION__);
	if(pNode1->m_Physics.m_Shapes.empty())
		return false;

#line 513
	LTASSERT(!pNode2->m_Physics.m_Shapes.empty(), __FUNCTION__);
	if(pNode2->m_Physics.m_Shapes.empty())
		return false;

	CModelPhysicsShape* pShape1 = FindShape(pNode1->m_Physics.m_Shapes, pConstraint->m_sShape1.c_str());
	if(!pShape1)
		pShape1 = pNode1->m_Physics.m_Shapes[0];

	CModelPhysicsShape* pShape2 = FindShape(pNode2->m_Physics.m_Shapes, pConstraint->m_sShape2.c_str());
	if(!pShape2)
		pShape2 = pNode2->m_Physics.m_Shapes[0];

	LTVector vPos1, vPos2;
	GetShapePosition(pModel, pNode1, pShape1, vPos1);
	GetShapePosition(pModel, pNode2, pShape2, vPos2);

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateTexture1D(GL_TEXTURE_1D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);
	StateSet stateStipple(GL_LINE_STIPPLE, TRUE);

	float aColor[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
	glLineWidth(2.0f);
	SetConstraintColor(aColor, bSelected);

	glLineStipple(2, 0x1111); // Dotted lines.
	glBegin(GL_LINES);
		glVertex3f(VEC_EXPAND(vPos1));
		glVertex3f(VEC_EXPAND(vPos2));
	glEnd();
	glLineStipple(1, 0xFFFF);
	glLineWidth(1.0f);

	return true;
}

// ------------------------------------------------------------------------
// DrawConstraintBallAndSocket
// ------------------------------------------------------------------------
bool DrawConstraintBallAndSocket(const CPhysicsBallAndSocket* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2)
{
#line 564
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 568
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_BallAndSocket, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_BallAndSocket)
		return false;

	StateSet stateDepth(GL_DEPTH_TEST, TRUE);
	glDepthFunc(GL_LEQUAL);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	glDepthFunc(GL_LEQUAL);
	DrawConstraintBallAndSocket_Render(pConstraint, pModel, pNode1, pNode2, pConstraint->m_bConstraintFlag);

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	return true;
}

// ------------------------------------------------------------------------
bool DrawConstraintStiffSpring_Render(const CPhysicsStiffSpring* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2, bool bSelected)
{
#line 596
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 600
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_StiffSpring, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_StiffSpring)
		return false;

#line 605
	LTASSERT(!pNode1->m_Physics.m_Shapes.empty(), __FUNCTION__);
	if(pNode1->m_Physics.m_Shapes.empty())
		return false;

#line 608
	LTASSERT(!pNode2->m_Physics.m_Shapes.empty(), __FUNCTION__);
	if(pNode2->m_Physics.m_Shapes.empty())
		return false;

	CModelPhysicsShape* pShape1 = FindShape(pNode1->m_Physics.m_Shapes, pConstraint->m_sShape1.c_str());
	if(!pShape1)
		pShape1 = pNode1->m_Physics.m_Shapes[0];

	CModelPhysicsShape* pShape2 = FindShape(pNode2->m_Physics.m_Shapes, pConstraint->m_sShape2.c_str());
	if(!pShape2)
		pShape2 = pNode2->m_Physics.m_Shapes[0];

	LTVector vPos1, vPos2;
	GetShapePosition(pModel, pNode1, pShape1, vPos1);
	GetShapePosition(pModel, pNode2, pShape2, vPos2);

	LTVector vDir = vPos2 - vPos1;
	float fDist = vDir.Mag();

	// the spring is in the middle between the shapes
	float fStart = max(0.0f, (fDist - pConstraint->m_fLength) * 0.5f);
	float fEnd = min(fDist, fStart + pConstraint->m_fLength);

	vDir.Normalize();
	LTVector vStart = vDir * fStart;
	LTVector vEnd = vDir * fEnd;

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateTexture1D(GL_TEXTURE_1D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);
	StateSet stateStipple(GL_LINE_STIPPLE, TRUE);

	float aColor[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
	glLineWidth(2.0f);
	SetConstraintColor(aColor, bSelected);

	glLineStipple(2, 0x1111); // Dotted lines.
	glBegin(GL_LINES);
		glVertex3f(VEC_EXPAND(vPos1));
		glVertex3f(VEC_EXPAND(vStart));
	glEnd();

	glLineStipple(1, 0xFFFF);
	glBegin(GL_LINES);
		glVertex3f(VEC_EXPAND(vStart));
		glVertex3f(VEC_EXPAND(vEnd));
	glEnd();

	glLineStipple(2, 0x1111); // Dotted lines.
	glBegin(GL_LINES);
		glVertex3f(VEC_EXPAND(vEnd));
		glVertex3f(VEC_EXPAND(vPos2));
	glEnd();
	glLineStipple(1, 0xFFFF);
	glLineWidth(1.0f);

	return true;
}

// ------------------------------------------------------------------------
// DrawConstraintStiffSpring
// ------------------------------------------------------------------------
bool DrawConstraintStiffSpring(const CPhysicsStiffSpring* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2)
{
#line 683
	LTASSERT(pConstraint, __FUNCTION__);
	if(!pConstraint)
		return false;

#line 687
	LTASSERT(pConstraint->GetType() == CModelConstraint::eConstraint_StiffSpring, __FUNCTION__);
	if(pConstraint->GetType() != CModelConstraint::eConstraint_StiffSpring)
		return false;

	StateSet stateDepth(GL_DEPTH_TEST, TRUE);
	glDepthFunc(GL_LEQUAL);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	glDepthFunc(GL_LEQUAL);
	DrawConstraintStiffSpring_Render(pConstraint, pModel, pNode1, pNode2, pConstraint->m_bConstraintFlag);

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	return true;
}
