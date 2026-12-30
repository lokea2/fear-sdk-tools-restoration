#include "bdefs.h"
#include "SectorVisBuilder.h"
#include "SectorTreeNode.h"
#include "SectorVisGeometry.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "PrefabRef.h"
#include "geomroutines.h"
#include "node_ops.h"
#include "ltstrutils.h"
#include "iltoutconverter.h"
#include "polyclip.h"
#include "conparse.h"
#include <algorithm>
#include <float.h>
#include <stdarg.h>

enum ESectorVisMessage
{
	eSectorWarning = 1,
	eSectorError,
	eSectorFatal
};

static const float k_fAxisAligned = 0.9999f; // named constant in retail, name not known
static bool IsSectorBrush(CWorldNode* pNode, const char* pszType)
{
	if (pNode->GetType() == Node_Brush)
	{
		CBaseProp* pProp = pNode->GetPropertyList()->GetProp("Type");
		if (pProp && pProp->GetType() == LT_PT_STRING)
		{
			if (stricmp(static_cast<CStringProp*>(pProp)->GetString(), pszType) != 0)
				return false;
			return true;
		}
	}
	return false;
}

CSectorVisBuilder::~CSectorVisBuilder()
{
	Term();
}

void CSectorVisBuilder::Report(uint32 nSeverity, const CSector* pSector, const char* pszFormat, ...)
{
	va_list Args;
	va_start(Args, pszFormat);

	if (m_pMessageFn)
	{
		char szBuffer[512];
		LTVSNPrintF(szBuffer, sizeof(szBuffer), pszFormat, Args);
		m_pMessageFn(nSeverity, pSector, szBuffer, m_pMessageData);
	}

	va_end(Args);
}

static bool IsAxisAligned(const CSector& Sector)
{
	if (Sector.m_Polies.GetSize() != 6)
		return false;

	for (uint32 nPoly = 0; nPoly < Sector.m_Polies.GetSize(); ++nPoly)
	{
		const LTVector& vNormal = Sector.m_Polies.Get(nPoly)->m_Plane.m_Normal;
		if (fabsf(vNormal.x) < k_fAxisAligned && fabsf(vNormal.y) < k_fAxisAligned && fabsf(vNormal.z) < k_fAxisAligned)
			return false;
	}
	return true;
}

static void CollectSectors(const CSectorTreeNode* pNode, CMoArray<CSector*>& Sectors, uint32& nNext)
{
	for (uint32 nSector = 0; nSector < pNode->m_Sectors.GetSize(); ++nSector)
	{
		CSector*& pSector = Sectors[nNext];
		pSector = pNode->m_Sectors.Get(nSector);
		++nNext;
	}

	if (pNode->GetChild(0))
		CollectSectors(pNode->GetChild(0), Sectors, nNext);
	if (pNode->GetChild(1))
		CollectSectors(pNode->GetChild(1), Sectors, nNext);
}

bool CSectorVisBuilder::RemoveSectorBrushes(CEditRegion* pRegion, CWorldNode* pNode)
{
	if (!pNode)
		return true;

	if (IsSectorBrush(pNode, "Sector") || IsSectorBrush(pNode, "ExtrudeSector") ||
		IsSectorBrush(pNode, "SemiExtrudeSector"))
	{
		if (pNode->m_Children.GetSize())
			Report(eSectorWarning, NULL, "Found children under node %s. These will be ignored in the level", pNode->GetName());

		no_DestroyNode(pRegion, pNode, TRUE);
	}
	else
	{
		for (GPOS Pos = pNode->m_Children.GetHeadPosition(); Pos; )
		{
			if (!RemoveSectorBrushes(pRegion, pNode->m_Children.GetNext(Pos)))
				return false;
		}
	}
	return true;
}

bool CSectorVisBuilder::VisitBrushes(CWorldNode* pNode, bool bIncludePrefabs,
	TBrushFn pFn, CWorldNode* pPrefab, const LTMatrix& mTransform)
{
	if (!pNode)
		return true;

	if (pNode->GetType() == Node_PrefabRef && bIncludePrefabs)
	{
		const CWorldNode* pTree = static_cast<CPrefabRef*>(pNode)->GetPrefabTree();
		if (pTree)
		{
			LTMatrix mTranslation, mRotation;
			mTranslation.Identity();
			mTranslation.SetTranslation(pNode->GetPos());
			mRotation.Identity();
			gr_SetupMatrixEuler(pNode->GetOr(), mRotation.m);
			const LTMatrix mPrefabTransform = mTransform * mTranslation * mRotation;
			if (!VisitBrushes(const_cast<CWorldNode*>(pTree), bIncludePrefabs, pFn,
				pPrefab ? pPrefab : pNode, mPrefabTransform))
				return false;
		}
	}

	if (!(this->*pFn)(pNode, pPrefab, mTransform))
		return false;

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
	{
		if (!VisitBrushes(pNode->m_Children.GetNext(Pos), bIncludePrefabs, pFn, pPrefab, mTransform))
			return false;
	}
	return true;
}

bool CSectorVisBuilder::Init(TMessageFn pMessageFn, void* pUserData)
{
	CPreSectorList* pOldVisSet = m_pVisSet;
	ClearMessageFn();

	delete pOldVisSet;
	m_pVisSet = NULL;
	m_pMessageFn = pMessageFn;
	m_pMessageData = pUserData;
	CPreSectorList* pVisSet = new CPreSectorList;
	m_pVisSet = pVisSet;
	return m_pVisSet != NULL;
}



bool CSectorVisBuilder::AddSector(CWorldNode* pNode, CWorldNode* pPrefab, const LTMatrix& mTransform)
{
	if (!IsSectorBrush(pNode, "Sector"))
		return true;

	CEditBrush* pBrush = pNode->AsBrush();
	CSector* pSector = new CSector;
	if (!pSector)
	{
		Report(eSectorFatal, NULL, "Failed to allocate sector %s", pBrush->GetName());
		return false;
	}

	if (pPrefab)
		pSector->m_nSourceID = pPrefab->GetUniqueID();
	else
		pSector->m_nSourceID = pBrush->GetUniqueID();
	pSector->m_sName = pBrush->GetName();
	for (uint32 nPoly = 0; nPoly < pBrush->m_Polies.GetSize(); ++nPoly)
	{
		CEditPoly* pSource = pBrush->m_Polies.Get(nPoly);
		CConvexRegionPoly* pPoly = new CConvexRegionPoly;
		if (!pPoly)
		{
			Report(eSectorFatal, pSector, "Failed to allocate sector poly");
			delete pSector;
			return false;
		}

		const uint32 nVerts = pSource->NumVerts();
		pPoly->m_Vertices.SetSize(nVerts);

		if (pPrefab)
		{
			for (uint32 nVert = 0; nVert < nVerts; ++nVert)
			{
				pPoly->m_Vertices.Get(nVert) = mTransform * pSource->Pt(nVert);
			}
		}
		else
		{
			for (uint32 nVert = 0; nVert < nVerts; ++nVert)
			{
				uint32 nPoint = pSource->Index(nVert);
				CMoArray<CEditVert>& Points = pSource->m_pBrush->m_Points;
				LTVector& vPoint = pPoly->m_Vertices.Get(nVert);
				vPoint = Points.Get(nPoint);
			}
		}
		if (!pPoly->UpdatePlane())
		{
			LTVector vCenter = pPoly->GetCenter();
			Report(eSectorWarning, pSector,
				"Found polygon that was not usable. This could be because the polygon has no area, is concave, or is nonplanar. Poly midpoint: (%.2f %.2f %.2f). Skipping polygon.",
				vCenter.x, vCenter.y, vCenter.z);
			delete pPoly;
		}
		else
			pSector->m_Polies.Append(pPoly);
	}

	pSector->UpdateBounds();
	bool bConvex = pSector->IsConvex(0.1f);
	if (!bConvex)
	{
		pSector->Flip();
		bConvex = pSector->IsConvex(0.1f);
	}

	if (!bConvex)
	{
		Report(eSectorWarning, pSector, "Found concave sector. Sector brushes must be convex. Skipping sector.");
		delete pSector;
	}
	else if (!pSector->IsClosed(0.1f))
	{
		Report(eSectorWarning, pSector, "Found open sector. Sectors must be closed brushes. Skipping sector.");
		delete pSector;
	}
	else
	{
		pSector->m_bAxisAligned = IsAxisAligned(*pSector);
		m_pVisSet->m_Sectors.Append(pSector);
	}
	return true;
}
























































































































































































































































































































































































































































bool CSectorVisBuilder::CheckForIntersectingSectors()
{
	LTASSERT(m_pVisSet, "");
	const uint32 nSectors = m_pVisSet->GetNumSectors();
	uint32 nIntersections = 0;
	for (uint32 nFirst = 0; nFirst < nSectors; ++nFirst)
	{
		CSector* pFirst = m_pVisSet->m_Sectors[nFirst];
		for (uint32 nSecond = nFirst + 1; nSecond < nSectors; ++nSecond)
		{
			CSector* pSecond = m_pVisSet->m_Sectors.Get(nSecond);
			if (pFirst->Intersects(*pSecond, -0.1f))
			{
				CSector*& pIntersectingSector = m_pVisSet->GetSector(nFirst);
				Report(eSectorError, pIntersectingSector,
					"Sector intersects with another sector: %s", pSecond->m_sName.c_str());
				++nIntersections;
			}
		}
	}
	if (nIntersections > 0)
	{
		Report(eSectorError, NULL,
			"Found %d set(s) of intersecting sectors. Unable to proceed with visibility.", nIntersections);
		return false;
	}
	return true;
}








































































































































































bool CSectorVisBuilder::GenerateInitialVisibleSets()
{
	LTASSERT(m_pVisSet, "");
	for (uint32 nSector = 0, nSectors = m_pVisSet->GetNumSectors(); nSector < nSectors;
		++nSector, nSectors = m_pVisSet->GetNumSectors())
	{
		const CMoArray<CSector*>& Sectors = m_pVisSet->m_Sectors;
		CSector* pSector = Sectors.Get(nSector);
		pSector->AddVisibleSector(pSector);

		for (uint32 nPortal = 0; nPortal < pSector->m_Portals.GetSize(); ++nPortal)
			GeneratePortalVisibleSet(pSector->m_Portals.Get(nPortal), pSector);
	}
	return true;
}

















void CSectorVisBuilder::VerifyPortalFacing(CSectorPortal* pPortal)
{
	LTASSERT(pPortal->m_pConnects[0] != NULL, "Error: Tried to check the facing of a portal that doesn't have a connection");

	float fFarthest = 0.0f;
	CSector* pSector = pPortal->m_pConnects[0];
	for (uint32 nPoly = 0; nPoly < pSector->m_Polies.GetSize(); ++nPoly)
	{
		CConvexRegionPoly* pPoly = pSector->m_Polies.Get(nPoly);
		for (uint32 nVert = 0; nVert < pPoly->m_Vertices.GetSize(); ++nVert)
		{
			float fDist = pPortal->m_Plane.DistTo(pPoly->m_Vertices.Get(nVert));
			float fFarthestAbs = fabsf(fFarthest);
			if (fabsf(fDist) > fFarthestAbs)
				fFarthest = fDist;
		}
	}

	if (fFarthest < 0.0f)
		pPortal->Flip();
}




























































































































































































































































bool CSectorVisBuilder::IsOuterEdgePlane(const CConvexRegionPoly& Poly1,
	const CConvexRegionPoly& Poly2, const LTPlane& Plane, bool& bFlip)
{
	LTASSERT(Poly1.m_Vertices.GetSize() >= 3, "");
	LTASSERT(Poly2.m_Vertices.GetSize() >= 3, "");

	float fMin1 = Plane.DistTo(Poly1.m_Vertices.Get(0));
	float fMax1 = fMin1;
	for (uint32 nVert = 1; nVert < Poly1.m_Vertices.GetSize(); ++nVert)
	{
		const LTVector& vVert = Poly1.m_Vertices.Get(nVert);
		float fDist = vVert.z * Plane.m_Normal.z + vVert.y * Plane.m_Normal.y +
			Plane.m_Normal.x * vVert.x - Plane.m_Dist;
		if (fDist < fMin1)
			fMin1 = fDist;
		if (fDist > fMax1)
			fMax1 = fDist;
	}

	const LTVector& vFirst = Poly2.m_Vertices.Get(0);
	float fMin2 = vFirst.z * Plane.m_Normal.z + vFirst.y * Plane.m_Normal.y +
		Plane.m_Normal.x * vFirst.x - Plane.m_Dist;
	float fMax2 = fMin2;
	for (uint32 nVert = 1; nVert < Poly2.m_Vertices.GetSize(); ++nVert)
	{
		float fDist = Plane.DistTo(Poly2.m_Vertices.Get(nVert));
		if (fDist < fMin2)
			fMin2 = fDist;
		if (fDist > fMax2)
			fMax2 = fDist;
	}

	static const float k_fPlaneEpsilon = 0.1f; // named constant in retail, name not known
	if (!((fMax2 < k_fPlaneEpsilon && fMin1 > -k_fPlaneEpsilon) || (fMax1 < k_fPlaneEpsilon && fMin2 > -k_fPlaneEpsilon)))
		return false;
	if (fMax1 > k_fPlaneEpsilon || fMin2 < -k_fPlaneEpsilon)
	{
		bFlip = true;
		return true;
	}
	if (fMin1 < -k_fPlaneEpsilon || fMax2 > k_fPlaneEpsilon)
	{
		bFlip = false;
		return true;
	}
	bFlip = fMin1 >= 0.0f && fMax1 >= 0.0f;
	return true;
}

bool CSectorVisBuilder::AddOuterEdgePlane(const CConvexRegionPoly& Poly1,
	const CConvexRegionPoly& Poly2, const LTVector& vPoint, const LTVector& vEdgeStart,
	const LTVector& vEdgeEnd, std::vector<LTPlane>& Planes)
{
	LTVector vEdge = vEdgeStart - vEdgeEnd;
	vEdge.Normalize();
	// never used: an extra read of vEdge.z, which VC7.1 counts when ordering the products of the cross product below
	float fUnused = vEdge.z;

	const LTVector vZero(0.0f, 0.0f, 0.0f);
	LTVector vOffset = vEdgeStart - vPoint;
	if (vOffset == vZero)
		return false;
	vOffset.Normalize();

	LTVector vNormal(
		vEdge.y * vOffset.z - vEdge.z * vOffset.y,
		vOffset.x * vEdge.z - vEdge.x * vOffset.z,
		vEdge.x * vOffset.y - vOffset.x * vEdge.y);
	if (vNormal == vZero)
		return false;
	vNormal.Normalize();

	LTPlane Plane(vNormal, vPoint);
	bool bFlip = false;
	if (IsOuterEdgePlane(Poly1, Poly2, Plane, bFlip))
	{
		if (bFlip)
			Plane = -Plane;
		Planes.push_back(Plane);
		return true;
	}
	return false;
}

bool CSectorVisBuilder::BuildPortalFrustum(const CConvexRegionPoly& Source,
	const CConvexRegionPoly& Target, std::vector<LTPlane>& Planes)
{
	if (Source.m_Vertices.GetSize() < 3 || Target.m_Vertices.GetSize() < 3)
		return false;

	for (uint32 nSource = 0; nSource < Source.m_Vertices.GetSize(); ++nSource)
	{
		const LTVector& vPoint = Source.m_Vertices.Get(nSource);
		for (uint32 nTarget = 0; nTarget < Target.m_Vertices.GetSize(); )
		{
			const LTVector& vEdgeStart = Target.m_Vertices.Get(nTarget++);
			const LTVector& vEdgeEnd = Target.m_Vertices.Get(nTarget % Target.m_Vertices.GetSize());
			AddOuterEdgePlane(Source, Target, vPoint, vEdgeStart, vEdgeEnd, Planes);
		}
	}
	for (uint32 nTarget = 0; nTarget < Target.m_Vertices.GetSize(); ++nTarget)
	{
		const LTVector& vPoint = Target.m_Vertices.Get(nTarget);
		for (uint32 nSource = 0; nSource < Source.m_Vertices.GetSize(); ++nSource)
		{
			const LTVector& vEdgeStart = Source.m_Vertices.Get(nSource);
			const LTVector& vEdgeEnd = Source.m_Vertices.Get((nSource + 1) % Source.m_Vertices.GetSize());
			AddOuterEdgePlane(Source, Target, vPoint, vEdgeStart, vEdgeEnd, Planes);
		}
	}
	return true;
}

typedef std::vector<LTVector> TVertexList;

bool CSectorVisBuilder::ClipPortal(const CConvexRegionPoly& Poly,
	const std::vector<LTPlane>& Planes, CConvexRegionPoly& Result)
{
	if (Poly.m_Vertices.GetSize() < 3)
		return false;

	static TVertexList Scratch[2];
	Scratch[0].resize(0);
	Scratch[1].resize(0);
	uint32 nCurrent = 0;
	uint32 nNext = 1;
	for (uint32 nVert = 0; nVert < Poly.m_Vertices.GetSize(); ++nVert)
		Scratch[nCurrent].push_back(Poly.m_Vertices.Get(nVert));
	for (std::vector<LTPlane>::const_iterator iPlane = Planes.begin(); iPlane != Planes.end(); ++iPlane)
	{
		ClipPoly(*iPlane, Scratch[nCurrent], Scratch[nNext]);
		if (Scratch[nNext].size() < 3)
			return false;

		nCurrent = nNext;
		nNext = (nNext - 1) & 1;
		Scratch[nNext].resize(0);
	}
	Result.m_Vertices.SetSize(Scratch[nCurrent].size());
	for (uint32 nVert = 0; nVert < Scratch[nCurrent].size(); ++nVert)
	{
		const LTVector& vPoint = Scratch[nCurrent][nVert];
		Result.m_Vertices.Get(nVert) = vPoint;
	}
	if (!Result.UpdatePlane())
		return false;
	return true;
}

CSectorPortal* CSectorVisBuilder::CreatePortal(const CConvexRegionPoly& Subject,
	const CConvexRegionPoly& Clipper, const CSector* pOwner, const CSector* pOther)
{
	static TVertexList Scratch[2];
	if (!Clipper.m_Vertices.GetSize() || !Subject.m_Vertices.GetSize())
		return NULL;

	Scratch[0].resize(0);
	Scratch[1].resize(0);
	uint32 nCurrent = 0;
	uint32 nNext = 1;
	for (uint32 nVert = 0; nVert < Subject.m_Vertices.GetSize(); ++nVert)
		Scratch[nCurrent].push_back(Subject.m_Vertices.Get(nVert));

	for (uint32 nEdge = 0; nEdge < Clipper.m_Vertices.GetSize(); ++nEdge)
	{
		TVertexList& Next = Scratch[nNext];
		const LTVector& vEdgeStart = Clipper.m_Vertices.Get(nEdge);
		const LTVector& vEdgeEnd = Clipper.m_Vertices.Get((nEdge + 1) % Clipper.m_Vertices.GetSize());
		LTVector vEdge = vEdgeEnd - vEdgeStart;
		LTVector vNormal = Clipper.m_Plane.m_Normal.Cross(vEdge);
		vNormal.Normalize();
		LTPlane Plane(vNormal, vEdgeStart);

		for (uint32 nVert = 0; nVert < Scratch[nCurrent].size(); ++nVert)
		{
			const LTVector& vStart = Scratch[nCurrent][nVert];
			const uint32 nNextVert = (nVert + 1) % Scratch[nCurrent].size();
			const float fStart = Plane.DistTo(vStart);
			const LTVector& vEnd = Scratch[nCurrent][nNextVert];
			const float fEnd = Plane.DistTo(vEnd);
			bool bStartFront = fStart > 0.0f;
			bool bEndFront = fEnd > 0.0f;
			if (bStartFront)
			{
				if (bEndFront)
					Next.push_back(vStart);
				else
				{
					Next.push_back(vStart);
					Next.push_back(((vEnd - vStart) * fStart) / (fStart - fEnd) + vStart);
				}
			}
			else if (bEndFront)
				Next.push_back(((vEnd - vStart) * fStart) / (fStart - fEnd) + vStart);
		}

		if (Scratch[nNext].size() < 3)
			return NULL;
		nCurrent = nNext;
		nNext = (nNext - 1) & 1;
		Scratch[nNext].resize(0);
	}

	CSectorPortal* pPortal = new CSectorPortal;
	if (!pPortal)
		return NULL;
	pPortal->m_Vertices.SetSize(Scratch[nCurrent].size());
	for (uint32 nVert = 0; nVert < Scratch[nCurrent].size(); ++nVert)
	{
		const LTVector& vPoint = Scratch[nCurrent][nVert];
		pPortal->m_Vertices.Get(nVert) = vPoint;
	}

	if (!pPortal->UpdatePlane())
	{
		Report(eSectorWarning, pOwner, "Generated invalid portal to sector %s", pOther->m_sName.c_str());
		delete pPortal;
		return NULL;
	}
	return pPortal;
}

bool CSectorVisBuilder::GeneratePortals()
{
	static const float k_fMaxPortalGap = 0.3f; // named constant in retail, name not known
	for (uint32 nFirst = 0; nFirst < m_pVisSet->GetNumSectors(); ++nFirst)
	{
		const CMoArray<CSector*>& Sectors = m_pVisSet->m_Sectors;
		CSector* pFirst = Sectors.Get(nFirst);
		for (uint32 nSecond = nFirst + 1; nSecond < m_pVisSet->GetNumSectors(); ++nSecond)
		{
			CSector* pSecond = m_pVisSet->GetSector(nSecond);
			if (!pFirst->BoundsOverlap(*pSecond, 0.1f))
				continue;

			for (uint32 nFirstPoly = 0; nFirstPoly < pFirst->m_Polies.GetSize(); ++nFirstPoly)
			{
				const CConvexRegionPoly* pFirstPoly = pFirst->m_Polies.Get(nFirstPoly);
				for (uint32 nSecondPoly = 0; nSecondPoly < pSecond->m_Polies.GetSize(); ++nSecondPoly)
				{
					const CConvexRegionPoly* pSecondPoly = pSecond->m_Polies.Get(nSecondPoly);
					LTVector vDifference = pSecondPoly->m_Plane.m_Normal - -pFirstPoly->m_Plane.m_Normal;
					if (!(vDifference.MagSqr() <= 0.0001f))
						continue;
					if (!(fabsf(pSecondPoly->m_Plane.Dist() + pFirstPoly->m_Plane.Dist()) <= k_fMaxPortalGap))
						continue;

					CSectorPortal* pPortal = CreatePortal(*pSecondPoly, *pFirstPoly, pFirst, pSecond);
					if (pPortal)
					{
						pPortal->m_pConnects[0] = pFirst;
						pPortal->m_pConnects[1] = pSecond;
						pFirst->m_Portals.Append(pPortal);
						pSecond->m_Portals.Append(pPortal);
						VerifyPortalFacing(pPortal);
						CMoArray<CSectorPortal*>& Portals = m_pVisSet->m_Portals;
						Portals.Insert(Portals.GetSize(), pPortal);
					}
				}
			}
		}
	}
	return true;
}

struct SPortalTraversal
{
	std::vector<LTPlane> m_Planes;
	const CSector* m_pSector;
	const CSectorPortal* m_pPortal;
};

CSectorTreeNode* CSectorVisBuilder::BuildSectorTree(const CMoArray<CSector*>& Sectors)
{
	if (!Sectors.GetSize())
		return NULL;

	CSectorTreeNode* pTree = new CSectorTreeNode;
	if (!pTree)
	{
		Report(eSectorFatal, NULL, "Unable to allocate memory for sector tree");
		return NULL;
	}

	CMoArray<CConvexRegion*> SplitInput;
	SplitInput.SetSize(Sectors.GetSize());
	for (uint32 nSector = 0; nSector < Sectors.GetSize(); ++nSector)
	{
		CConvexRegion*& pRegion = SplitInput.Get(nSector);
		pRegion = Sectors.Get(nSector);
	}

	CMoArray<uint32> Crossing, Left, Right;
	if (!SplitSectors(SplitInput, pTree->m_nAxis, pTree->m_fSplit, Crossing, Left, Right))
	{
		delete pTree;
		return NULL;
	}

	pTree->m_Sectors.SetSize(Crossing.GetSize());
	for (uint32 nSector = 0; nSector < Crossing.GetSize(); ++nSector)
	{
		uint32 nIndex = Crossing.Get(nSector);
		CSector*& pSector = pTree->m_Sectors.Get(nSector);
		pSector = Sectors.Get(nIndex);
	}

	if (Left.GetSize() > 0)
	{
		CMoArray<CSector*> Children;
		Children.SetSize(Left.GetSize());
		for (uint32 nSector = 0; nSector < Left.GetSize(); ++nSector)
		{
			CSector*& pSource = Sectors.Get(Left.Get(nSector));
			Children.Get(nSector) = pSource;
		}

		CSectorTreeNode* pChild = BuildSectorTree(Children);
		if (!pChild)
		{
			delete pTree;
			return NULL;
		}
		pTree->SetChild(0, pChild);
	}

	if (Right.GetSize() > 0)
	{
		CMoArray<CSector*> Children;
		Children.SetSize(Right.GetSize());
		for (uint32 nSector = 0; nSector < Right.GetSize(); ++nSector)
		{
			CSector*& pSource = Sectors.Get(Right.Get(nSector));
			Children.Get(nSector) = pSource;
		}

		CSectorTreeNode* pChild = BuildSectorTree(Children);
		if (!pChild)
		{
			delete pTree;
			return NULL;
		}
		pTree->SetChild(1, pChild);
	}

	return pTree;
}
bool CSectorVisBuilder::GeneratePortalVisibleSet(const CSectorPortal* pPortal, CSector* pSector)
{
	static std::vector<SPortalTraversal> Stack;
	Stack.resize(0);
	LTVector vNormal = pPortal->m_Plane.m_Normal;
	if (pPortal->m_pConnects[0] == pSector)
		vNormal = -vNormal;

	SPortalTraversal Next;
	Next.m_pSector = pPortal->GetOtherSector(pSector);
	Next.m_pPortal = pPortal;
	Stack.push_back(Next);

	std::vector<LTPlane> Planes;
	Planes.reserve(2 * pPortal->m_Vertices.GetSize());
	CConvexRegionPoly Clipped;
	while (Stack.size())
	{
		SPortalTraversal Current = Stack.back();
		Stack.pop_back();
		const CSector* pCurrent = Current.m_pSector;
		pSector->AddVisibleSector(pCurrent);
		const CSector* pPrevious = Current.m_pPortal->GetOtherSector(pCurrent);
		for (uint32 nPortal = 0; nPortal < pCurrent->m_Portals.GetSize(); ++nPortal)
		{
			const CSectorPortal* pNextPortal = pCurrent->m_Portals.Get(nPortal);
			const CSector* pNextSector = pNextPortal->GetOtherSector(pCurrent);
			if (pNextSector == pPrevious ||
				pNextPortal->IsCoplanar(*Next.m_pPortal, 0.1f))
				continue;

			LTVector vNextNormal = pNextPortal->m_Plane.m_Normal;
			if (pNextPortal->m_pConnects[0] == pCurrent)
				vNextNormal = -vNextNormal;

			if (!(vNextNormal.Dot(vNormal) < 0.001f) && ClipPortal(*pNextPortal, Current.m_Planes, Clipped))
			{
				Planes.resize(0);
				if (BuildPortalFrustum(*pPortal, Clipped, Planes))
				{
					Next.m_Planes = Planes;
					Next.m_pPortal = pNextPortal;
					Next.m_pSector = pNextSector;
					Stack.push_back(Next);
				}
			}
		}
	}
	return true;
}

bool CSectorVisBuilder::AddExtrusionSector(CWorldNode* pNode, CWorldNode* pPrefab, const LTMatrix& mTransform)
{
	bool bSemiExtrude = false;
	if (IsSectorBrush(pNode, "SemiExtrudeSector"))
		bSemiExtrude = true;
	else if (!IsSectorBrush(pNode, "ExtrudeSector"))
		return true;

	CEditBrush* pBrush = pNode->AsBrush();
	if (pBrush->m_Polies.GetSize() != 1)
	{
		Report(eSectorWarning, NULL,
			"Invalid brush %s used for extrude sector. Extrusion sectors must have exactly one polygon in the brush. Ignoring sector.",
			pBrush->GetName());
		return true;
	}

	CConvexRegionPoly Aperture;
	CEditPoly* pAperture = pBrush->m_Polies.Get(0);
	if (pPrefab)
	{
		for (uint32 nVert = 0; nVert < pAperture->NumVerts(); ++nVert)
		{
			const LTVector vVertex = mTransform * pAperture->Pt(nVert);
			Aperture.m_Vertices.Append(vVertex);
		}
	}
	else
	{
		for (uint32 nVert = 0; nVert < pAperture->NumVerts(); ++nVert)
			Aperture.m_Vertices.Append(pAperture->Pt(nVert));
	}
	if (!Aperture.UpdatePlane())
	{
		Report(eSectorWarning, NULL, "Invalid polygon used for extrude sector %s. Ignoring extrude sector.", pBrush->GetName());
		return true;
	}

	for (uint32 nSector = 0; nSector < m_pVisSet->GetNumSectors(); ++nSector)
	{
		if (m_pVisSet->m_Sectors[nSector]->Intersects(Aperture.m_Vertices.GetArray(),
			Aperture.m_Vertices.GetSize(), Aperture.m_Plane.m_Normal, -0.1f))
		{
			Report(eSectorWarning, m_pVisSet->m_Sectors[nSector],
				"Found sector that intersects extrusion sector %s. Unable to extrude, ignoring extrude sector.", pBrush->GetName());
			return true;
		}
	}

	const LTVector& vDirection = Aperture.m_Plane.m_Normal;

	std::vector<LTPlane> Sides;
	Sides.reserve(Aperture.m_Vertices.GetSize());
	for (uint32 nVert = 0; nVert < Aperture.m_Vertices.GetSize(); ++nVert)
	{
		const LTVector& vStart = Aperture.m_Vertices.Get(nVert);
		const LTVector& vEnd = Aperture.m_Vertices.Get((nVert + 1) % Aperture.m_Vertices.GetSize());
		LTVector vEdge = vStart - vEnd;
		vEdge.Normalize();
		LTVector vNormal = vEdge.Cross(vDirection);
		vNormal.Normalize();
		const LTPlane& Side = LTPlane(vNormal, vStart - vNormal * -0.1f);
		Sides.push_back(Side);
	}

	static const float k_fMaxDist = 1000000.0f; // named constant in retail, name not known
	static const float k_fMinFacing = 0.01f; // named constant in retail, name not known
	float fPositive = k_fMaxDist;
	float fNegative = -k_fMaxDist;
	LTPlane PositivePlane;
	const LTVector* vBottom = NULL;
	LTPlane NegativePlane;
	for (uint32 nSector = 0; nSector < m_pVisSet->GetNumSectors(); ++nSector)
	{
		const CSector* pSector = m_pVisSet->GetSector(nSector);
		for (uint32 nPoly = 0; nPoly < pSector->m_Polies.GetSize(); ++nPoly)
		{
			const CConvexRegionPoly* pPoly = pSector->m_Polies.Get(nPoly);
			static CConvexRegionPoly Clipped;
			if (!ClipPortal(*pPoly, Sides, Clipped))
				continue;

			for (uint32 nVert = 0; nVert < Clipped.m_Vertices.GetSize(); ++nVert)
			{
				float fDist = Clipped.m_Vertices.Get(nVert).Dot(vDirection) - Aperture.m_Plane.m_Dist;
				if (fDist >= 0.0f)
				{
					if (fDist < fPositive && vDirection.Dot(pPoly->m_Plane.m_Normal) >= k_fMinFacing)
					{
						PositivePlane = pPoly->m_Plane;
						fPositive = fDist;
					}
				}
				else if (fDist > fNegative && vDirection.Dot(pPoly->m_Plane.m_Normal) <= -k_fMinFacing)
				{
					NegativePlane = pPoly->m_Plane;
					fNegative = fDist;
				}
			}
		}
	}

	if (bSemiExtrude)
	{
		fNegative = 0.0f;
		LTVector vNormal = pAperture->Normal();
		if (pPrefab)
		{
			LTVector vTransformed;
			MatVMul_3x3(&vTransformed, &mTransform, &vNormal);
			vNormal = vTransformed;
		}
		vNormal.Normalize();
		NegativePlane.Init(vNormal, Aperture.m_Vertices.Get(0));
	}

	if (fPositive >= k_fMaxDist || fNegative <= -k_fMaxDist)
	{
		Report(eSectorWarning, NULL,
			"Extrusion sector %s failed to hit a sector on one or more sides. Ignoring extrusion sector.", pBrush->GetName());
		return true;
	}

	CConvexRegionPoly* pTop = new CConvexRegionPoly;
	CConvexRegionPoly* pBottom = new CConvexRegionPoly;
	if (!pTop || !pBottom)
	{
		delete pTop;
		delete pBottom;
		Report(eSectorFatal, NULL, "Unable to allocate memory for the cap polygons.");
		return false;
	}

	const float fTopDot = PositivePlane.m_Normal.Dot(vDirection);
	const float fBottomDot = NegativePlane.m_Normal.Dot(vDirection);
	for (uint32 nVert = 0; nVert < Aperture.m_Vertices.GetSize(); ++nVert)
	{
		const LTVector& vTop = Aperture.m_Vertices.Get(Aperture.m_Vertices.GetSize() - 1 - nVert);
		vBottom = &Aperture.m_Vertices.Get(nVert);
		pTop->m_Vertices.Append(vTop + (vDirection * (PositivePlane.m_Dist - PositivePlane.m_Normal.Dot(vTop))) / fTopDot);
		pBottom->m_Vertices.Append(*vBottom + (vDirection * (NegativePlane.m_Dist - NegativePlane.m_Normal.Dot(*vBottom))) / fBottomDot);
	}
	if (!pTop->UpdatePlane() || !pBottom->UpdatePlane())
	{
		Report(eSectorWarning, NULL, "Generated invalid caps for extrusion sector %s. Ignoring extrude sector", pBrush->GetName());
		delete pTop;
		delete pBottom;
		return true;
	}

	CSector* pSector = new CSector;
	if (!pSector)
	{
		delete pTop;
		delete pBottom;
		Report(eSectorFatal, NULL, "Unable to allocate memory for the extrusion sector.");
		return false;
	}
	CConvexRegion* pRegion = pSector;
	pRegion->m_sName = pBrush->GetName();
	pRegion->m_nSourceID = pPrefab ? pPrefab->GetUniqueID() : pBrush->GetUniqueID();
	pRegion->m_Polies.Append(pTop);
	pRegion->m_Polies.Append(pBottom);

	for (uint32 nVert = 0; nVert < Aperture.m_Vertices.GetSize(); ++nVert)
	{
		CConvexRegionPoly* pEdge = new CConvexRegionPoly;
		if (!pEdge)
		{
			delete pSector;
			Report(eSectorFatal, NULL, "Unable to allocate memory for the extrusion sector edge cap.");
			return false;
		}
		const LTVector& vStart = Aperture.m_Vertices.Get(nVert);
		const LTVector& vEnd = Aperture.m_Vertices.Get((nVert + 1) % Aperture.m_Vertices.GetSize());
		pEdge->m_Vertices.Append(vStart + (vDirection * (PositivePlane.m_Dist - PositivePlane.m_Normal.Dot(vStart))) / fTopDot);
		pEdge->m_Vertices.Append(vEnd + (vDirection * (PositivePlane.m_Dist - PositivePlane.m_Normal.Dot(vEnd))) / fTopDot);
		pEdge->m_Vertices.Append(vEnd + (vDirection * (NegativePlane.m_Dist - NegativePlane.m_Normal.Dot(vEnd))) / fBottomDot);
		pEdge->m_Vertices.Append(vStart + (vDirection * (NegativePlane.m_Dist - NegativePlane.m_Normal.Dot(vStart))) / fBottomDot);

		if (!pEdge->UpdatePlane())
		{
			Report(eSectorWarning, pSector, "Generated invalid edge cap polygon. Ignoring polygon.");
			delete pEdge;
		}
		else
			pSector->m_Polies.Append(pEdge);
	}

	pSector->UpdateBounds();
	pSector->m_bAxisAligned = IsAxisAligned(*pSector);
	m_pVisSet->m_Sectors.Append(pSector);
	return true;
}

























































































































inline void CSectorVisBuilder::Term()
{
	ClearMessageFn();

	delete m_pVisSet;
	m_pVisSet = NULL;
}

CPreSectorList* CSectorVisBuilder::Build(CWorldNode* pRoot, bool bGenerateVisibleSets,
	bool bIncludePrefabs, TMessageFn pMessageFn, void* pUserData)
{
	if (!Init(pMessageFn, pUserData))
	{
		Report(eSectorFatal, NULL, "Unable to initialize internal workspace for building visibility.");
		Term();
		return NULL;
	}

	LTMatrix mTransform;
	mTransform.Identity();
	if (!VisitBrushes(pRoot, bIncludePrefabs, &CSectorVisBuilder::AddSector, NULL, mTransform))
	{
		Report(eSectorError, NULL, "Failed to build initial sector list");
		Term();
		return NULL;
	}
	if (!VisitBrushes(pRoot, bIncludePrefabs, &CSectorVisBuilder::AddExtrusionSector, NULL, mTransform))
	{
		Report(eSectorError, NULL, "Failed to build extrude sector list");
		Term();
		return NULL;
	}

	if (m_pVisSet->GetNumSectors())
	{
		m_pVisSet->m_pTree = BuildSectorTree(m_pVisSet->m_Sectors);
		if (!m_pVisSet->m_pTree)
		{
			Report(eSectorFatal, NULL, "Unable to build sector tree for world");
			Term();
			return NULL;
		}
		uint32 nNext = 0;
		CollectSectors(m_pVisSet->m_pTree, m_pVisSet->m_Sectors, nNext);
		if (nNext != m_pVisSet->GetNumSectors())
		{
			Report(eSectorFatal, NULL, "Internal error caused the sector reordering to lose sectors");
			Term();
			return NULL;
		}
	}
	if (!CheckForIntersectingSectors())
	{
		Term();
		return NULL;
	}
	if (!GeneratePortals())
	{
		Report(eSectorError, NULL, "Failed to generate portals");
		Term();
		return NULL;
	}
	if (bGenerateVisibleSets && !GenerateInitialVisibleSets())
	{
		Report(eSectorError, NULL, "Failed to generate initial visible sets");
		Term();
		return NULL;
	}

	ClearMessageFn();

	m_pVisSet->SetSaveIndices();
	CPreSectorList* pResult = m_pVisSet;
	m_pVisSet = NULL;
	return pResult;
}


CSectorVisBuilder::CSectorVisBuilder() :
	m_pMessageFn(NULL),
	m_pMessageData(NULL),
	m_pVisSet(NULL)
{
}
