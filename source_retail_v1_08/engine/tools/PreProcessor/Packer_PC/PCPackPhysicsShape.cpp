#include <stdlib.h>
#include "bdefs.h"
#include "PCPackPhysicsShape.h"
#include "PreWorld.h"
#include "FindWorldModel.h"
#include "Processing.h"
#include "PhysicsShapeTypes.h"
#include "PhysicsHavok.h"
#include "iltoutconverter.h"
#include <set>

class CPackerTask
{
public:
	CPackerTask(const char* pszName, bool bSetTask = true);
	~CPackerTask();
private:
	std::string m_sName;
	uint32 m_nStartTime;
};

void CalcPhysicsBoxDimensions(const LTVector& vHalfExtents, float fInflation,
                              LTVector& vCoreHalfExtents, float& fBoxInflation);

static bool PackMOPP(ILTOutConverter& OutFile, const CPreWorld& World, bool bCalculateMass,
                     float fMass, float fDensity, bool bWriteTransformShape);
enum EPackedShape
{
	ePackedNone,
	ePackedMopp,
	ePackedBox,
	ePackedSphere,
	ePackedHull,
	ePackedTransformed,
	ePackedList,
	ePackedCapsule
};

// The FEAR surface flags differ from the Jupiter flags in de_world.h.
const uint32 kSolidPhysicsSurface = 0x10;
const uint32 kMaxPhysicsPolyVertices = 30;

int (__cdecl *g_pInitializeHavok)() = hkBaseSystemInit;
int (__cdecl *g_pShutdownHavok)() = hkBaseSystemQuit;

static void ValidateMassAndDensity(const char* pszWorld, float& fMass, float& fDensity)
{
	static const float k_fMinMass = 0.1f; // named constant in retail, name not known
	static const float k_fMinDensity = 0.01f; // named constant in retail, name not known
	if (fMass < k_fMinMass)
	{
		ReportError("Found object %s with invalid mass of %.2f. Setting mass to %.2f", pszWorld, fMass, k_fMinMass);
		fMass = k_fMinMass;
	}
	if (fDensity < k_fMinDensity)
	{
		ReportError("Found object %s with invalid density of %.2f. Setting density to %.2f", pszWorld, fDensity, k_fMinDensity);
		fDensity = k_fMinDensity;
	}
}

static void WriteMassProperties(ILTOutConverter& OutFile, const hkVector4& vCenter,
                                const hkVector4* pInertia)
{
	OutFile << vCenter.x;
	OutFile << vCenter.y;
	OutFile << vCenter.z;
	for (uint32 column = 0; column < 3; ++column)
	{
		for (uint32 row = 0; row < 3; ++row)
			OutFile << (&pInertia[row].x)[column];
	}
}

static float GetPhysicsVertexTolerance() { return 0.01f; }

struct SPhysicsVertex
{
	SPhysicsVertex(const LTVector& vPosition, uint32 nIndex)
		: m_vPosition(vPosition), m_nIndex(nIndex)
	{}

	SPhysicsVertex(const SPhysicsVertex& rhs)
		: m_nIndex(0)
	{
		const uint32 nIndex = rhs.m_nIndex;
		new (&m_vPosition) LTVector(rhs.m_vPosition);
		m_nIndex = nIndex;
	}
	bool operator<(const SPhysicsVertex& rhs) const
	{
		static const float fEpsilon = GetPhysicsVertexTolerance();
		if (rhs.m_vPosition.x - fEpsilon > m_vPosition.x)
			return true;
		else if (fEpsilon + rhs.m_vPosition.x < m_vPosition.x)
			return false;
		if (rhs.m_vPosition.y - fEpsilon > m_vPosition.y)
			return true;
		else if (fEpsilon + rhs.m_vPosition.y < m_vPosition.y)
			return false;
		if (rhs.m_vPosition.z - fEpsilon > m_vPosition.z)
			return true;
		else if (fEpsilon + rhs.m_vPosition.z < m_vPosition.z)
			return false;
		return false;
	}

	LTVector m_vPosition;
	uint32 m_nIndex;
};

static bool PackBox(const CPreWorld& World, ILTOutConverter& OutFile,
                    float fMass, float fDensity, bool bWriteTransformShape)
{
	ValidateMassAndDensity(World.m_WorldName, fMass, fDensity);
	LTVector vMin(0.0f, 0.0f, 0.0f);
	LTVector vMax(0.0f, 0.0f, 0.0f);
	bool bFirstPoint = true;
	GPOS pos = World.m_Polies.GetHeadPosition();
	while (pos)
	{
		const CPrePoly* pPoly = World.m_Polies.GetNext(pos);
		if (pPoly->GetSurfaceFlags() & kSolidPhysicsSurface)
		{
			for (uint32 i = 0; i < pPoly->NumVerts(); ++i)
			{
				const LTVector& vPoint = const_cast<CPrePoly*>(pPoly)->Pt(i);
				if (bFirstPoint)
				{
					vMax = vPoint;
					vMin = vMax;
					bFirstPoint = false;
				}
				else
				{
					vMin.Min(vPoint);
					vMax.Max(vPoint);
				}
			}
		}
	}

	const LTVector vCenter = (vMax + vMin) * 0.5f;
	const LTVector vHalfExtents = (vMax - vMin) * 0.5f;
	LTVector vCoreHalfExtents;
	float fInflation;
	CalcPhysicsBoxDimensions(vHalfExtents, 3.0f, vCoreHalfExtents, fInflation);
	LTRigidTransform tShape;
	tShape.m_vPos = vCenter - World.m_WorldTranslation;
	tShape.m_rRot.Init();
	if (bWriteTransformShape)
		OutFile << uint32(ePackedTransformed);
	OutFile << tShape;
	OutFile << uint32(ePackedBox);
	OutFile << fMass;
	OutFile << fDensity;
	OutFile << fInflation;
	OutFile << vCoreHalfExtents;
	return true;
}

static bool PackSphere(const CPreWorld& World, ILTOutConverter& OutFile,
                       float fMass, float fDensity, bool bWriteTransformShape)
{
	ValidateMassAndDensity(World.m_WorldName, fMass, fDensity);
	std::vector<LTVector> vertices;
	vertices.reserve(World.m_Points.GetSize());
	GPOS pos = World.m_Polies.GetHeadPosition();
	while (pos)
	{
		CPrePoly* pPoly = World.m_Polies.GetNext(pos);
		if (pPoly->GetSurfaceFlags() & kSolidPhysicsSurface)
		{
			for (uint32 i = 0; i < pPoly->NumVerts(); ++i)
				vertices.push_back(pPoly->Pt(i));
		}
	}

	LTRotation rIdentity(0.0f, 0.0f, 0.0f, 1.0f);
	LTRigidTransform tShape;
	tShape.m_vPos.Init();
	tShape.m_rRot = rIdentity;
	float fRadius = 0.0f;
	if (!vertices.empty())
	{
		hkStridedVertices points;
		points.m_numVertices = vertices.size();
		points.m_striding = sizeof(LTVector);
		points.m_vertices = &vertices[0].x;
		hkSphere sphere = hkGeometryUtility::createMinBoundingSphere(points, 0.00001f);
		vertices.clear();
		fRadius = sphere.getRadius();
		tShape.m_vPos.x = sphere.getPosition().x - World.m_WorldTranslation.x;
		tShape.m_vPos.y = sphere.getPosition().y - World.m_WorldTranslation.y;
		tShape.m_rRot.Init();
		tShape.m_vPos.z = sphere.getPosition().z - World.m_WorldTranslation.z;
	}

	if (bWriteTransformShape)
		OutFile << uint32(ePackedTransformed);
	OutFile << tShape;
	OutFile << uint32(ePackedSphere);
	OutFile << fMass;
	OutFile << fDensity;
	OutFile << fRadius;
	return true;
}

static void CollectPhysicsVertices(std::vector<uint32>& indices, std::vector<LTVector>& vertices,
                                   const CPreWorld& World, bool bTriangulate)
{
	indices.clear();
	vertices.clear();
	typedef std::set<SPhysicsVertex> TVertexIndex;
	TVertexIndex vertexIndex;
	if (bTriangulate)
		indices.reserve(1024);

	GPOS pos = World.m_Polies.GetHeadPosition();
	while (pos)
	{
		CPrePoly* pPoly = World.m_Polies.GetNext(pos);
		if (pPoly->GetSurfaceFlags() & kSolidPhysicsSurface)
		{
			const uint16 nVertices = pPoly->NumVerts();
			if (nVertices >= 3 && nVertices <= kMaxPhysicsPolyVertices)
			{
				uint32 polygonIndices[kMaxPhysicsPolyVertices];
				for (uint32 i = 0; i < pPoly->NumVerts(); ++i)
				{
					LTVector vPosition = pPoly->Pt(i);
					if (!(World.m_WorldInfoFlags & WMDEF_PHYSICSBSP))
					{
						vPosition -= World.m_WorldTranslation;
					}
					std::pair<TVertexIndex::iterator, bool> result;
					result = vertexIndex.insert(SPhysicsVertex(vPosition, vertices.size()));
					const bool bInserted = result.second;
					polygonIndices[i] = result.first->m_nIndex;
					if (bInserted)
						vertices.push_back(result.first->m_vPosition * 0.01f);
				}

				if (bTriangulate)
				{
					for (uint32 i = 0; i < pPoly->NumVerts() - 2; ++i)
					{
						indices.push_back(polygonIndices[0]);
						indices.push_back(polygonIndices[i + 1]);
						indices.push_back(polygonIndices[i + 2]);
					}
				}
			}
		}
	}
}

static bool PackConvexHull(ILTOutConverter& OutFile, const CPreWorld& World,
                           float fMass, float fDensity, bool bWriteTransformShape)
{
	ValidateMassAndDensity(World.m_WorldName, fMass, fDensity);
	std::vector<LTVector> vertices;
	std::vector<uint32> indices;
	CollectPhysicsVertices(indices, vertices, World, false);
	const uint32 nVertices = vertices.size();
	if (vertices.empty())
	{
		ReportWarning("Unable to find any geometry to create convex hull shape for world model %s",
		              World.m_WorldName);
		OutFile << uint32(ePackedNone);
		return true;
	}

	hkStridedVertices points;
	points.m_numVertices = nVertices;
	points.m_striding = sizeof(LTVector);
	points.m_vertices = &vertices[0].x;
	hkArray<hkVector4> planes;
	hkGeometry geometry;
	hkGeometryUtility::createConvexGeometry(points, geometry, planes);

	LTRigidTransform tShape;
	tShape.m_vPos.Init();
	tShape.m_rRot.Init();
	if (bWriteTransformShape)
		OutFile << uint32(ePackedTransformed);
	OutFile << tShape;
	OutFile << uint32(ePackedHull);
	OutFile << fMass;
	OutFile << fDensity;
	hkMassProperties properties;
	hkInertiaTensorComputer::computeVertexHullVolumeMassProperties(
		&vertices[0].x, sizeof(LTVector), nVertices, fMass, properties);
	WriteMassProperties(OutFile, properties.m_centerOfMass, &properties.m_inertiaTensor.getColumn(0));
	OutFile << (properties.m_volume * 1000000.0f);
	OutFile << 3.0f;
	OutFile << uint32(geometry.m_vertices.getSize());
	OutFile << uint32(planes.getSize());
	for (uint32 i = 0; i < static_cast<uint32>(geometry.m_vertices.getSize()); ++i)
	{
		const hkVector4& vertex = geometry.m_vertices[i];
		OutFile << vertex.x;
		OutFile << vertex.y;
		OutFile << vertex.z;
	}
	uint32 i = 0;
	if (i < static_cast<uint32>(planes.getSize()))
	{
		do
		{
			const hkVector4& plane = planes[i];
			OutFile << plane.x;
			OutFile << plane.y;
			OutFile << plane.z;
			OutFile << plane.w;
			++i;
		} while (i < static_cast<uint32>(planes.getSize()));
	}
	return true;
}

static bool PackShapeList(ILTOutConverter& OutFile, const LTRigidTransform& tWorldOffset,
                          const CPreWorld& World, const SPhysicsShapeList& ShapeList,
                          bool bWriteTransformShape)
{
#line 628 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\PreProcessor\\Packer_PC\\PCPackPhysicsShape.cpp"
	LTASSERT((ShapeList.m_ShapeList.size() == 1) || bWriteTransformShape,
	         "Error: Not properly writing out the transform list as recursive shapes");

	for (std::vector<SPrePhysicsShape>::const_iterator it = ShapeList.m_ShapeList.begin();
	     it != ShapeList.m_ShapeList.end(); ++it)
	{
		const SPrePhysicsShape& Shape = *it;
		const LTRigidTransform tShape = tWorldOffset * Shape.m_tTransform;

		float fMass = Shape.m_fMass;
		float fDensity = Shape.m_fDensity;

		ValidateMassAndDensity(World.m_WorldName, fMass, fDensity);

		switch (Shape.m_eShape)
		{
		case eExplicitSphere:
			{
				if (bWriteTransformShape)
				{
					OutFile << uint32(ePackedTransformed);
				}

				OutFile << tShape;
				OutFile << uint32(ePackedSphere);

				OutFile << fMass;
				OutFile << fDensity;

				OutFile << Shape.m_vDimensions.x;
			}
			break;

		case eExplicitOBB:
			{
				if (bWriteTransformShape)
				{
					OutFile << uint32(ePackedTransformed);
				}

				OutFile << tShape;

				LTVector vCoreHalfExtents;
				float fInflation;
				CalcPhysicsBoxDimensions(Shape.m_vDimensions, 3.0f, vCoreHalfExtents, fInflation);

				OutFile << uint32(ePackedBox);
				OutFile << fMass;
				OutFile << fDensity;

				OutFile << fInflation;
				OutFile << vCoreHalfExtents;
			}
			break;

		case eExplicitCapsule:
			{
				if (!bWriteTransformShape)
				{
					OutFile << LTRigidTransform::GetIdentity();
				}

				OutFile << uint32(ePackedCapsule);
				OutFile << fMass;
				OutFile << fDensity;
				OutFile << Shape.m_vDimensions.x;

				const LTVector vAxis = tShape.m_rRot.Up() * Shape.m_vDimensions.y * 0.5f;
				const LTVector vEnd = tShape.m_vPos + vAxis;
				const LTVector vStart = tShape.m_vPos - vAxis;

				OutFile << vEnd;
				OutFile << vStart;
			}
			break;


		default:
			LTERROR("Error: Unexpected shape type found when packing physics");
			return false;
		}
	}
	return true;
}
static inline void WriteTransform(ILTOutConverter& OutFile, const LTRigidTransform& tTransform) { OutFile << tTransform; }
static bool SaveWorldModelPhysicsShape(const CPreWorld* pWorld, ILTOutConverter& OutFile);

bool SavePhysicsShapes(const CPreMainWorld* pWorld, ILTOutConverter& OutFile)
{
	g_pInitializeHavok();
	bool bSuccess = true;
	CPackerTask task("Creating Physics Shapes");
	OutFile << pWorld->m_WorldModels.GetSize();
	uint32 i = 0;
	if (i < pWorld->m_WorldModels.GetSize())
	{
		do
		{
			CPreWorld* const* ppModel = &pWorld->m_WorldModels.Get(i);
			const bool bPacked = SaveWorldModelPhysicsShape(*ppModel, OutFile);
			if (!bPacked)
				bSuccess = false;
			SetProgressBar(static_cast<float>(i) /
			               static_cast<float>(pWorld->m_WorldModels.GetSize() - 1));
			++i;
		} while (i < pWorld->m_WorldModels.GetSize());
	}
	g_pShutdownHavok();
	return bSuccess;
}

static bool SaveWorldModelPhysicsShape(const CPreWorld* pWorld, ILTOutConverter& OutFile)
{
	if (!pWorld)
		return false;
	const SPhysicsShapeList& ShapeList = pWorld->m_PhysicsShapeList;
	uint32 nNumShapes = 0;
	if (ShapeList.m_eShape != ePhysicsShapeNone)
		nNumShapes = 1;
	nNumShapes += ShapeList.m_ShapeList.size();
	if (!nNumShapes)
	{
		WriteTransform(OutFile, LTRigidTransform::GetIdentity());

		OutFile << uint32(ePackedNone);
		return true;
	}

	bool bWriteTransformShape = false;
	LTASSERT(nNumShapes > 0, "Error: invalid number of shapes being packed for physics");
	if (nNumShapes > 1)
	{
		WriteTransform(OutFile, LTRigidTransform::GetIdentity());

		OutFile << uint32(ePackedList);
		OutFile << nNumShapes;
		bWriteTransformShape = true;
	}

	switch (ShapeList.m_eShape)
	{
	case ePhysicsShapeMesh:
		{

			if (PackMOPP(OutFile, *pWorld, !(pWorld->m_WorldInfoFlags & WMDEF_PHYSICSBSP), ShapeList.m_fMass,
			             ShapeList.m_fDensity, bWriteTransformShape))
				break;
			return false;
		}
	case ePhysicsShapeHull:
		{
			if (!PackConvexHull(OutFile, *pWorld, ShapeList.m_fMass,
			                   ShapeList.m_fDensity, bWriteTransformShape))
				return false;
			break;
		}
	case ePhysicsShapeSphere:
		{
			if (!PackSphere(*pWorld, OutFile, ShapeList.m_fMass,
			                ShapeList.m_fDensity, bWriteTransformShape))
				return false;
			break;
		}
	case ePhysicsShapeOBB:
		{
			if (!PackBox(*pWorld, OutFile, ShapeList.m_fMass,
			             ShapeList.m_fDensity, bWriteTransformShape))
				return false;
			break;
		}
	}

	if (!ShapeList.m_ShapeList.empty())
	{
		LTRigidTransform tWorldOffset;
		tWorldOffset.m_vPos.Init();
		tWorldOffset.m_rRot.Init();
		if (!(pWorld->m_WorldInfoFlags & WMDEF_PHYSICSBSP))
			tWorldOffset.m_vPos = -pWorld->m_WorldTranslation;
		if (!PackShapeList(OutFile, tWorldOffset, *pWorld, ShapeList, bWriteTransformShape))
			return false;
	}
	return true;
}

static bool PackMOPP(ILTOutConverter& OutFile, const CPreWorld& World, bool bCalculateMass,
                     float fMass, float fDensity, bool bWriteTransformShape)
{
	const char* pszWorldName = World.m_WorldName;
	ValidateMassAndDensity(pszWorldName, fMass, fDensity);
	std::vector<LTVector> VertList;
	std::vector<uint32> IndexList;
	std::vector<uint16> shortIndices;
	CollectPhysicsVertices(IndexList, VertList, World, true);
	const uint32 nVertices = VertList.size();
	uint32 nIndices;
	if (!nVertices || !(nIndices = IndexList.size()))
	{
		ReportWarning("Unable to find any geometry to create MOPP shape for world model %s",
		              pszWorldName);
		OutFile << uint32(ePackedNone);
		return true;
	}

	hkMeshShape* pShape = new hkMeshShape(12);
	if (!pShape)
		return false;
	const bool bShortIndices = nVertices < 0x10000;
	if (bShortIndices)
	{
		shortIndices.reserve(nIndices);
		for (uint32 nCurrIndex = 0; nCurrIndex < IndexList.size(); ++nCurrIndex)
		{
#line 267
			LTASSERT(IndexList[nCurrIndex] < VertList.size(), "Error: Found invalid index in the MOPP information");
			shortIndices.push_back(static_cast<uint16>(IndexList[nCurrIndex]));
		}
	}
	pShape->m_radius = 0.03f;
	hkMeshShape::Subpart part;
	part.m_vertexBase = &VertList[0].x;
	part.m_vertexStriding = sizeof(LTVector);
	part.m_numVertices = nVertices;
	if (bShortIndices)
	{
		part.m_indexBase = &shortIndices[0];
		part.m_indexStriding = sizeof(uint16) * 3;
		part.m_numTriangles = shortIndices.size() / 3;
		part.m_stridingType = hkMeshShape::INDICES_INT16;
	}
	else
	{
		part.m_indexBase = &IndexList[0];
		part.m_indexStriding = sizeof(uint32) * 3;
		part.m_numTriangles = nIndices / 3;
		part.m_stridingType = hkMeshShape::INDICES_INT32;
	}
	pShape->addSubpart(part);
	hkMoppCompilerInput input;
	hkMoppCode* pCode = hkMoppUtility::buildCode(pShape, input);
	if (!pCode)
	{
		pShape->removeReference();
		return false;
	}

	LTRigidTransform tShape;
	tShape.m_vPos.Init();
	tShape.m_rRot.Init();
	if (bWriteTransformShape)
		OutFile << uint32(ePackedTransformed);
	OutFile << tShape;
	OutFile << uint32(ePackedMopp);
	OutFile << fMass;
	OutFile << fDensity;
	hkMassProperties properties;
	if (bCalculateMass)
		hkInertiaTensorComputer::computeVertexHullVolumeMassProperties(
			&VertList[0].x, sizeof(LTVector), nVertices, fMass, properties);
	WriteMassProperties(OutFile, properties.m_centerOfMass, &properties.m_inertiaTensor.getColumn(0));
	const float fVolume = properties.m_volume * 1000000.0f;
	OutFile << fVolume;
	OutFile << 1.0f;
	OutFile << nVertices;
	OutFile << nIndices;
	for (std::vector<LTVector>::const_iterator it = VertList.begin(); it != VertList.end(); ++it)
	{
		OutFile << it->x;
		OutFile << it->y;
		OutFile << it->z;
	}
	if (bShortIndices)
	{
		for (std::vector<uint16>::const_iterator it = shortIndices.begin(); it != shortIndices.end(); ++it)
			OutFile << *it;
	}
	else
	{
		for (std::vector<uint32>::const_iterator it = IndexList.begin(); it != IndexList.end(); ++it)
			OutFile << *it;
	}

	{
		CHavokAbstractIO writer(&OutFile);
		hkOArchive archive(&writer, false);
		hkMoppCodeStreamer::writeMoppCode(*pCode, archive);
	}
	pCode->removeReference();
	pShape->removeReference();
	ReportMessage("Generated MOPP with %d vertices and %d trianges", nVertices, nIndices / 3);
	return true;
}
