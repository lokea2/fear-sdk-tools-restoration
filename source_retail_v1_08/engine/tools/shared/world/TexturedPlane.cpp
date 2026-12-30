#include "bdefs.h"
#include "texturedplane.h"
#include "ltamgr.h"
#include "ltasaveutils.h"
#include "de_world.h"

CTexturedPlane::CTexturedPlane()
{
	P.Init( 1.0f, 0.0f, 0.0f );
	Q.Init( 0.0f, 0.0f, 1.0f );
	O.Init( 0.0f, 0.0f, 0.0f );
}

CTexturedPlane::CTexturedPlane(const CTexturedPlane& rhs)
{
	P.Init( 1.0f, 0.0f, 0.0f );
	Q.Init( 0.0f, 0.0f, 1.0f );
	O.Init( 0.0f, 0.0f, 0.0f );
	CopyTextureAttributes(&rhs);
}






void CTexturedPlane::CopyTextureAttributes(const CTexturedPlane *pOther)
{
	ASSERT(pOther);

	O = pOther->O;
	P = pOther->P;
	Q = pOther->Q;

}

void CTexturedPlane::LoadTextureInfoLTA( CLTANode* pNode )
{
	CLTANode* pTemp;
	pTemp = pNode->GetElement(1);// PairCdrNode( shallow_find_list(pTextureInfo, "O") );
	O.x = GetFloat( pTemp->GetElement(0) );
	O.y = GetFloat( pTemp->GetElement(1) );
	O.z = GetFloat( pTemp->GetElement(2) );
	pTemp = pNode->GetElement(2); // PairCdrNode( shallow_find_list(pTextureInfo, "P") );
	P.x = GetFloat( pTemp->GetElement(0) );
	P.y = GetFloat( pTemp->GetElement(1) );
	P.z = GetFloat( pTemp->GetElement(2) );
	pTemp = pNode->GetElement(3); //PairCdrNode( shallow_find_list(pTextureInfo, "Q") );
	Q.x = GetFloat( pTemp->GetElement(0) );
	Q.y = GetFloat( pTemp->GetElement(1) );
	Q.z = GetFloat( pTemp->GetElement(2) );

	if (LTIsNaN(P) || LTIsNaN(Q))
	{
		P.Init( 1.0f, 0.0f, 0.0f );
		Q.Init( 0.0f, 0.0f, 1.0f );
	}
}

void CTexturedPlane::SaveTextureInfoLTA( CLTAFile* pFile, uint32 level )
{
	PrependTabs(pFile, level);
	pFile->WriteStr("( textureinfo ");
		PrependTabs(pFile, level+1);
		pFile->WriteStrF("( 0x%.8X 0x%.8X 0x%.8X )", *(uint32*)&O.x, *(uint32*)&O.y, *(uint32*)&O.z );
		PrependTabs(pFile, level+1);
		pFile->WriteStrF("( 0x%.8X 0x%.8X 0x%.8X )", *(uint32*)&P.x, *(uint32*)&P.y, *(uint32*)&P.z );
		PrependTabs(pFile, level+1);
		pFile->WriteStrF("( 0x%.8X 0x%.8X 0x%.8X )", *(uint32*)&Q.x, *(uint32*)&Q.y, *(uint32*)&Q.z );
	PrependTabs(pFile, level);
	pFile->WriteStr(")");
}

void CTexturedPlane::SetTextureSpace(const LTVector& N, const LTVector& newO, const LTVector& newP, const LTVector& newQ)
{
	O = newO;
	P = newP;
	Q = newQ;

	//see if they are close to being perpendicular to each other
	//if they are we don't need to do anything, but otherwise
	//we need to reset them so they are perpindicular. This fixes
	//the bug where through continual realigning, the PQ vectors
	//would collapse on each other -JohnO
	//
	// Also, we need to preserve texture alignments, so the textures
	// don't get messed up whenever we re-orthogonalize the P and Q. -David C.

	if( fabs(P.Dot(Q)) > 0.001f )
	{	
		// Make sure P and Q are perpendicular, while preserving the texture alignment

		const float dot = P.Dot(Q); // dot product of P and Q

		float t; // scaling amount

		float a, b, c; // variables in quadratic formula

		// What we're going to do here is move the P and Q vectors along the line of the 
		// surface normal until they become perpendicular.  Which direction we move them
		// depends on whether the angle they make is acute or oblique.

		if (dot < 0.0f) // oblique angle
		{ 

			a = (N.x * N.x) + (N.y * N.y) + (N.z * N.z);

			b = (P.x * N.x) + (Q.x * N.x) + 
				(P.y * N.y) + (Q.y * N.y) +
				(P.z * N.z) + (Q.z * N.z) ;

			c = (P.x * Q.x) + (P.y * Q.y) + (P.z * Q.z);
		}
		if (dot > 0.0f) // acute angle
		{ 

			a = -(N.x * N.x) - (N.y * N.y) - (N.z * N.z);

			b = (P.x * N.x) - (Q.x * N.x) + 
				(P.y * N.y) - (Q.y * N.y) +
				(P.z * N.z) - (Q.z * N.z) ;

			c = (P.x * Q.x) + (P.y * Q.y) + (P.z * Q.z);
		}

		// quadratic formula

		t = (-b + sqrtf((b * b) - (4 * a * c))) / (2 * a);


		if (dot < 0.0f) 
		{
			P = P + (N * t);
			Q = Q + (N * t);
		}

		if (dot > 0.0f) 
		{
			P = P - (N * t);
			Q = Q + (N * t);
		}	
	}
}
