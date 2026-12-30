// Shapes.cpp : builds the vertices of simple shapes.

#include "bdefs.h"
#include "Shapes.h"

bool CShapes::CreateCone(float fRadius, float fHeight, uint32 dwSides, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals)
{
#line 26
	LTASSERT(pVertices, "CShapes::CreateCone");
	if(!pVertices)
		return false;

#line 31
	LTASSERT(dwSides >= 2, "CShapes::CreateCone");
	if(dwSides < 2)
		return false;

	pVertices->clear();

	LTVector vVertex(0.0f, 0.0f, 0.0f);
	pVertices->push_back(vVertex);

	vVertex.z = fHeight;
	for(uint32 i=0; i <= dwSides; i++)
	{
		float fAngle = (float)i * MATH_CIRCLE / (float)dwSides;
		vVertex.x = cosf(fAngle) * fRadius;
		vVertex.y = sinf(fAngle) * fRadius;
		pVertices->push_back(vVertex);
	}

	return true;
}

bool CShapes::CreateOpenCylinder(float fRadius1, float fRadius2, float fHeight, uint32 dwSides, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals)
{
#line 60
	LTASSERT(pVertices, "CShapes::CreateOpenCylinder");
	if(!pVertices)
		return false;

#line 65
	LTASSERT(dwSides >= 2, "CShapes::CreateOpenCylinder");
	if(dwSides < 2)
		return false;

	pVertices->clear();

	for(uint32 i=0; i <= dwSides; i++)
	{
		float fAngle = (float)i * MATH_CIRCLE / (float)dwSides;
		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		LTVector v1(fCos * fRadius1, fSin * fRadius1, 0.0f);
		pVertices->push_back(v1);
		LTVector v2(fCos * fRadius2, fSin * fRadius2, fHeight);
		pVertices->push_back(v2);
	}

	return true;
}

bool CShapes::CreateOpenCylinderWireframe(float fRadius1, float fRadius2, float fHeight, uint32 dwSides, std::vector<LTVector>* pVertices)
{
#line 101
	LTASSERT(pVertices, "CShapes::CreateOpenCylinderWireframe");
	if(!pVertices)
		return false;

#line 106
	LTASSERT(dwSides >= 2, "CShapes::CreateOpenCylinderWireframe");
	if(dwSides < 2)
		return false;

	pVertices->clear();

	LTVector vPrev1, vPrev2;
	for(uint32 i=0; i <= dwSides; i++)
	{
		float fAngle = (float)i * MATH_CIRCLE / (float)dwSides;
		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		LTVector v1(fCos * fRadius1, fSin * fRadius1, 0.0f);
		pVertices->push_back(v1);
		LTVector v2(fCos * fRadius2, fSin * fRadius2, fHeight);
		pVertices->push_back(v2);

		if(i != 0)
		{
			pVertices->push_back(vPrev1);
			pVertices->push_back(v1);
			pVertices->push_back(vPrev2);
			pVertices->push_back(v2);
		}

		vPrev1 = v1;
		vPrev2 = v2;
	}

	return true;
}

bool CShapes::CreateFlatArc(float fStartAngle, float fEndAngle, float fRadius1, float fRadius2, uint32 dwSides, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals)
{
#line 158
	LTASSERT(pVertices, "CShapes::CreateFlatArc");
	if(!pVertices)
		return false;

#line 163
	LTASSERT(dwSides >= 1, "CShapes::CreateFlatArc");
	if(dwSides < 1)
		return false;

	for(uint32 i=0; i <= dwSides; i++)
	{
		float fPercent = (float)i / (float)dwSides;
		float fAngle = fStartAngle * (1.0f - fPercent) + fEndAngle * fPercent;
		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		LTVector v1(fCos * fRadius2, fSin * fRadius2, 0.0f);
		pVertices->push_back(v1);
		LTVector v2(fCos * fRadius1, fSin * fRadius1, 0.0f);
		pVertices->push_back(v2);
	}

	return true;
}

bool CShapes::CreateFlatArcWireframe(float fStartAngle, float fEndAngle, float fRadius1, float fRadius2, uint32 dwSides, std::vector<LTVector>* pVertices)
{
#line 195
	LTASSERT(pVertices, "CShapes::CreateFlatArcWireframe");
	if(!pVertices)
		return false;

#line 200
	LTASSERT(dwSides >= 1, "CShapes::CreateFlatArcWireframe");
	if(dwSides < 1)
		return false;

	LTVector vPrev1, vPrev2;
	for(uint32 i=0; i <= dwSides; i++)
	{
		float fPercent = (float)i / (float)dwSides;
		float fAngle = fStartAngle * (1.0f - fPercent) + fEndAngle * fPercent;
		float fCos = cosf(fAngle);
		float fSin = sinf(fAngle);

		LTVector v1(fCos * fRadius2, fSin * fRadius2, 0.0f);
		pVertices->push_back(v1);
		LTVector v2(fCos * fRadius1, fSin * fRadius1, 0.0f);
		pVertices->push_back(v2);

		if(i != 0)
		{
			pVertices->push_back(vPrev1);
			pVertices->push_back(v1);
			pVertices->push_back(vPrev2);
			pVertices->push_back(v2);
		}

		vPrev1 = v1;
		vPrev2 = v2;
	}

	return true;
}

bool CShapes::CreatePlaneYZ(float fWidth, float fHeight, uint32 dwWidthSegments, uint32 dwHeightSegments, std::vector<LTVector>* pVertices, std::vector<LTVector>* pNormals)
{
#line 247
	LTASSERT(pVertices, "CShapes::CreatePlaneXY");
	if(!pVertices)
		return false;

	pVertices->clear();

	float fStepY = fWidth / (float)(dwWidthSegments + 1);
	float fStepZ = fHeight / (float)(dwHeightSegments + 1);
	float fHalfY = fWidth * 0.5f;
	float fHalfZ = fHeight * 0.5f;

	uint32 dwRow = 0;
	float y;

	// every second row goes back
	for(float z = -fHalfZ; z < fHalfZ; z += fStepZ)
	{
		if((dwRow & 1) == 0)
		{
			for(y = -fHalfY; y < fHalfY; y += fStepY)
			{
				pVertices->push_back(LTVector(0.0f, y, z));
				pVertices->push_back(LTVector(0.0f, y, z + fStepZ));
				if(pNormals)
				{
					pNormals->push_back(LTVector(1.0f, 0.0f, 0.0f));
					pNormals->push_back(LTVector(1.0f, 0.0f, 0.0f));
				}
			}

			pVertices->push_back(LTVector(0.0f, fHalfY, z));
			pVertices->push_back(LTVector(0.0f, fHalfY, z + fStepZ));
			if(pNormals)
			{
				pNormals->push_back(LTVector(1.0f, 0.0f, 0.0f));
				pNormals->push_back(LTVector(1.0f, 0.0f, 0.0f));
			}
		}
		else
		{
			for(y = fHalfY; y > -fHalfY; y -= fStepY)
			{
				pVertices->push_back(LTVector(0.0f, y, z));
				pVertices->push_back(LTVector(0.0f, y, z + fStepZ));
				if(pNormals)
				{
					pNormals->push_back(LTVector(-1.0f, 0.0f, 0.0f));
					pNormals->push_back(LTVector(-1.0f, 0.0f, 0.0f));
				}
			}

			pVertices->push_back(LTVector(0.0f, -fHalfY, z));
			pVertices->push_back(LTVector(0.0f, -fHalfY, z + fStepZ));
			if(pNormals)
			{
				pNormals->push_back(LTVector(-1.0f, 0.0f, 0.0f));
				pNormals->push_back(LTVector(-1.0f, 0.0f, 0.0f));
			}
		}

		dwRow++;
	}

	return true;
}

bool CShapes::CreatePlaneYZWireframe(float fWidth, float fHeight, uint32 dwWidthSegments, uint32 dwHeightSegments, std::vector<LTVector>* pVertices)
{
#line 322
	LTASSERT(pVertices, "CShapes::CreatePlaneYZWireframe");
	if(!pVertices)
		return false;

	pVertices->clear();

	float fStepY = fWidth / (float)(dwWidthSegments + 1);
	float fStepZ = fHeight / (float)(dwHeightSegments + 1);
	float fHalfY = fWidth * 0.5f;
	float fHalfZ = fHeight * 0.5f;

	for(float z = -fHalfZ; z < fHalfZ; z += fStepZ)
	{
		LTVector v1(0.0f, -fHalfY, z);
		LTVector v2(0.0f, fHalfY, z);
		pVertices->push_back(v1);
		pVertices->push_back(v2);
	}

	LTVector vStart1(0.0f, -fHalfY, fHalfZ);
	LTVector vStart2(0.0f, fHalfY, fHalfZ);
	pVertices->push_back(vStart1);
	pVertices->push_back(vStart2);

	for(float y = -fHalfY; y < fHalfY; y += fStepY)
	{
		LTVector v1(0.0f, y, -fHalfZ);
		LTVector v2(0.0f, y, fHalfZ);
		pVertices->push_back(v1);
		pVertices->push_back(v2);
	}

	LTVector vEnd1(0.0f, fHalfY, -fHalfZ);
	LTVector vEnd2(0.0f, fHalfY, fHalfZ);
	pVertices->push_back(vEnd1);
	pVertices->push_back(vEnd2);

	return true;
}

bool CShapes::CreateCapsuleWireframe(float fRadius, float fLength, uint32 dwSegments, uint32 dwSides, std::vector<LTVector>* pVertices)
{
	float fHalfLength = fLength * 0.5f;
	uint32 i, j;

	std::vector<LTVector> aPrevRing;
	std::vector<LTVector> aRing;
	LTVector vPrev, vCur;
	uint32 dwCapSegments = dwSides / 2;

	// the upper cap
	for(i=0; i < dwCapSegments; i++)
	{
		vCur.y = sinf((float)i * MATH_HALFPI / (float)dwCapSegments) * fRadius;
		float fRingRadius = cosf(LTArcSin(vCur.y * (1.0f / fRadius))) * fRadius;
		vCur.y += fHalfLength;
		vPrev.y = vCur.y;
		vPrev.x = fRingRadius;
		vPrev.z = 0.0f;

		aRing.resize(0);
		aRing.push_back(vPrev);

		for(j=1; j <= dwSides; j++)
		{
			float fSide = (float)j * MATH_CIRCLE / (float)dwSides;
			vCur.x = cosf(fSide) * fRingRadius;
			vCur.z = sinf(fSide) * fRingRadius;

			pVertices->push_back(vPrev);
			pVertices->push_back(vCur);
			if(i != 0)
			{
				pVertices->push_back(aPrevRing[j]);
				pVertices->push_back(vCur);
			}

			vPrev = vCur;
			aRing.push_back(vCur);
		}

		aPrevRing = aRing;
	}

	for(i=0; i < aPrevRing.size(); i++)
	{
		pVertices->push_back(aPrevRing[i]);
		pVertices->push_back(LTVector(0.0f, fHalfLength + fRadius, 0.0f));
	}

	// the middle part
	for(i=0; i < dwSegments; i++)
	{
		vCur.y = (float)i * fLength / (float)(dwSegments - 1) - fHalfLength;
		vPrev = LTVector(fRadius, vCur.y, 0.0f);

		aRing.resize(0);
		aRing.push_back(vPrev);

		for(j=1; j <= dwSides; j++)
		{
			float fSide = (float)j * MATH_CIRCLE / (float)dwSides;
			vCur.x = cosf(fSide) * fRadius;
			vCur.z = sinf(fSide) * fRadius;

			pVertices->push_back(vPrev);
			pVertices->push_back(vCur);
			if(i != 0)
			{
				pVertices->push_back(aPrevRing[j]);
				pVertices->push_back(vCur);
			}

			vPrev = vCur;
			aRing.push_back(vCur);
		}

		aPrevRing = aRing;
	}

	// the lower cap
	for(i=0; i < dwSides / 2; i++)
	{
		vCur.y = -(sinf((float)i * MATH_HALFPI / (float)(dwSides / 2)) * fRadius);
		float fRingRadius = cosf(LTArcSin(vCur.y * (1.0f / fRadius))) * fRadius;
		vCur.y -= fHalfLength;
		vPrev.y = vCur.y;
		vPrev.x = fRingRadius;
		vPrev.z = 0.0f;

		aRing.resize(0);
		aRing.push_back(vPrev);

		for(j=1; j <= dwSides; j++)
		{
			float fSide = (float)j * MATH_CIRCLE / (float)dwSides;
			vCur.x = cosf(fSide) * fRingRadius;
			vCur.z = sinf(fSide) * fRingRadius;

			pVertices->push_back(vPrev);
			pVertices->push_back(vCur);
			if(i != 0)
			{
				pVertices->push_back(aPrevRing[j]);
				pVertices->push_back(vCur);
			}

			vPrev = vCur;
			aRing.push_back(vCur);
		}

		aPrevRing = aRing;
	}

	for(i=0; i < aPrevRing.size(); i++)
	{
		pVertices->push_back(aPrevRing[i]);
		pVertices->push_back(LTVector(0.0f, -fRadius - fHalfLength, 0.0f));
	}

	return true;
}
