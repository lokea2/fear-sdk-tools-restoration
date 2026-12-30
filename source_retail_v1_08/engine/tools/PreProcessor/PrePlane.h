//------------------------------------------------------------------
//
//	FILE	  : PrePlane.h
//
//	PURPOSE	  : Defines the CPrePlane class, which does most of
//              the polygon operations.
//
//	CREATED	  : July 28 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __PREPLANE_H__
	#define __PREPLANE_H__


	// Includes....
	#include "bdefs.h"

	// The surface stores distance separately from this shared normal.
	class CPrePlane
	{
	public:
		CPrePlane() : m_Index(0), m_nUses(0) {}
		explicit CPrePlane(const PVector& normal) : m_Index(0), m_nUses(0), m_Normal(normal) {}

		uint32 m_Index;
		uint32 m_nUses;
		PVector m_Normal;
	};


#endif



