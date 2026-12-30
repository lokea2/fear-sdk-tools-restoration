//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditVert.h
//
//	PURPOSE	  : Defines the CEditVert class.
//
//	CREATED	  : October 5 1996
//
//
//------------------------------------------------------------------

#ifndef __EDITVERT_H__
#define __EDITVERT_H__


	// Includes....


	// FEAR: a 16-byte vertex, the position and its color (Jupiter's editor fields and flags are gone)
	class CEditVert : public LTVector
	{
	public:
						CEditVert() :
							m_nR(255),
							m_nG(255),
							m_nB(255),
							m_nA(255)
						{
						}

						CEditVert( const CVector &vec ) :
							LTVector(vec),
							m_nR(255),
							m_nG(255),
							m_nB(255),
							m_nA(255)
						{
						}

			void		operator = ( const CEditVert& other )
			{
				m_nR = other.m_nR;
				m_nG = other.m_nG;
				m_nB = other.m_nB;
				m_nA = other.m_nA;
				x=other.x; y=other.y; z=other.z;
			}

			void		operator = ( const LTVector& other )	{ x=other.x; y=other.y; z=other.z; }

	public:
			//the actual color of this vertex
			uint8		m_nR;
			uint8		m_nG;
			uint8		m_nB;
			uint8		m_nA;
	};


	typedef CMoArray<CEditVert>		CEditVertArray;


#endif  // __EDITVERT_H__


