//------------------------------------------------------------------
//
//	FILE	  : PreBlockerPoly.h
//
//	PURPOSE	  : Defines the CPreBlockerPoly class, which is used 
//              to hold information about polygons that block physics
//
//	CREATED	  : 2nd May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __PREBLOCKERPOLY_H__
#define __PREBLOCKERPOLY_H__

	// Includes....
	#include "bdefs.h"
	#include "preplane.h"
	#include "prebasepoly.h"



	class CPreBlockerPoly : public CGLLNode
	{
		public:

			// Constructor
								CPreBlockerPoly()		{}
			virtual				~CPreBlockerPoly()		{}


		public:

			PVector&			Normal()				{ return GetPlane().m_Normal; }
			const PVector&		Normal() const			{ return GetPlane().m_Normal; }
			PReal&				Dist()					{ return GetPlane().m_Dist; }
			const PReal&		Dist() const			{ return GetPlane().m_Dist; }

			LTPlane&			GetPlane()				{ return m_Plane; }
			const LTPlane&	GetPlane() const		{ return m_Plane; }

		
		private:

			//the plane that this polygon lies in
			LTPlane			m_Plane;

		public:

			//this must come last
			BASEPOLY_MEMBER()

	};


	// Retail branches on the set-count flag after placement construction.
#pragma push_macro("CreatePoly")
#undef CreatePoly
	template<>
	inline CPreBlockerPoly* CPreBasePolyInitializer<CPreBlockerPoly>::CreatePoly(
		uint32 nVerts, bool bSetNumVerts)
	{
#line 45 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\preprocessor\\prebasepoly.h"
		ASSERT(nVerts >= 3);
		uint32 size = sizeof(CPreBlockerPoly) + sizeof(CPolyVert) * (nVerts - 3);
		void* memory = ::operator new[](size);
		if(!memory)
			return NULL;

		const bool setCount = bSetNumVerts;
		CPreBlockerPoly* pPoly = ::new (memory) CPreBlockerPoly;
		pPoly->m_BasePoly.m_nMaxVerts = (uint16)nVerts;
		if(setCount)
			pPoly->m_BasePoly.SetNumVerts((uint16)nVerts);
		else
			pPoly->m_BasePoly.SetNumVerts(0);
		return pPoly;
	}
#pragma pop_macro("CreatePoly")

#endif

