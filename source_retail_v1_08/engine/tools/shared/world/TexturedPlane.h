#ifndef __TEXTUREDPLANE_H__
#define __TEXTUREDPLANE_H__

#include "editregion.h"

class CLTANode;
class CLTAFile;


class CTexturedPlane
{
	public:

		CTexturedPlane();
		CTexturedPlane(const CTexturedPlane& rhs);
		~CTexturedPlane() {}	// FEAR: not virtual, 0x24 bytes (O, P, Q)

		void				CopyTextureAttributes(const CTexturedPlane *pOther);
					
		void				GetTextureSpace(CVector &outO, CVector &outP, CVector &outQ)
		{
			outO = O;
			outP = P;
			outQ = Q;
		}

		void				SetTextureSpace(const LTVector& vNormal, const LTVector& newO, const LTVector& newP, const LTVector& newQ);

	// Accessors.
	public:

		const LTVector&		GetO() const				{ return O; }
		const LTVector&		GetP() const 				{ return P; }
		const LTVector&		GetQ() const				{ return Q; }

		void				SetO(const LTVector& tempO)	{ O = tempO; }
		void				SetP(const LTVector& tempP)	{ P = tempP; }
		void				SetQ(const LTVector& tempQ)	{ Q = tempQ; }

	//for streaming too and from an LTA
	public:

		void				SaveTextureInfoLTA( CLTAFile* pFile, uint32 level );

		void				LoadTextureInfoLTA( CLTANode* pNode );


		// FEAR: the texture name moved to CEditPoly::m_pMaterial

	protected:

		LTVector				O, P, Q;

};

#endif
