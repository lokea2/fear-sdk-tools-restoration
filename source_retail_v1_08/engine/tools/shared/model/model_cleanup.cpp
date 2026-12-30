
#include "bdefs.h"
#include "model.h"
#include "model_ops.h"
#include "model_cleanup.h"


typedef struct VertPolyAdjacency_t
{
	CMoArray<DWORD>	m_Tris;
} VertPolyAdjacency;



static bool gn_BuildVertexNormals(PieceLOD *pPiece, CMoArray<LTVector> &triNormals)
{
	DWORD i, j;
	VertPolyAdjacency *pAdjacent;
	ModelTri *pCurTri;
	ModelVert *pCurVert;

	// compute the vertex normals
	pAdjacent = new VertPolyAdjacency[pPiece->m_Verts.GetSize()];
	if(!pAdjacent)
		return false;

	for(i = 0; i < pPiece->m_Tris; i++)
	{
		pCurTri = &pPiece->m_Tris[i];

		pAdjacent[pCurTri->m_Indices[0]].m_Tris.Append(i);
		pAdjacent[pCurTri->m_Indices[1]].m_Tris.Append(i);
		pAdjacent[pCurTri->m_Indices[2]].m_Tris.Append(i);
	}

	for(i = 0; i < pPiece->m_Verts; i++)
	{
		pCurVert = &pPiece->m_Verts[i];
		
		pCurVert->m_Normal.Init();

		for(j = 0; j < pAdjacent[i].m_Tris; j++)
		{
			pCurVert->m_Normal += triNormals[pAdjacent[i].m_Tris[j]];
		}

		pCurVert->m_Normal /= (float)pAdjacent[i].m_Tris.GetSize();
		pCurVert->m_Normal.Normalize();
	}

	delete [] pAdjacent;
	return true;
}


bool gn_BuildTriNormals(PieceLOD *pPiece, CMoArray<LTVector> &normals)
{
	DWORD i;
	ModelTri *pCurTri;
	LTVector v1, v2;

	if(!normals.SetSize(pPiece->m_Tris.GetSize()))
		return false;

	// compute the polygon normals
	for(i=0; i < pPiece->m_Tris; i++)
	{
		pCurTri = &pPiece->m_Tris[i];

		ModelVert	&p0 = pPiece->m_Verts[pCurTri->m_Indices[0]];
		ModelVert	&p1 = pPiece->m_Verts[pCurTri->m_Indices[1]];
		ModelVert	&p2 = pPiece->m_Verts[pCurTri->m_Indices[2]];

		v1 = p2.m_Vec - p0.m_Vec;
		v2 = p1.m_Vec - p0.m_Vec;
		normals[i] = v1.Cross(v2);
		normals[i].Normalize();
	}

	return true;
}


bool gn_BuildModelVertexNormals(PieceLOD *pLOD)
{
	CMoArray<LTVector> normals;

	if(!gn_BuildTriNormals(pLOD, normals))
		return false;

	gn_BuildVertexNormals(pLOD, normals);

	return true;
}

// Does all of the LODs of all of the pieces
bool gn_BuildModelVertexNormals(Model *pModel)
{
	for(uint32 i=0; i < pModel->NumPieces(); i++)
	{
		ModelPiece *pPiece = pModel->GetPiece(i);

		for(uint32 iLOD=0; iLOD < pPiece->NumLODs(); iLOD++)
		{
			if(!gn_BuildModelVertexNormals(pPiece->GetLOD(iLOD)))
				return false;
		}
	}

	return true;
}
