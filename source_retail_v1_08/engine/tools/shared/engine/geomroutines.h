//------------------------------------------------------------------
//
//	FILE	  : GeomRoutine:s.h
//
//	PURPOSE	  : Defines several useful templated geometry functions.
//
//	CREATED	  : 1st May 1996
//
//	COPYRIGHT : Monolith Productions Inc. 1996-2000
//
//------------------------------------------------------------------

#ifndef __GEOMROUTINES_H__
	#define __GEOMROUTINES_H__


	// Includes....
    #ifndef __GEOMETRY_H__
	#include "geometry.h"
    #endif

    #ifndef __LTBASETYPES_H__
	#include "ltbasetypes.h"
    #endif



	// Defines....
	#define	LOCATE_POINT_STACKSIZE	4000
	#define ALL_FLAGS		(uint32)0xFFFFFFFF



	// Functions....

	// These can be used to build a frame of reference given a direction vector.
	// - pVec must specify the forward vector.  The output forward vector will be this value.
	// - pUpRef is an up 'reference vector'.. it'll make the up vector as close to that as possible.
	//   If pUpRef is LTNULL, it will use (0,1,0).
	void gr_GetPerpendicularVector(LTVector *pVec, LTVector *pUpRef, LTVector *pPerp);
	void gr_BuildFrameOfReference(LTVector *pVec, LTVector *pUpRef, LTVector *pRight, LTVector *pUp, LTVector *pForward);


	// Setup a matrix from euler angles.
	#define SetupMatrixEuler gr_SetupMatrixEuler
	void gr_SetupMatrixEuler(const LTVector vAngles, float mat[4][4]); // Use this one.
	void gr_SetupMatrixEuler(float mat[4][4], float pitch, float yaw, float roll); // Use the other form for consistency..

	// Convert euler angles to a LTRotation.
	void gr_EulerToRotation(const LTVector vAngles, LTRotation *pRot);
	void gr_EulerToRotation(float pitch, float yaw, float roll, LTRotation *pRot);

	// Convert euler angles to orientation vectors.
	void gr_GetEulerVectors(
		const LTVector vAngles,
		LTVector &vRight,
		LTVector &vUp,
		LTVector &vForward);


	// Make a LTMatrix from a LTRotation.
	void RotationToMatrix(LTRotation *pRot, LTMatrix *pMatrix);
	void MatrixToRotation(LTMatrix *pMatrix, LTRotation *pRot);

	
	// Get vectors from a rotation.
	void gr_GetRotationVectors(LTRotation *pRot, LTVector *pRight, LTVector *pUp, LTVector *pForward);

	// Interpolate between 2 rotations.
	void gr_InterpolateRotation(LTRotation *pDest, LTRotation *pRot1, LTRotation *pRot2, float t);

	
	// ----------------------------------------------------------------------- //
	//   Routine:  SetupTransformation
	//   Purpose:  Sets up a transformation matrix given a position and angles.
	// ----------------------------------------------------------------------- //
	void gr_SetupTransformation(LTVector *pPos, LTRotation *pQuat, LTVector *pScale, LTMatrix *pMat);
	
	void gr_FindClosestPointOnVector( LTVector *pvA, LTVector *pvB, LTVector *pvPt, float *pT );


	// Setup a rotation matrix that goes around the specified vector with the specified angle.
	void gr_SetupRotationAroundVector(LTMatrix *pMat, LTVector v, float angle);

	// Setup a world model transform.  Since WorldModel transforms need to take the
	// world's translation into account, this routine simplifies building its 
	// transformation matrix.
	void gr_SetupWMTransform(
		LTVector *pWorldTranslation,
		LTVector *pPos,			// Position and rotation.
		LTRotation *pRot,
		LTMatrix *pOutForward,	// Output forward and backwards transforms.
		LTMatrix *pOutBack);

	// Fills in the point of intersection of the 3 planes.
	// Returns LTFALSE if any of them are parallel.
	LTBOOL gr_IntersectPlanes(
		LTPlane &plane0,
		LTPlane &plane1,
		LTPlane &plane2,
		LTVector &vOut);



	// ----------------------------------------------------------------------- //
	//
	//      Routine:        g_PtInCube
	//
	//      Purpose:        Tells if the given point is inside the cube.
	//
	// ----------------------------------------------------------------------- //

	template<class V>
	inline LTBOOL g_PtInCube( V *pPt, V *pMin, V *pMax )
	{
		if( (pPt->x < pMin->x) || (pPt->x > pMax->x) )	return LTFALSE;
		if( (pPt->y < pMin->y) || (pPt->y > pMax->y) )	return LTFALSE;
		if( (pPt->z < pMin->z) || (pPt->z > pMax->z) )	return LTFALSE;
		return LTTRUE;
	}



	// ----------------------------------------------------------------------- //
	//
	//      Routine:        g_TriArea2
	//
	//      Purpose:        Returns twice the signed area of the triangle
	//                      defined by A, B, C, in the plane with normal N.
	//
	// ----------------------------------------------------------------------- //

	template<class T>
	inline T g_TriArea2( const TVector3<T> N, const TVector3<T> A, const TVector3<T> B, const TVector3<T> C )
	{
		return N.Dot( (B - A).Cross(C - A) );
	}




	// ----------------------------------------------------------------------- //
	//
	//      Routine:        g_GenerateNormal
	//
	//      Purpose:        Generates the normal for the given polygon using
	//                      Newell's method.
	//
	// ----------------------------------------------------------------------- //

	template<class P>
	void g_GenerateNormal( P *pPoly )
	{
		TVector3<double> vNormal(0.0, 0.0, 0.0);
		TVector3<double> vCenter(0.0, 0.0, 0.0);


		LTASSERT( pPoly->NumVerts() >= 3, "Error: Attempted to generate polygon for invalid polygon" );

		const LTVector& vLastPt = pPoly->Pt(pPoly->NumVerts()-1);
		TVector3<double> vPrevPt( vLastPt.x, vLastPt.y, vLastPt.z );
		for( uint32 cur=0; cur < pPoly->NumVerts(); cur++ )
		{
			const LTVector& vPt = pPoly->Pt(cur);
			TVector3<double> vCurrPt( vPt.x, vPt.y, vPt.z );
			vCenter += vCurrPt;

			vNormal.x += (vPrevPt.y - vCurrPt.y) * (vPrevPt.z + vCurrPt.z);
			vNormal.y += (vPrevPt.z - vCurrPt.z) * (vPrevPt.x + vCurrPt.x);
			vNormal.z += (vPrevPt.x - vCurrPt.x) * (vPrevPt.y + vCurrPt.y);

			vPrevPt = vCurrPt;
		}

		if( vNormal == TVector3<double>::GetIdentity() )
		{
			vNormal.Init(0.0, 1.0, 0.0);
		}
		else
		{
			vNormal.Normalize();
		}

		const double fDist = vNormal.Dot( vCenter / (float)pPoly->NumVerts() );
		pPoly->Normal() = LTVector((float)vNormal.x, (float)vNormal.y, (float)vNormal.z);
		pPoly->Dist() = (float)fDist;
	}



	template<class T, class F>
	inline LTBOOL g_IsInsideTheTree( T *pRoot, TVector3<F> &pt )
	{
		F		dot;

		while(1)
		{
			dot = pRoot->Normal().Dot(pt) - pRoot->Dist();

			if( dot > POINT_SIDE_EPSILON )
			{
				pRoot = pRoot->m_Sides[FrontSide];
				if( !pRoot )
					return LTTRUE;
			}
			else
			{
				pRoot = pRoot->m_Sides[BackSide];
				if( !pRoot )
					return LTFALSE;
			}				
		}
	}


	template<class T, class F>
	T* g_IntersectRay( T *pRoot, TVector3<F> &pt, TVector3<F> &dir, F &t, TVector3<F> &intersection, uint32 flags )
	{
		F dot, dirDot, dot2;
		T *pRet;
		LTVector vTemp;


		dot = DIST_TO_PLANE(pt, *pRoot->m_pPlane);
		dirDot = pRoot->m_pPlane->m_Normal.Dot(dir);
		
		if( dot > POINT_SIDE_EPSILON )
		{
			// Front side.
			if( !(pRoot->m_Sides[FrontSide]->m_Flags & (NF_IN|NF_OUT)) )
			{
				if( (pRet = g_IntersectRay(pRoot->m_Sides[FrontSide], pt, dir, t, intersection, flags)) )
					return pRet;
			}
											  
			// Test the node's polygon.
			if( dirDot < ZERO )
			{
				VEC_ADD(vTemp, pt, dir);
				dot2 = DIST_TO_PLANE(vTemp, *pRoot->m_pPlane);

				t = -dot / (dot2 - dot);
				intersection = pt + (dir * t);

				if( g_InsideConvex(pRoot, intersection) )
					return pRoot;
			}
			
			// Back side.
			if( !(pRoot->m_Sides[BackSide]->m_Flags & (NF_IN|NF_OUT)) )
				if( dirDot <= ZERO )
					if( (pRet = g_IntersectRay(pRoot->m_Sides[BackSide], pt, dir, t, intersection, flags)) )
						return pRet;
		}
		else
		{
			// Back side.
			if( !(pRoot->m_Sides[BackSide]->m_Flags & (NF_IN|NF_OUT)) )
				if( (pRet = g_IntersectRay(pRoot->m_Sides[BackSide], pt, dir, t, intersection, flags)) )
					return pRet;

			// Front side.
			if( !(pRoot->m_Sides[FrontSide]->m_Flags & (NF_IN|NF_OUT)) )
				if( dirDot >= ZERO )
					if( (pRet = g_IntersectRay(pRoot->m_Sides[FrontSide], pt, dir, t, intersection, flags)) )
						return pRet;
		}

		return LTNULL;
	}


	
	// ----------------------------------------------------------------------- //
	//      Routine:        g_LocatePointInTree
	//      Purpose:        Finds where the given point is in the BSP tree.
	//						Returns the node it's in if it's inside, or NODE_OUT if it's outside.
	// ----------------------------------------------------------------------- //

	template<class M, class F>
	int g_LocatePointInTree( M *pWorld, TVector3<F> &point, int iRoot )
	{
		F			dot;
		CNode		*pRoot;
		int			side;
		
		while(1)
		{
			pRoot = pWorld->GetNode( iRoot );
			dot = pRoot->Normal().Dot(point) - pRoot->Dist();

			side = (dot > 0.0f) ? FrontSide : BackSide;
			
			if( pRoot->m_Sides[side] >= 0 )
				iRoot = pRoot->m_Sides[side];
			else
				return (side == FrontSide) ? iRoot : NODE_OUT;
		}
	}

	
	// ----------------------------------------------------------------------- //
	//
	//      Routine:        g_DistToClosestEdge
	//
	//      Purpose:        Finds the distance to the closest edge in the polygon.
	//
	// ----------------------------------------------------------------------- //

	template<class M, class P, class F>
	inline F g_DistToClosestEdge( M *pModel, P *pRoot, TVector3<F> &pos )
	{
		F				dot, minDist = (F)MAX_CREAL;
		TVector3<F>		normal;
		uint32			i;


		for( i=0; i < pRoot->m_Indices; i++ )
		{
			normal = pRoot->m_Plane.m_Normal.Cross( pRoot->NextPt(pModel, i) - pRoot->Pt(pModel, i) );
			normal.Normalize();

			dot = normal.Dot( pos - pRoot->Pt(pModel,i) );
			dot = ABS(dot);
			if( dot < minDist )
				minDist = dot;
		}
	
		
		return minDist;
	}

	inline void FindClosestPointOnVector( LTVector *pvA, LTVector *pvB, LTVector *pvPt, float *pT )
	{
		float fMagSqrAB, fMagSqrAP, fMagSqrBP;

		fMagSqrAB = (*pvB - *pvA).MagSqr();
		fMagSqrAP = (*pvPt - *pvA).MagSqr();
		fMagSqrBP = (*pvPt - *pvB).MagSqr();

		*pT = ( 0.5f / fMagSqrAB ) * ( fMagSqrAP + fMagSqrAB - fMagSqrBP );
	}

#endif
