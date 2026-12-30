// Havok (PC build): hkSphereShape queries, x87 vector math.
#include <math.h>
#include "hksphereshape_pc.h"

// the sphere adds nothing to the convex shape's construction info
// @retail 0x1006c4a0
void hkSphereShape::getCinfo(hkConvexShapeCinfo &info) const
{
	hkConvexShape::getCinfo(info);
}

// one sphere, written into the caller's buffer
// @retail 0x1006c4b0
hkCollisionSpheresInfo hkSphereShape::getCollisionSpheresInfo() const
{
	return hkCollisionSpheresInfo(1, sizeof(hkSphere), true);
}

// @retail 0x1006c810
hkSphereShape::hkSphereShape(const hkConvexShapeCinfo &info) : hkConvexShape(info)
{
}

// @retail 0x1006c540
void hkSphereShape::getAabb(const hkTransform &localToWorld, hkReal tolerance, hkAabb &out) const
{
	hkVector4 tol4;
	tol4.setAll(tolerance + m_radius);
	out.m_min.setSub4(localToWorld.getTranslation(), tol4);
	out.m_max.setAdd4(localToWorld.getTranslation(), tol4);
}

// @retail 0x1006c5a0
const hkSphere *hkSphereShape::getCollisionSpheres(hkSphere *sphereBuffer) const
{
	hkVector4 zero;
	zero.setZero4();
	*sphereBuffer = hkSphere(zero, m_radius);
	return sphereBuffer;
}

// @retail 0x1006c4d0
void hkSphereShape::getSupportingVertex(const hkVector4 &direction, hkCdVertex &supportingVertexOut) const
{
	supportingVertexOut.setZero4();
}

// @retail 0x1006c4f0
void hkSphereShape::convertVertexIdsToVertices(const hkVertexId *ids, int numIds, hkCdVertex *verticesOut) const
{
	for (int i = numIds - 1; i >= 0; i--)
	{
		verticesOut->setZero4();
		verticesOut++;
	}
}

// @retail 0x1006c520
void hkSphereShape::getFirstVertex(hkVector4 &v) const
{
	v.setZero4();
}

// @retail 0x1006c5f0
hkBool hkSphereShape::castRay(const hkShapeRayCastInput &input, hkShapeRayCastOutput &results) const
{
	//
	//	This functions is a modified version of
	//  http://www.siggraph.org/education/materials/HyperGraph/raytrace/rtinter1.htm
	//  Modifications include changing the order of if statements to prevent
	//  any division which can produce a number greater than 1
	//

	{
		hkReal radius2 = m_radius * m_radius;

		//
		// solve quadratic function: ax*x + bx + c = 0
		//
		hkVector4 dir; dir.setSub4(input.m_to, input.m_from);

		hkReal B = dir(0) * input.m_from(0) + dir(1) * input.m_from(1) + dir(2) * input.m_from(2);
		if (B >= 0)
		{
			// ray points away from sphere center
			return false;
		}

		const hkReal A = dir.lengthSquared3();

		//
		//	Check for long rays (check for startpoints being 10 times outside the radius
		//
		hkReal offset;
		hkVector4 midPoint;
		if (B * B > A * radius2 * 100.0f)
		{
			// no hit if length is smaller than the distance of the startpoint to the center
			if (A < radius2)
			{
				goto returnFalse;
			}
			offset = -B;
			const hkReal fraction = offset / A;
			midPoint.setInterpolate4(input.m_from, input.m_to, fraction);
			B = 0.0f;
		}
		else
		{
			offset = 0.0f;
			midPoint = input.m_from;
		}

		const hkReal C = midPoint.lengthSquared3() - radius2;
		const hkReal det = B * B - A * C;

		if (det <= 0)
		{
			//
			//	Infinite ray does not hit
			//
			goto returnFalse;
		}

		const hkReal sqDet = sqrtf(det);

		const hkReal t2 = -B - sqDet;
		const hkReal t = t2 + offset;

		if (t >= (A * results.m_hitFraction))
		{
			//
			//	hits behind endpoint or is greater than previous hit fraction
			//
			goto returnFalse;
		}

		if (t < 0)
		{
			//
			// start point inside
			//
			goto returnFalse;
		}

		//  Note: we know that t > 0
		//  Also that A > t
		//  So this division is safe and results in a point between 0 and 1

		const hkReal hitFraction = t / A;

		results.m_hitFraction = hitFraction;
		results.m_normal.setInterpolate4(input.m_from, input.m_to, hitFraction);
		results.m_normal.mul4(1.0f / m_radius);
		results.m_extraInfo = -1;
		return true;
	}

returnFalse:
	return false;
}
