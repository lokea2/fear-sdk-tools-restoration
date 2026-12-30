//------------------------------------------------------------------
//
//	FILE	  : PrePoly.cpp
//
//	PURPOSE	  : Implements the CPrePoly class.
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

// Includes....
#include "bdefs.h"
#include "prepoly.h"
#include "pregeometry.h"


// ----------------------------------------------------------------------- //
// Helpers.
// ----------------------------------------------------------------------- //

CPrePoly::CPrePoly()
{
	m_nSaveIndex					= (uint32)-1;
	m_nName					= 0;
	m_pOriginalBrushPoly	= NULL;
	m_pReplacement			= NULL;
	m_WorldIndex			= 0xFF;
}


CPrePoly::~CPrePoly()
{
	Term();
}


// ----------------------------------------------------------------------- //
// Clears out the polygon's data.
// ----------------------------------------------------------------------- //
void CPrePoly::Term()
{
}

// ----------------------------------------------------------------------- //
// Removes collinear vertices.
// ----------------------------------------------------------------------- //
void CPrePoly::RemoveCollinearVertices()
{
	LTPlane edgePlane;
	PReal dot;

	for(uint32 i = 0; i < NumVerts(); i++)
	{
		PVector &prev = PrevPt(i);
		PVector &next = NextPt(i);

		edgePlane.m_Normal = (next - prev).Cross(Normal());
		edgePlane.m_Normal.Normalize();
		edgePlane.m_Dist = edgePlane.m_Normal.Dot(prev);

		dot = edgePlane.DistTo(Pt(i));
		if(fabs(dot) < 0.0001f)
		{
			RemoveVert(i);
			--i;
		}
	}
}


BOOL CPrePoly::PostJoinFixup(PReal convexThreshold)
{
	RemoveCollinearVertices();
	
	if(!IsConvex(this, convexThreshold))
		return FALSE;

	if(NumVerts() < 3)
		return FALSE;

	return TRUE;
}
