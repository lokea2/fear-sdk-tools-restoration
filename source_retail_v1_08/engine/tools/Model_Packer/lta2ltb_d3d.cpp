// lta2ltb_d3d.cpp : convert lta to ltb, d3d version.

#include "model.h"
#include "ltaModel.h"
#include "Processing.h"
#include "NvTriStrip.h"
#include "stringtable.h"
#include "resourceextensions.h"
#include "streamsim_fear.h"
#include "iltoutconverter.h"
#include "modelallocations.h"
#include "modelphysics.h"
#include "VertexFormatMgr.h"
#include "memblockallocator.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

bool CheckFileWriteable(const char* pszFilename);
#include "ltoutnullconverter.h"
#include "ltoutendianconverter.h"

ILTOutConverter* CreateOutConverter(const char* pszPlatform, ILTOutStream* pStream)
{
	if (LTStrICmp(pszPlatform, "PC") == 0)
		return new LTOutNullConverter(*pStream);

	if (LTStrICmp(pszPlatform, "Xenon") == 0)
		return new LTOutEndianConverter(*pStream);

	return NULL;
}

class CPackerTask
{
public:
	CPackerTask(const char* pszName, bool bSetTask = true);
	~CPackerTask();
private:
	std::string m_sName;
	uint32 m_nStartTime;
};

bool CAnimationKey::operator==(const CAnimationKey& Other) const
{
	if ((m_nConstantDataSize != Other.m_nConstantDataSize) || (m_nFrameDataSize != Other.m_nFrameDataSize) ||
		(m_NodeKeys.GetSize() != Other.m_NodeKeys.GetSize()))
		return false;

	for (uint32 i = 0; i < m_NodeKeys.GetSize(); ++i)
	{
		if ((m_NodeKeys[i].m_nPosition != Other.m_NodeKeys[i].m_nPosition) ||
			(m_NodeKeys[i].m_nRotation != Other.m_NodeKeys[i].m_nRotation))
			return false;
	}
	return true;
}

// UniqueKeys owns the records. AnimationKeys holds one reference per animation.
static bool GatherPackedAnimationKeys(Model* pModel, uint32 nCompressionType,
	CMoArray<CAnimationKey*>& UniqueKeys, CMoArray<CAnimationKey*>& AnimationKeys,
	uint32& nDataSize)
{
	CPackerTask Task("Gathering Animation Data", true);

	nDataSize = 0;
	UniqueKeys.Term();
	AnimationKeys.Term();

	CAnimationKey* pNewKey = new CAnimationKey;
	if (!pNewKey)
		return false;

	for (uint32 nCurrAnim = 0; nCurrAnim < pModel->NumAnims(); ++nCurrAnim)
	{
		ModelAnim* pAnim = pModel->GetAnim(nCurrAnim);
		pAnim->BuildPackedAnimationKey(*pNewKey, nCompressionType);

		CAnimationKey* pKey = pNewKey;
		for (uint32 nCurrKey = 0; nCurrKey < UniqueKeys.GetSize(); ++nCurrKey)
		{
			if (*pNewKey == *UniqueKeys[nCurrKey])
				pKey = UniqueKeys[nCurrKey];
		}

		if (pKey == pNewKey)
		{
			pNewKey->m_nIndex = UniqueKeys.GetSize();
			UniqueKeys.Append(pNewKey);

			pNewKey = new CAnimationKey;
			if (!pNewKey)
				return false;
		}

		AnimationKeys.Append(pKey);
		nDataSize += pKey->m_nConstantDataSize + pKey->m_nFrameDataSize * pAnim->NumKeyFrames();
	}

	delete pNewKey;
	return true;
}

static ILTOutConverter* OpenExternalMeshFile(const char* pszFilename, const char* pszPlatform)
{
	char szFilename[MAX_PATH];
	LTStrCpy(szFilename, pszFilename, LTARRAYSIZE(szFilename));
	CResExtUtil::SetFileExtension(szFilename, LTARRAYSIZE(szFilename), "Mesh00p");

	if (!CheckFileWriteable(szFilename))
	{
		ReportError("Unable to open file %s for writing", szFilename);
		return NULL;
	}

	ILTOutStream* pStream = OpenOutFile(szFilename);
	if (!pStream)
	{
		ReportError("Unable to open destination file for writing '%s'. Failed packing.", szFilename);
		return NULL;
	}

	ILTOutConverter* pConverter = CreateOutConverter(pszPlatform, pStream);
	if (!pConverter)
	{
		ReportError("Unable to create conversion stream for file '%s'. Failed packing.", pszFilename);
		pStream->Release();
		return NULL;
	}
	return pConverter;
}

bool ModelCastsShadow(Model* pModel)
{
	for (uint32 nPiece = 0; nPiece < pModel->NumPieces(); ++nPiece)
	{
		ModelPiece* pPiece = pModel->GetPiece(nPiece);
		if (pPiece->NumLODs() > 0)
		{
			for (uint32 nLOD = 0; nLOD < pPiece->NumLODs(); ++nLOD)
			{
				if (pPiece->GetLOD(nLOD)->m_bCastShadow)
					return true;
			}
		}
	}

	return false;
}

struct SShadowCorner
{
	SShadowCorner(const LTVector& vPosition, uint32 nWeights, uint32 nBones) :
		m_vPosition(vPosition), m_nWeights(nWeights), m_nBones(nBones) {}

	LTVector m_vPosition;
	uint32 m_nWeights;
	uint32 m_nBones;
};

struct SPackedShadowTriangle
{
	SPackedShadowTriangle(const SShadowCorner& A, const SShadowCorner& B, const SShadowCorner& C);

	LTVector m_aPositions[3];
	uint32 m_aWeights[3];
	uint32 m_aBones[4];
};

SPackedShadowTriangle::SPackedShadowTriangle(const SShadowCorner& A, const SShadowCorner& B,
	const SShadowCorner& C)
{
	m_aPositions[0] = A.m_vPosition;
	m_aPositions[1] = B.m_vPosition;
	m_aPositions[2] = C.m_vPosition;
	m_aWeights[0] = A.m_nWeights;
	m_aWeights[1] = B.m_nWeights;
	m_aWeights[2] = C.m_nWeights;
	m_aBones[0] = A.m_nBones;
	m_aBones[1] = B.m_nBones;
	m_aBones[2] = C.m_nBones;
}

typedef std::vector<SShadowCorner> ShadowCornerList;

ShadowCornerList::const_iterator FindShadowCorner(ShadowCornerList::const_iterator iCorner,
	ShadowCornerList::const_iterator iEnd, const SShadowCorner& Corner)
{
	for (; iCorner != iEnd; ++iCorner)
	{
		if (iCorner->m_nWeights == Corner.m_nWeights && iCorner->m_nBones == Corner.m_nBones)
		{
			const LTVector vDelta = iCorner->m_vPosition - Corner.m_vPosition;
			if (vDelta.y * vDelta.y + vDelta.z * vDelta.z + vDelta.x * vDelta.x <= 0.001f * 0.001f)
				break;
		}
	}

	return iCorner;
}

struct SRigidShadowVertex
{
	SRigidShadowVertex(const LTVector& vPosition, const LTVector& vNormal, uint32 nBones)
	{
		m_vPosition = vPosition;
		m_vNormal = vNormal;
		m_aBones[0] = nBones;
	}

	LTVector m_vPosition;
	LTVector m_vNormal;
	uint32 m_aBones[2];
};

void WriteRigidShadowTriangle(std::vector<uint8>& Vertices, bool bManifold,
	const SShadowCorner& A, const SShadowCorner& B, const SShadowCorner& C)
{
	const uint32 nOffset = Vertices.size();
	Vertices.resize(nOffset + (bManifold ? 3 : 6) * sizeof(SRigidShadowVertex), 0);

	LTVector vNormal;
	if (!A.m_vPosition.NearlyEquals(B.m_vPosition, 0.01f) && !A.m_vPosition.NearlyEquals(C.m_vPosition, 0.01f) &&
		!B.m_vPosition.NearlyEquals(C.m_vPosition, 0.01f))
	{
		const LTVector vEdge1 = (B.m_vPosition - A.m_vPosition).GetUnit();
		const LTVector vEdge2 = (C.m_vPosition - A.m_vPosition).GetUnit();
		vNormal = vEdge2.Cross(vEdge1).GetUnit();
	}
	else
		vNormal.Init(0.0f, 0.0f, 0.0f);

	SRigidShadowVertex* pVertex = reinterpret_cast<SRigidShadowVertex*>(&Vertices[nOffset]);
	*pVertex = SRigidShadowVertex(A.m_vPosition, vNormal, A.m_nBones);
	++pVertex;
	*pVertex = SRigidShadowVertex(B.m_vPosition, vNormal, B.m_nBones);
	++pVertex;
	*pVertex = SRigidShadowVertex(C.m_vPosition, vNormal, C.m_nBones);
	++pVertex;

	if (!bManifold)
	{
		*pVertex = SRigidShadowVertex(A.m_vPosition, -vNormal, A.m_nBones);
		++pVertex;
		*pVertex = SRigidShadowVertex(B.m_vPosition, -vNormal, B.m_nBones);
		++pVertex;
		*pVertex = SRigidShadowVertex(C.m_vPosition, -vNormal, C.m_nBones);
		++pVertex;
	}
}

void WriteSkinnedShadowTriangle(std::vector<uint8>& Vertices, bool bManifold,
	const SShadowCorner& A, const SShadowCorner& B, const SShadowCorner& C)
{
	const uint32 nOffset = Vertices.size();
	Vertices.resize(nOffset + (bManifold ? 3 : 6) * sizeof(SPackedShadowTriangle), 0);

	SPackedShadowTriangle* pVertex = reinterpret_cast<SPackedShadowTriangle*>(&Vertices[nOffset]);
	*pVertex = SPackedShadowTriangle(A, B, C);
	++pVertex;
	*pVertex = SPackedShadowTriangle(B, C, A);
	++pVertex;
	*pVertex = SPackedShadowTriangle(C, A, B);
	++pVertex;

	if (!bManifold)
	{
		*pVertex = SPackedShadowTriangle(A, C, B);
		++pVertex;
		*pVertex = SPackedShadowTriangle(B, A, C);
		++pVertex;
		*pVertex = SPackedShadowTriangle(C, B, A);
		++pVertex;
	}
}

namespace
{
	typedef std::map<uint32, float> BoneWeightMap;
	typedef std::set<uint32> BoneSet;

	int32 g_nMaxVertexWeights = 3;

	struct SPackerVertex
	{
		void SetVertex(const ModelVert& Vert, const LTVector2& UV0, const LTVector2& UV1);
		BoneWeightMap::iterator FindSmallestWeight()
		{
			BoneWeightMap::iterator iSmallest = m_Weights.begin();
			BoneWeightMap::iterator iWeight = iSmallest;
			for (++iWeight; iWeight != m_Weights.end(); ++iWeight)
			{
				if (iWeight->second < iSmallest->second)
					iSmallest = iWeight;
			}
			return iSmallest;
		}
		void RemoveSmallestWeight();
		void NormalizeWeights();
		bool operator==(const SPackerVertex& Other) const;

		LTVector m_vPosition;
		LTVector m_vNormal;
		LTVector2 m_vUV0;
		LTVector2 m_vUV1;
		LTVector m_vTangent;
		LTVector m_vBinormal;
		LTVector4 m_vColor;
		BoneWeightMap m_Weights;
	};

	struct SPackedVertex
	{
		LTVector m_vPosition;
		LTVector m_vNormal;
		LTVector2 m_vUV0;
		LTVector m_vTangent;
		LTVector m_vBinormal;
		uint32 m_nWeights;
		uint32 m_nBones;
	};

	struct SModelSubPiece
	{
		SModelSubPiece();

		uint32 m_nMaterial;
		const SVertexDeclElement* m_pVertexDecl;
		std::vector<uint32> m_aIndices;
		uint32 m_nBones;
		uint8 m_aBones[24];
	};

	typedef std::vector<SModelSubPiece> SubPieceList;

	struct SModelPieceLOD
	{
		bool m_bTranslucent;
		bool m_bCastShadow;
		std::vector<uint32> m_aSubPieces;
	};

	struct SModelPiece
	{
		std::vector<SModelPieceLOD> m_aLODs;
		std::string m_sName;
	};

	typedef std::vector<SPackerVertex> PackerVertexList;
	typedef std::vector<SPackedVertex> PackedVertexList;
	typedef std::vector<SModelPiece> PieceList;

	void SPackerVertex::SetVertex(const ModelVert& Vert, const LTVector2& UV0, const LTVector2& UV1)
	{
		m_vPosition = Vert.m_Vec;
		m_vNormal = Vert.m_Normal;
		m_vUV0 = UV0;
		m_vUV1 = UV1;
		m_Weights.clear();
		for (uint32 nWeight = 0; nWeight < Vert.m_nWeights; ++nWeight)
		{
			const NewVertexWeight& Weight = Vert.m_Weights[nWeight];
			m_Weights[Weight.m_iNode] = Weight.m_Vec[3];
		}
	}

	bool SPackerVertex::operator==(const SPackerVertex& Other) const
	{
		const float fTolerance = 0.001f;
		if (!m_vPosition.NearlyEquals(Other.m_vPosition, fTolerance) ||
			!m_vNormal.NearlyEquals(Other.m_vNormal, fTolerance) ||
			!m_vUV0.NearlyEquals(Other.m_vUV0, fTolerance) ||
			!m_vUV1.NearlyEquals(Other.m_vUV1, fTolerance) ||
			!m_vTangent.NearlyEquals(Other.m_vTangent, fTolerance) ||
			!m_vBinormal.NearlyEquals(Other.m_vBinormal, fTolerance) ||
			!m_vColor.NearlyEquals(Other.m_vColor, fTolerance) ||
			m_Weights.size() != Other.m_Weights.size())
			return false;

		for (BoneWeightMap::const_iterator iWeight = m_Weights.begin(); iWeight != m_Weights.end(); ++iWeight)
		{
			BoneWeightMap::const_iterator iOther = Other.m_Weights.find(iWeight->first);
			if (iOther == Other.m_Weights.end() || std::fabs(iOther->second - iWeight->second) > fTolerance)
				return false;
		}

		return true;
	}

	void SPackerVertex::RemoveSmallestWeight()
	{
		BoneWeightMap::iterator iSmallest = m_Weights.begin();
		BoneWeightMap::iterator iWeight = iSmallest;
		for (++iWeight; iWeight != m_Weights.end(); ++iWeight)
		{
			if (iWeight->second < iSmallest->second)
				iSmallest = iWeight;
		}
		m_Weights.erase(iSmallest);
	}

	void SPackerVertex::NormalizeWeights()
	{
		float fTotal = 0.0f;
		for (BoneWeightMap::iterator iWeight = m_Weights.begin(); iWeight != m_Weights.end(); ++iWeight)
			fTotal += iWeight->second;
		for (BoneWeightMap::iterator iWeight = m_Weights.begin(); iWeight != m_Weights.end(); ++iWeight)
			iWeight->second *= 1.0f / fTotal;
	}

	SModelSubPiece::SModelSubPiece()
	{
	}
}

const SVertexDeclElement g_ModelVertexDecl[] =
{
	{ 0,    0,    2,  0, 0,  0 },	// FLOAT3   POSITION
	{ 0,    12,   2,  0, 3,  0 },	// FLOAT3   NORMAL
	{ 0,    24,   1,  0, 5,  0 },	// FLOAT2   TEXCOORD0
	{ 0,    32,   2,  0, 6,  0 },	// FLOAT3   TANGENT
	{ 0,    44,   2,  0, 7,  0 },	// FLOAT3   BINORMAL
	{ 0,    56,   4,  0, 1,  0 },	// D3DCOLOR BLENDWEIGHT
	{ 0,    60,   4,  0, 2,  0 },	// D3DCOLOR BLENDINDICES
	{ 0xFF, 0,    17, 0, 0,  0 }	// END
};

const SVertexDeclElement g_RigidShadowVertexDecl[] =
{
	{ 0,    0,    2,  0, 0,  0 },	// FLOAT3   POSITION
	{ 0,    12,   2,  0, 3,  0 },	// FLOAT3   NORMAL
	{ 0,    24,   4,  0, 2,  0 },	// D3DCOLOR BLENDINDICES0
	{ 0,    28,   4,  0, 2,  1 },	// D3DCOLOR BLENDINDICES1
	{ 0xFF, 0,    17, 0, 0,  0 }	// END
};

const SVertexDeclElement g_SkinnedShadowVertexDecl[] =
{
	{ 0,    0,    2,  0, 0,  0 },	// FLOAT3   POSITION0
	{ 0,    12,   2,  0, 0,  1 },	// FLOAT3   POSITION1
	{ 0,    24,   2,  0, 0,  2 },	// FLOAT3   POSITION2
	{ 0,    36,   4,  0, 1,  0 },	// D3DCOLOR BLENDWEIGHT0
	{ 0,    40,   4,  0, 1,  1 },	// D3DCOLOR BLENDWEIGHT1
	{ 0,    44,   4,  0, 1,  2 },	// D3DCOLOR BLENDWEIGHT2
	{ 0,    48,   4,  0, 2,  0 },	// D3DCOLOR BLENDINDICES0
	{ 0,    52,   4,  0, 2,  1 },	// D3DCOLOR BLENDINDICES1
	{ 0,    56,   4,  0, 2,  2 },	// D3DCOLOR BLENDINDICES2
	{ 0,    60,   4,  0, 2,  3 },	// D3DCOLOR BLENDINDICES3
	{ 0xFF, 0,    17, 0, 0,  0 }	// END
};

class CModelMesh
{
public:
	CModelMesh();
	~CModelMesh();
	uint32 GetNumSubPieces() const;

	PackedVertexList m_aVertices;
	SubPieceList m_aSubPieces;
	PieceList m_aPieces;
};

class CModelMeshPacker
{
public:
	CModelMeshPacker();
	~CModelMeshPacker();

	void PackModel(Model& SrcModel, uint32 nCacheSize, CModelMesh& Mesh);
	void ReadModel(Model& SrcModel);
	void LimitBoneWeights(int32 nMaxWeights, float fMinWeight);
	void MergeDuplicateVertices();
	void GenerateTangents();
	void SplitByBoneCount();
	void ReplaceVertexIndex(uint32 nOldIndex, uint32 nNewIndex);
	void ReorderVertices();
	void ReorderTriangles(uint32 nCacheSize);
	PackedVertexList GetVertices() const;
	SubPieceList GetSubPieces() const;
	PieceList GetPieces() const;
	void GetMesh(CModelMesh& Mesh) const;

private:
	PackerVertexList m_aVertices;
	SubPieceList m_aSubPieces;
	PieceList m_aPieces;
};

// Keep this declaration in step with the packer entry point in Model_Packer.cpp.
class C_LTB_D3D_File
{
public:
	C_LTB_D3D_File();
	~C_LTB_D3D_File();
	bool ExportD3DFile(const char* pszRelFile, const char* pszOutFile, const char* pszPlatform, ILTOutConverter* pOutFile, Model* pModel, uint32 nCacheSize, int32 eAnimCompression, bool bSplitMeshes, bool bReportNonManifold, bool bEmbedChildModels);

private:
	bool BuildModelStringTable(Model* pModel, TModelStringTable& Table);
	bool WritePieceInfo(ILTOutConverter& File, Model* pModel, const CModelMesh& sMesh, const TModelStringTable& StringTable);
	bool SaveMeshes(ILTOutConverter& File, const char* pszRelFile, const char* pszOutFile, const char* pszPlatform,
		Model* pModel, const CModelMesh& Mesh, bool bSplitMeshes, bool bReportNonManifold);
};

CModelMesh::CModelMesh()
{
}

CModelMesh::~CModelMesh()
{
}

uint32 CModelMesh::GetNumSubPieces() const
{
	uint32 nSubPieces = 0;
	PieceList::const_iterator iPiece = m_aPieces.begin();
	const PieceList::const_iterator iPieceEnd = m_aPieces.end();
	for (; iPiece != iPieceEnd; ++iPiece)
	{
		std::vector<SModelPieceLOD>::const_iterator iLOD = iPiece->m_aLODs.begin();
		const std::vector<SModelPieceLOD>::const_iterator iLODEnd = iPiece->m_aLODs.end();
		for (; iLOD != iLODEnd; ++iLOD)
			nSubPieces += iLOD->m_aSubPieces.size();
	}
	return nSubPieces;
}

static uint32 GetNumMaterials(const SubPieceList& SubPieces)
{
	uint32 nMaterials = 0;
	for (SubPieceList::const_iterator iPiece = SubPieces.begin(); iPiece != SubPieces.end(); ++iPiece)
		nMaterials = LTMAX(nMaterials, iPiece->m_nMaterial + 1);
	return nMaterials;
}

static uint32 GetIndexDataSize(const SubPieceList& SubPieces)
{
	uint32 nIndices = 0;
	const SubPieceList::const_iterator iEnd = SubPieces.end();
	for (SubPieceList::const_iterator iPiece = SubPieces.begin();
		iPiece != iEnd; ++iPiece)
	{
		const std::vector<uint32>& Indices = iPiece->m_aIndices;
		nIndices += Indices.size();
	}
	return nIndices * sizeof(uint16);
}

static void CollectVertexDecls(const SubPieceList& SubPieces, std::vector<const SVertexDeclElement*>& VertexDecls)
{
	for (SubPieceList::const_iterator iPiece = SubPieces.begin(); iPiece != SubPieces.end(); ++iPiece)
	{
		const SVertexDeclElement* pVertexDecl = iPiece->m_pVertexDecl;
		if (std::find(VertexDecls.begin(), VertexDecls.end(), pVertexDecl) == VertexDecls.end())
			VertexDecls.push_back(pVertexDecl);
	}
}

#line 833
static bool WriteGenericMesh(ILTOutConverter& file, const void* pVertexData, uint32 nVertexDataSize, const SubPieceList& SubPieces)
{
	const uint32 nMaterials = GetNumMaterials(SubPieces);
	file << (uint32)SubPieces.size();
	file << nMaterials;
	const uint32 nIndexDataSize = GetIndexDataSize(SubPieces);
	file << nVertexDataSize;
	file << nIndexDataSize;

	LTASSERT((nVertexDataSize % 4) == 0, "Error: Invalid vertex size. May need to rewrite endian swapping on vertex stream");
	const uint32 nNumDwords = nVertexDataSize / 4;
	for (uint32 nDword = 0; nDword < nNumDwords; ++nDword)
		file << ((const uint32*)pVertexData)[nDword];

	for (SubPieceList::const_iterator iSubPiece = SubPieces.begin(); iSubPiece != SubPieces.end(); ++iSubPiece)
	{
		for (std::vector<uint32>::const_iterator iIndex = iSubPiece->m_aIndices.begin(); iIndex != iSubPiece->m_aIndices.end(); ++iIndex)
			file << (uint16)*iIndex;
	}

	std::vector<const SVertexDeclElement*> VertexDecls;
	CollectVertexDecls(SubPieces, VertexDecls);
	file << (uint32)VertexDecls.size();
	for (uint32 nDecl = 0; nDecl < VertexDecls.size(); ++nDecl)
	{
		uint32 nNumElements = CVertexFormatMgr::GetNumVertexElements(VertexDecls[nDecl]);
		file << (uint32)(nNumElements * sizeof(SVertexDeclElement));
		nNumElements = CVertexFormatMgr::GetNumVertexElements(VertexDecls[nDecl]);
		for (uint32 nElement = 0; nElement < nNumElements; ++nElement)
		{
			const SVertexDeclElement& Element = VertexDecls[nDecl][nElement];
			file << Element.m_nStream;
			file << Element.m_nOffset;
			file << Element.m_nType;
			file << Element.m_nMethod;
			file << Element.m_nUsage;
			file << Element.m_nUsageIndex;
		}
	}

	file << (uint32)SubPieces.size();
	uint32 nIndexStart = 0;
	for (SubPieceList::const_iterator iSubPiece = SubPieces.begin(); iSubPiece != SubPieces.end(); ++iSubPiece)
	{
		uint32 nMinIndex = 0;
		uint32 nNumVerts = 0;
		if (!iSubPiece->m_aIndices.empty())
		{
			std::vector<uint32>::const_iterator iIndex = iSubPiece->m_aIndices.begin();
			uint32 nMin = *iIndex;
			uint32 nMax = nMin;
			for (++iIndex; iIndex != iSubPiece->m_aIndices.end(); ++iIndex)
			{
				nMin = LTMIN(nMin, *iIndex);
				nMax = LTMAX(nMax, *iIndex);
			}
			nMinIndex = nMin;
			nNumVerts = nMax - nMin + 1;
		}

		uint32 nDecl = 0;
		while (nDecl < VertexDecls.size() && VertexDecls[nDecl] != iSubPiece->m_pVertexDecl)
			++nDecl;

		file << nMinIndex;
		file << nNumVerts;
		file << CVertexFormatMgr::GetMinVertexStride(iSubPiece->m_pVertexDecl);
		file << nIndexStart;
		file << (uint32)0;
		file << (uint32)(iSubPiece->m_aIndices.size() / 3);
		file << iSubPiece->m_nMaterial;
		file << iSubPiece->m_nBones;
		file << nDecl;
		for (uint32 nBone = 0; nBone < iSubPiece->m_nBones; ++nBone)
			file << iSubPiece->m_aBones[nBone];

		nIndexStart += iSubPiece->m_aIndices.size();
	}

	return true;
}
#line 474

static inline uint32 CountShadowWeights(uint32 nWeights)
{
	uint32 nCount = 0;
	for (uint32 nMask = 0xff; nMask; nMask <<= 8)
	{
		if (nWeights & nMask)
			++nCount;
	}
	return nCount;
}

uint32 GetShadowVertexFormat(const SModelSubPiece& SubPiece, const CModelMesh& Mesh)
{
	bool bRigid = true;
	uint32 nMaxWeights = 0;
	for (uint32 i = 0; i < SubPiece.m_aIndices.size(); i += 3)
	{
		const SPackedVertex& A = Mesh.m_aVertices[SubPiece.m_aIndices[i]];
		const SPackedVertex& B = Mesh.m_aVertices[SubPiece.m_aIndices[i + 1]];
		const SPackedVertex& C = Mesh.m_aVertices[SubPiece.m_aIndices[i + 2]];
		nMaxWeights = LTMAX(nMaxWeights, CountShadowWeights(A.m_nWeights));
		nMaxWeights = LTMAX(nMaxWeights, CountShadowWeights(B.m_nWeights));
		nMaxWeights = LTMAX(nMaxWeights, CountShadowWeights(C.m_nWeights));
		if (bRigid && (nMaxWeights != 1 || A.m_nBones != B.m_nBones ||
			B.m_nBones != C.m_nBones || CountShadowWeights(A.m_nWeights) != 1))
			bRigid = false;
	}

	if (nMaxWeights == 1 && bRigid)
		return 0;
	return nMaxWeights + 1;
}

struct SShadowEdge
{
	LTVector m_vStart;
	LTVector m_vEnd;
};

typedef std::vector<SShadowEdge> ShadowEdgeList;

typedef void (*TShadowTriangleWriter)(std::vector<uint8>& Vertices, bool bManifold,
	const SShadowCorner& A, const SShadowCorner& B, const SShadowCorner& C);

struct SShadowVertexFormat
{
	const SVertexDeclElement* m_pVertexDecl;
	uint32 m_nMaterial;
	TShadowTriangleWriter m_pfnWriteTriangle;
};

SShadowVertexFormat g_aShadowVertexFormats[] =
{
	{ g_RigidShadowVertexDecl, 1, WriteRigidShadowTriangle },
	{ g_SkinnedShadowVertexDecl, 0, WriteSkinnedShadowTriangle },
	{ g_SkinnedShadowVertexDecl, 0, WriteSkinnedShadowTriangle },
	{ g_SkinnedShadowVertexDecl, 0, WriteSkinnedShadowTriangle },
	{ g_SkinnedShadowVertexDecl, 0, WriteSkinnedShadowTriangle }
};

struct SEdge
{
	SEdge(uint32 nStart, uint32 nEnd) : m_nStart(nStart), m_nEnd(nEnd) {}
	bool operator<(const SEdge& Other) const
	{
		return (m_nStart < Other.m_nStart) || (!(Other.m_nStart < m_nStart) && (m_nEnd < Other.m_nEnd));
	}

	uint32 m_nStart;
	uint32 m_nEnd;
};

typedef std::map<SEdge, uint32> EdgeMap;

#line 519
static void CreateShadowMesh(const SModelSubPiece& SrcSubPiece, const CModelMesh& Mesh, SModelSubPiece& ShadowSubPiece,
	std::vector<uint8>& ShadowVertices, ShadowEdgeList& NonManifoldEdges)
{
	const uint32 nFormat = GetShadowVertexFormat(SrcSubPiece, Mesh);
	const SShadowVertexFormat& Format = g_aShadowVertexFormats[nFormat];
	const uint32 nVertexStride = CVertexFormatMgr::GetMinVertexStride(Format.m_pVertexDecl);
	const uint32 nRemainder = ShadowVertices.size() % nVertexStride;
	ShadowVertices.resize(ShadowVertices.size() + (nRemainder ? nVertexStride - nRemainder : 0), 0);
	const uint32 nBaseVertex = ShadowVertices.size() / nVertexStride;

	ShadowSubPiece.m_nBones = SrcSubPiece.m_nBones;
	memcpy(ShadowSubPiece.m_aBones, SrcSubPiece.m_aBones, sizeof(ShadowSubPiece.m_aBones));
	ShadowSubPiece.m_nMaterial = Format.m_nMaterial;
	ShadowSubPiece.m_pVertexDecl = Format.m_pVertexDecl;

	ShadowCornerList aCorners;
	aCorners.reserve(Mesh.m_aVertices.size());
	std::vector<uint32> aVertexMap;
	aVertexMap.reserve(Mesh.m_aVertices.size());
	for (PackedVertexList::const_iterator iVertex = Mesh.m_aVertices.begin(); iVertex != Mesh.m_aVertices.end(); ++iVertex)
	{
		SShadowCorner Corner(iVertex->m_vPosition, iVertex->m_nWeights, iVertex->m_nBones);
		ShadowCornerList::const_iterator iCorner;
		iCorner = FindShadowCorner(aCorners.begin(), aCorners.end(), Corner);
		uint32 nCorner;
		if (iCorner == aCorners.end())
		{
			nCorner = aCorners.size();
			aCorners.push_back(Corner);
		}
		else
		{
			nCorner = iCorner - aCorners.begin();
		}
		aVertexMap.push_back(nCorner);
	}

	std::vector<uint32> aIndices;
	aIndices.reserve(SrcSubPiece.m_aIndices.size());
	uint32 nTri;
	for (nTri = 0; nTri < SrcSubPiece.m_aIndices.size(); ++nTri)
		aIndices.push_back(aVertexMap[SrcSubPiece.m_aIndices[nTri]]);

	EdgeMap aEdgeMap;
	for (nTri = 0; nTri < SrcSubPiece.m_aIndices.size(); nTri += 3)
	{
		aEdgeMap[SEdge(aIndices[nTri], aIndices[nTri + 1])] = nTri;
		aEdgeMap[SEdge(aIndices[nTri + 1], aIndices[nTri + 2])] = nTri + 1;
		aEdgeMap[SEdge(aIndices[nTri + 2], aIndices[nTri])] = nTri + 2;
	}

	bool bManifold = true;
	std::vector<uint32> aNonManifoldEdges;
	for (nTri = 0; nTri != aIndices.size(); nTri += 3)
	{
		for (uint32 nCorner = 0; nCorner < 3; ++nCorner)
		{
			const uint32 nEnd = aIndices[nTri + (nCorner + 1) % 3];
			const uint32 nStart = aIndices[nTri + nCorner];
			EdgeMap::iterator iReverse = aEdgeMap.find(SEdge(nEnd, nStart));
			EdgeMap::iterator iForward = aEdgeMap.find(SEdge(nStart, nEnd));
			if ((iReverse == aEdgeMap.end()) || (iForward == aEdgeMap.end()) || (iForward->second != nTri + nCorner))
			{
				bManifold = false;
				SShadowEdge Edge;
				Edge.m_vStart = aCorners[nEnd].m_vPosition;
				Edge.m_vEnd = aCorners[nStart].m_vPosition;
				NonManifoldEdges.push_back(Edge);
				aNonManifoldEdges.push_back(nTri + nCorner);
			}
		}
	}

	const uint32 nCopies = bManifold ? 1 : 2;
	ShadowVertices.reserve(ShadowVertices.size() + aIndices.size() * nCopies * nVertexStride * 3);
	for (std::vector<uint32>::const_iterator iIndex = aIndices.begin(); iIndex != aIndices.end(); iIndex += 3)
		Format.m_pfnWriteTriangle(ShadowVertices, bManifold, aCorners[iIndex[0]], aCorners[iIndex[1]], aCorners[iIndex[2]]);

	ShadowSubPiece.m_aIndices.reserve(ShadowSubPiece.m_aIndices.size() + aIndices.size() * 8);
	std::vector<uint32>::const_iterator iNonManifold = aNonManifoldEdges.begin();
	for (nTri = 0; nTri != aIndices.size(); nTri += 3)
	{
		const uint32 nTriBase = nBaseVertex + nTri * nCopies;
		ShadowSubPiece.m_aIndices.push_back(nTriBase);
		ShadowSubPiece.m_aIndices.push_back(nTriBase + 1);
		ShadowSubPiece.m_aIndices.push_back(nTriBase + 2);
		if (!bManifold)
		{
			ShadowSubPiece.m_aIndices.push_back(nTriBase + 3);
			ShadowSubPiece.m_aIndices.push_back(nTriBase + 5);
			ShadowSubPiece.m_aIndices.push_back(nTriBase + 4);
		}

		for (uint32 nCorner = 0; nCorner < 3; ++nCorner)
		{
			const uint32 nNext = (nCorner + 1) % 3;
			if ((iNonManifold != aNonManifoldEdges.end()) && (*iNonManifold == nTri + nCorner))
			{
				++iNonManifold;
				LTASSERT(!bManifold, "Manifold mesh encountered with mismatched edge!");
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nCorner);
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nCorner + 3);
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nNext + 3);
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nNext + 3);
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nNext);
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nCorner);
			}
			else
			{
				EdgeMap::const_iterator iNeighbor =
					aEdgeMap.find(SEdge(aIndices[nTri + nNext], aIndices[nTri + nCorner]));
				LTASSERT(iNeighbor != aEdgeMap.end(), "Mismatched non-manifold edge processing encountered");
				const uint32 nNeighborCorner = iNeighbor->second % 3;
				const uint32 nNeighborBase = nBaseVertex + (iNeighbor->second - nNeighborCorner) * nCopies;
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nCorner);
				ShadowSubPiece.m_aIndices.push_back(nNeighborBase + nNeighborCorner);
				ShadowSubPiece.m_aIndices.push_back(nTriBase + nNext);
				if (!bManifold)
				{
					ShadowSubPiece.m_aIndices.push_back(nTriBase + nCorner + 3);
					ShadowSubPiece.m_aIndices.push_back(nTriBase + nNext + 3);
					ShadowSubPiece.m_aIndices.push_back(nNeighborBase + nNeighborCorner + 3);
				}
			}
		}
	}
}
#line 542

#line 683
static bool GenerateShadowMesh(Model& Source, const CModelMesh& Mesh, std::vector<uint8>& ShadowVertices,
	SubPieceList& ShadowSubPieces, bool bReportNonManifold)
{
	std::vector<bool> aShadowSubPieces;
	aShadowSubPieces.resize(Mesh.m_aSubPieces.size(), false);
	PieceList::const_iterator iPackedPiece = Mesh.m_aPieces.begin();
	for (uint32 nPiece = 0; nPiece < Source.NumPieces(); ++nPiece, ++iPackedPiece)
	{
		ModelPiece* pPiece = Source.GetPiece(nPiece);
		if (pPiece->NumLODs() > 0)
		{
			std::vector<SModelPieceLOD>::const_iterator iPackedLOD = iPackedPiece->m_aLODs.begin();
			for (uint32 nLOD = 0; nLOD < pPiece->NumLODs(); ++nLOD, ++iPackedLOD)
			{
				if (!pPiece->GetLOD(nLOD)->m_bCastShadow)
					continue;
				const std::vector<uint32>& SubPieces = iPackedLOD->m_aSubPieces;
				for (std::vector<uint32>::const_iterator iCurSubPiece = SubPieces.begin();
					iCurSubPiece != SubPieces.end(); ++iCurSubPiece)
				{
					ASSERT(*iCurSubPiece < aShadowSubPieces.size());
					aShadowSubPieces[*iCurSubPiece] = true;
				}
			}
		}
	}

	ShadowSubPieces.clear();
	ShadowVertices.clear();

	std::vector<ShadowEdgeList> aNonManifoldEdges;
	aNonManifoldEdges.resize(Mesh.m_aSubPieces.size());
	ShadowSubPieces.reserve(Mesh.m_aSubPieces.size());

	for (SubPieceList::const_iterator iSubPiece = Mesh.m_aSubPieces.begin(); iSubPiece != Mesh.m_aSubPieces.end(); ++iSubPiece)
	{
		ShadowSubPieces.push_back(SModelSubPiece());
		const uint32 nSubPiece = iSubPiece - Mesh.m_aSubPieces.begin();
		if (aShadowSubPieces[nSubPiece])
		{
			CreateShadowMesh(*iSubPiece, Mesh, ShadowSubPieces.back(), ShadowVertices, aNonManifoldEdges[nSubPiece]);
		}
		else
		{
			SModelSubPiece& EmptySubPiece = ShadowSubPieces.back();
			EmptySubPiece.m_nMaterial = g_aShadowVertexFormats[0].m_nMaterial;
			EmptySubPiece.m_pVertexDecl = g_aShadowVertexFormats[0].m_pVertexDecl;
			EmptySubPiece.m_aIndices.clear();
			EmptySubPiece.m_nBones = 0;
			memset(EmptySubPiece.m_aBones, 0, sizeof(EmptySubPiece.m_aBones));
		}
	}

	for (PieceList::const_iterator iPiece = Mesh.m_aPieces.begin(); iPiece != Mesh.m_aPieces.end(); ++iPiece)
	{
		std::vector<SModelPieceLOD>::const_iterator iLOD = iPiece->m_aLODs.begin();
		for (uint32 nLOD = 0; iLOD != iPiece->m_aLODs.end(); ++iLOD, ++nLOD)
		{
			uint32 nNonManifold = 0;
			std::vector<uint32>::const_iterator iSub;
			for (iSub = iLOD->m_aSubPieces.begin(); iSub != iLOD->m_aSubPieces.end(); ++iSub)
			{
				if (!aNonManifoldEdges[*iSub].empty())
					++nNonManifold;
			}

			if (nNonManifold > 0)
				ReportWarning("Piece %s, LOD %d contained %d non-manifold meshes resulting in significantly more complex shadow volumes",
					iPiece->m_sName.c_str(), nLOD, nNonManifold);

			if (bReportNonManifold)
			{
				for (iSub = iLOD->m_aSubPieces.begin(); iSub != iLOD->m_aSubPieces.end(); ++iSub)
				{
					for (ShadowEdgeList::const_iterator iEdge = aNonManifoldEdges[*iSub].begin(); iEdge != aNonManifoldEdges[*iSub].end(); ++iEdge)
					{
						ReportWarning("Non Manifold Edge: (%.2f, %.2f, %.2f)->(%.2f, %.2f, %.2f)",
							iEdge->m_vStart.x, iEdge->m_vStart.y, iEdge->m_vStart.z,
							iEdge->m_vEnd.x, iEdge->m_vEnd.y, iEdge->m_vEnd.z);
					}
				}
			}
		}
	}

	return true;
}

bool C_LTB_D3D_File::SaveMeshes(ILTOutConverter& File, const char* pszRelFile, const char* pszOutFile, const char* pszPlatform,
	Model* pModel, const CModelMesh& Mesh, bool bSplitMeshes, bool bReportNonManifold)
{
	const bool bCastShadow = ModelCastsShadow(pModel);
	std::vector<uint8> ShadowVertices;
	SubPieceList ShadowSubPieces;
	if (bCastShadow)
	{
		ReportMessage("Generating Shadow Geometry");
		if (!GenerateShadowMesh(*pModel, Mesh, ShadowVertices, ShadowSubPieces, bReportNonManifold))
			return false;
	}

	const uint32 nMeshes = bCastShadow ? 2 : 1;
	uint32 nInternalMeshes = 0;
	uint32 nInternalSubPieces = 0;
	if (!bSplitMeshes)
	{
		nInternalMeshes = nMeshes;
		nInternalSubPieces = Mesh.m_aSubPieces.size() * nMeshes;
	}

	File << nMeshes;
	File << nInternalMeshes;
	File << nInternalSubPieces;

	if (bSplitMeshes)
	{
		char szMeshFile[MAX_PATH];
		LTStrCpy(szMeshFile, pszRelFile, LTARRAYSIZE(szMeshFile));
		CResExtUtil::SetFileExtension(szMeshFile, LTARRAYSIZE(szMeshFile), "Mesh00p");

		uint32 nMaterials = GetNumMaterials(Mesh.m_aSubPieces);
		File << (uint32)1;
		File << nMaterials;
		File.WriteString(szMeshFile);
		File << (uint32)0;
		if (bCastShadow)
		{
			nMaterials = GetNumMaterials(ShadowSubPieces);
			File << (uint32)1;
			File << nMaterials;
			File.WriteString(szMeshFile);
			File << (uint32)1;
		}

		ILTOutConverter* pMeshFile = OpenExternalMeshFile(pszOutFile, pszPlatform);
		if (!pMeshFile)
			return false;

		uint32 nVertexDeclSize = 0;
		std::vector<const SVertexDeclElement*> VertexDecls;
		CollectVertexDecls(Mesh.m_aSubPieces, VertexDecls);
		for (uint32 nDecl = 0; nDecl < VertexDecls.size(); ++nDecl)
			nVertexDeclSize += CVertexFormatMgr::GetNumVertexElements(VertexDecls[nDecl]);

		uint32 nGeometrySize = AlignAllocSize(Mesh.m_aVertices.size() * sizeof(SPackedVertex)) +
			AlignAllocSize(GetIndexDataSize(Mesh.m_aSubPieces));
		if (bCastShadow)
		{
			std::vector<const SVertexDeclElement*> ShadowVertexDecls;
			CollectVertexDecls(ShadowSubPieces, ShadowVertexDecls);
			for (uint32 nDecl = 0; nDecl < ShadowVertexDecls.size(); ++nDecl)
				nVertexDeclSize += CVertexFormatMgr::GetNumVertexElements(ShadowVertexDecls[nDecl]);

			nGeometrySize += AlignAllocSize(ShadowVertices.size());
			nGeometrySize += AlignAllocSize(GetIndexDataSize(ShadowSubPieces));
		}

		*pMeshFile << (uint32)0x4853454d;
		*pMeshFile << (int32)1;
		*pMeshFile << nMeshes;
		*pMeshFile << (uint32)(Mesh.m_aSubPieces.size() * nMeshes);
		*pMeshFile << nMeshes;
		*pMeshFile << nVertexDeclSize;
		*pMeshFile << nGeometrySize;

		if (!WriteGenericMesh(*pMeshFile, Mesh.m_aVertices.empty() ? NULL : &Mesh.m_aVertices[0],
				Mesh.m_aVertices.size() * sizeof(SPackedVertex), Mesh.m_aSubPieces))
			return false;
		if (bCastShadow && !WriteGenericMesh(*pMeshFile, ShadowVertices.empty() ? NULL : &ShadowVertices[0],
				ShadowVertices.size(), ShadowSubPieces))
			return false;
	}
	else
	{
		File << (uint32)0;
		if (!WriteGenericMesh(File, Mesh.m_aVertices.empty() ? NULL : &Mesh.m_aVertices[0],
				Mesh.m_aVertices.size() * sizeof(SPackedVertex), Mesh.m_aSubPieces))
			return false;
		if (bCastShadow)
		{
			File << (uint32)0;
			if (!WriteGenericMesh(File, ShadowVertices.empty() ? NULL : &ShadowVertices[0],
					ShadowVertices.size(), ShadowSubPieces))
				return false;
		}
	}

	return true;
}
#line 533

bool C_LTB_D3D_File::BuildModelStringTable(Model* pModel, TModelStringTable& Table)
{
	Table.AddString("");
	const uint32 nParentAnims = pModel->CalcNumParentAnims();
	for (uint32 iAnim = 0; iAnim < nParentAnims; ++iAnim)
	{
		ModelAnim* pAnim = pModel->GetAnim(iAnim);
		Table.AddString(pAnim->GetName());
		for (uint32 iKey = 0; iKey < pAnim->NumKeyFrames(); ++iKey)
		{
			Table.AddString(pAnim->m_KeyFrames[iKey].GetString());
		}
	}

	for (uint32 iNode = 0; iNode < pModel->NumNodes(); ++iNode)
		Table.AddString(pModel->GetNode(iNode)->GetName());
	for (uint32 iSocket = 0; iSocket < pModel->NumSockets(); ++iSocket)
		Table.AddString(pModel->GetSocket(iSocket)->m_Name.c_str());
	for (uint32 iPiece = 0; iPiece < pModel->NumPieces(); ++iPiece)
		Table.AddString(pModel->GetPiece(iPiece)->GetName());
	for (uint32 iSet = 0; iSet < pModel->NumWeightSets(); ++iSet)
		Table.AddString(pModel->GetWeightSet(iSet)->GetName());
	for (std::vector<CPhysicsWeightSet*>::const_iterator iPhysicsSet = pModel->m_Physics.m_PhysicsWeightSets.begin();
		iPhysicsSet != pModel->m_Physics.m_PhysicsWeightSets.end(); ++iPhysicsSet)
	{
		const CPhysicsWeightSet* pPhysicsSet = *iPhysicsSet;
		Table.AddString(pPhysicsSet->m_sName.c_str());
	}
	return true;
}

bool WriteTableString(ILTOutConverter& file, const char* pszString, const TModelStringTable& StringTable);
#line 2446
bool C_LTB_D3D_File::WritePieceInfo(ILTOutConverter& File, Model* pModel, const CModelMesh& sMesh,
	const TModelStringTable& StringTable)
{
	File << pModel->NumPieces();
	ASSERT(sMesh.m_aPieces.size() == pModel->NumPieces());

	PieceList::const_iterator iCurPackedPiece = sMesh.m_aPieces.begin();
	for (uint32 nCurPiece = 0; nCurPiece < pModel->NumPieces(); ++nCurPiece, ++iCurPackedPiece)
	{
		ModelPiece* pCurPiece = pModel->GetPiece(nCurPiece);
		if (pCurPiece->NumLODs() <= 0)
			return false;

		WriteTableString(File, pCurPiece->GetName(), StringTable);
		File << pCurPiece->NumLODs();


		ASSERT(iCurPackedPiece->m_aLODs.size() == pCurPiece->NumLODs());

		std::vector<SModelPieceLOD>::const_iterator iCurPackedLOD = iCurPackedPiece->m_aLODs.begin();
		for (uint32 nCurLOD = 0; nCurLOD < pCurPiece->NumLODs(); ++nCurLOD, ++iCurPackedLOD)
		{
			PieceLOD* pCurLOD = pCurPiece->GetLOD(nCurLOD);
			File << pCurPiece->m_LODDists[nCurLOD];
			File << pCurLOD->m_nMaterialIndex;
			File << (uint8)(pCurLOD->m_bTranslucent ? 1 : 0);
			File << (uint8)(pCurLOD->m_bCastShadow ? 1 : 0);

			File << (uint32)iCurPackedLOD->m_aSubPieces.size();
			for (std::vector<uint32>::const_iterator iSubPiece = iCurPackedLOD->m_aSubPieces.begin();
				iSubPiece != iCurPackedLOD->m_aSubPieces.end(); ++iSubPiece)
				File << *iSubPiece;
		}
	}

	return true;
}
#line 567

void WritePackedAnimations(ILTOutConverter& File, Model* pModel, uint32 nCompressionType,
	const CMoArray<CAnimationKey*>& UniqueKeys, const CMoArray<CAnimationKey*>& AnimationKeys,
	const TModelStringTable& StringTable)
{
	for (uint32 nCurrKey = 0; nCurrKey < UniqueKeys.GetSize(); ++nCurrKey)
	{
		const CAnimationKey* pKey = UniqueKeys[nCurrKey];
		File << pKey->m_nConstantDataSize;
		File << pKey->m_nFrameDataSize;
		for (uint32 nCurrNode = 0; nCurrNode < pKey->m_NodeKeys.GetSize(); ++nCurrNode)
		{
			File << pKey->m_NodeKeys[nCurrNode].m_nPosition;
			File << pKey->m_NodeKeys[nCurrNode].m_nRotation;
		}
	}

	for (uint32 nCurrAnim = 0; nCurrAnim < pModel->NumAnims(); ++nCurrAnim)
		pModel->GetAnim(nCurrAnim)->SavePackedAnimationData(File, *AnimationKeys[nCurrAnim], nCompressionType);

	uint32 nAnimationDataOffset = 0;
	for (uint32 nCurrAnim = 0; nCurrAnim < pModel->NumAnims(); ++nCurrAnim)
	{
		ModelAnim* pAnim = pModel->GetAnim(nCurrAnim);
		pAnim->SavePackedAnimationInfo(File, *AnimationKeys[nCurrAnim], nCompressionType, nAnimationDataOffset, StringTable);
		nAnimationDataOffset += AnimationKeys[nCurrAnim]->m_nConstantDataSize +
			AnimationKeys[nCurrAnim]->m_nFrameDataSize * pAnim->NumKeyFrames();
	}
}

void RemoveRedundantAnimationKeys(Model* pModel)
{
	CPackerTask Task("Removing redundant model keys", true);

	const float fPositionTolerance = 0.8f;
	const float fRotationTolerance = 0.05f;

	uint32 nRemoved = 0;
	uint32 nRemaining = 0;
	for (uint32 nCurrAnim = 0; nCurrAnim < pModel->NumAnims(); ++nCurrAnim)
	{
		if (pModel->GetAnimInfo(nCurrAnim)->GetAnimOwner() != pModel)
			continue;

		ModelAnim* pAnim = pModel->GetAnim(nCurrAnim);
		if (!pAnim)
			continue;

		const uint32 nOriginalKeys = pAnim->NumKeyFrames();
		pAnim->RemoveRedundantKeyFrames(fPositionTolerance, fRotationTolerance);
		nRemaining += pAnim->NumKeyFrames();
		nRemoved += nOriginalKeys - pAnim->NumKeyFrames();

		if (nCurrAnim % 20 == 0)
			SetProgressBar((float)nCurrAnim / (float)(pModel->NumAnims() - 1));
	}
	SetProgressBar(1.0f);

	ReportMessage("Removed %d keyframes, %d remaining (%d%% removed)", nRemoved, nRemaining,
		(int)((float)nRemoved * 100.0f / (float)(nRemaining + nRemoved)));
	ReportMessage("Epsilons: Position: %.2f, Rotation: %.2f", fPositionTolerance, fRotationTolerance);
}

static void CalculateAnimationVisibleRadii(Model* pModel)
{
	if (!pModel)
		return;

	uint32 nUpdated = 0;
	float fLargestRadius = 0.0f;
	const char* pszLargestAnim = NULL;

	CPackerTask Task("Calculating Animations' Visible Radii", true);
	SetProgressBar(0.0f);

	const uint32 nUpdateInterval = pModel->NumAnims() / 20;
	for (uint32 nCurrAnim = 0; nCurrAnim < pModel->NumAnims(); ++nCurrAnim)
	{
		if (pModel->GetAnimInfo(nCurrAnim)->GetAnimOwner() != pModel)
			continue;

		ModelAnim* pAnim = pModel->GetAnim(nCurrAnim);
		if (!pAnim)
			continue;

		const float fRadius = pAnim->CalculateVisibleRadius(false);
		pAnim->m_fVisRadius = fRadius;
		++nUpdated;
		if (fRadius > fLargestRadius)
		{
			fLargestRadius = fRadius;
			pszLargestAnim = pAnim->GetName();
		}

		if ((nUpdateInterval == 0) || (nCurrAnim % nUpdateInterval == 0))
			SetProgressBar(((float)nCurrAnim + 1.0f) / (float)pModel->NumAnims());
	}
	SetProgressBar(1.0f);

	ReportMessage("Visibility Calculation Results:");
	IndentStatus(1);
	ReportMessage("%d Animations updated, largest radius %f, belonged to %s", nUpdated, fLargestRadius, pszLargestAnim);
	IndentStatus(-1);
}

bool EmbedChildModelAnimations(Model* pModel, const char* pszChildFilename)
{
	// Child model filenames are relative to the directory of the parent model
	uint32 nDirLen = 0;
	const uint32 nFilenameLen = LTStrLen(pModel->GetFilename());
	for (uint32 nCurrChar = 0; nCurrChar < nFilenameLen; nCurrChar++)
	{
		const char cCurr = pModel->GetFilename()[nCurrChar];
		if ((cCurr == '\\') || (cCurr == '/'))
			nDirLen = nCurrChar + 1;
	}

	std::string sChildFilename;
	sChildFilename.assign(pModel->GetFilename(), nDirLen);
	sChildFilename += pszChildFilename;

	Model* pChildModel = ltaModelLoad(sChildFilename.c_str(), true);
	if (!pChildModel)
	{
		ReportError("Unable to load child model '%s' for embedding. Not embedding child.", sChildFilename.c_str());
		return false;
	}

	CNodeMap NodeMap;
	NodeMap.Init(pModel, pChildModel);

	uint32 nNumEmbedded = 0;
	for (uint32 nCurrAnim = 0; nCurrAnim < pChildModel->NumAnims(); nCurrAnim++)
	{
		if (!pChildModel->m_Anims[nCurrAnim].IsParentModel())
			continue;

		ModelAnim* pChildAnim = pChildModel->m_Anims[nCurrAnim].m_pAnim;
		if (pModel->FindAnim(const_cast<char*>(pChildAnim->GetName()), NULL, NULL))
		{
			ReportError("Found matching animation '%s' when embedding child model '%s'. Ignoring animation.",
				pChildAnim->GetName(), sChildFilename.c_str());
			continue;
		}

		ModelAnim* pNewAnim = new ModelAnim(pModel);
		if (pNewAnim->CopyAnim(pChildAnim, NodeMap))
		{
			pModel->AddAnimToSelf(pNewAnim);
			nNumEmbedded++;
		}
		else
		{
			ReportError("Failed to copy animation '%s' when embedding child model '%s'. Ignoring animation.",
				pChildAnim->GetName(), sChildFilename.c_str());
		}
	}

	ReportMessage("Embedded %d animations from child model '%s'", nNumEmbedded, sChildFilename.c_str());
	return true;
}

static void EmbedChildModels(Model* pModel)
{
	CPackerTask Task("Embedding Child Models", true);
	for (uint32 nCurrChild = 0; nCurrChild < pModel->NumChildModels(); nCurrChild++)
	{
		ChildInfo* pChildInfo = pModel->GetChildModel(nCurrChild);
		if ((pChildInfo->m_pModel != pModel) && pChildInfo->m_bEmbedded)
		{
			if (EmbedChildModelAnimations(pModel, pChildInfo->m_sFilename.c_str()))
			{
				pModel->RemoveChildModel(nCurrChild);
				nCurrChild--;
			}
		}
	}
}

C_LTB_D3D_File::C_LTB_D3D_File()
{
}

C_LTB_D3D_File::~C_LTB_D3D_File()
{
}

bool C_LTB_D3D_File::ExportD3DFile(const char* pszRelFile, const char* pszOutFile, const char* pszPlatform,
	ILTOutConverter* pOutFile, Model* pModel, uint32 nCacheSize, int32 eAnimCompression, bool bSplitMeshes,
	bool bReportNonManifold, bool bEmbedChildModels)
{
	if (!pModel)
		return false;

	if (bEmbedChildModels)
		EmbedChildModels(pModel);
	RemoveRedundantAnimationKeys(pModel);
	CalculateAnimationVisibleRadii(pModel);

	ILTOutConverter& File = *pOutFile;
	File << LTMakeFourCC('M', 'O', 'D', 'L');
	File << (uint32)MODEL_FILE_VERSION;

	TModelStringTable StringTable;
	if (!BuildModelStringTable(pModel, StringTable))
		return false;

	CModelMesh Mesh;
	if (!pModel->m_bExcludeGeom)
	{
		ReportMessage("Packing geometry into model. This should only be used for models that are directly visible to the user.");
		CModelMeshPacker MeshPacker;
		MeshPacker.PackModel(*pModel, nCacheSize, Mesh);
	}
	else
	{
		ReportMessage("Geometry is omitted from this model. If the model needs to be displayed, this can be changed in the model properties");
	}

	CMoArray<CAnimationKey*> UniqueKeys;
	CMoArray<CAnimationKey*> AnimationKeys;
	uint32 nAnimationDataSize = 0;
	if (!GatherPackedAnimationKeys(pModel, eAnimCompression, UniqueKeys, AnimationKeys, nAnimationDataSize))
	{
		ReportError("Unable to get animation data from model");
		return false;
	}

	ModelAllocations Allocations;
	if (!Allocations.InitFromModel(pModel, Mesh.GetNumSubPieces(), StringTable.GetSize(),
		UniqueKeys.GetSize(), nAnimationDataSize))
	{
		DeleteAndClearArray(UniqueKeys);
		return false;
	}
	Allocations.Save(File);

	uint32 nStringDataSize = 0;
	const char* pStringData = NULL;
	StringTable.GetData(nStringDataSize, pStringData);
	for (uint32 nCurrByte = 0; nCurrByte < nStringDataSize; ++nCurrByte)
		File << (int8)pStringData[nCurrByte];

	if (!pModel->GetRootNode()->Save(File, StringTable))
	{
		DeleteAndClearArray(UniqueKeys);
		return false;
	}

	File << pModel->m_fAdditiveVisibleRadius;

	WritePackedAnimations(File, pModel, eAnimCompression, UniqueKeys, AnimationKeys, StringTable);
	DeleteAndClearArray(UniqueKeys);

	if (!pModel->SaveWeightSets(File, StringTable))
	{
		DeleteAndClearArray(UniqueKeys);
		return false;
	}

	if (!pModel->SaveSockets(File, StringTable))
		return false;

	File << pModel->NumChildModels();
	for (uint32 nCurrChild = 1; nCurrChild < pModel->NumChildModels(); ++nCurrChild)
	{
		std::string sChildModel(pModel->GetChildModel(nCurrChild)->m_sFilename);
		CResExtUtil::SetFileExtension(sChildModel, "Model00p");
		File.WriteString(sChildModel.c_str());
	}

	File << (uint8)!pModel->m_bExcludeGeom;
	if (!pModel->m_bExcludeGeom)
	{
		ReportMessage("Packing physics");
		if (!PackModelPhysics(pModel, File, StringTable))
			return false;
		if (!WritePieceInfo(File, pModel, Mesh, StringTable))
			return false;
		if (!SaveMeshes(File, pszRelFile, pszOutFile, pszPlatform, pModel, Mesh, bSplitMeshes, bReportNonManifold))
			return false;
	}

	return true;
}

CModelMeshPacker::CModelMeshPacker()
{
}

CModelMeshPacker::~CModelMeshPacker()
{
}

void CModelMeshPacker::PackModel(Model& SrcModel, uint32 nCacheSize, CModelMesh& Mesh)
{
	ReadModel(SrcModel);
	const float fMinWeight = SrcModel.m_fMinBoneWeight;
	LimitBoneWeights(g_nMaxVertexWeights, fMinWeight < 0.0f ? 0.0f : (fMinWeight < 1.0f ? fMinWeight : 1.0f));
	MergeDuplicateVertices();
	GenerateTangents();
	SplitByBoneCount();
	ReorderVertices();
	if (nCacheSize)
		ReorderTriangles(nCacheSize);

	Mesh.m_aVertices = GetVertices();
	Mesh.m_aSubPieces = GetSubPieces();
	Mesh.m_aPieces = GetPieces();
}

void CModelMeshPacker::ReadModel(Model& SrcModel)
{
	SPackerVertex Vert;
	Vert.m_vTangent.Init(0.0f, 0.0f, 0.0f);
	Vert.m_vBinormal.Init(0.0f, 0.0f, 0.0f);
	Vert.m_vColor.Init(1.0f, 1.0f, 1.0f, 1.0f);
	m_aVertices.resize(0);
	m_aSubPieces.reserve(0);
	m_aPieces.resize(SrcModel.NumPieces());

	for (uint32 nPiece = 0; nPiece < m_aPieces.size(); ++nPiece)
	{
		SModelPiece& Piece = m_aPieces[nPiece];
		ModelPiece* pSrcPiece = SrcModel.GetPiece(nPiece);
		Piece.m_sName = pSrcPiece->GetName();
		Piece.m_aLODs.resize(pSrcPiece->NumLODs());

		for (uint32 nLOD = 0; nLOD < Piece.m_aLODs.size(); ++nLOD)
		{
			SModelPieceLOD& LOD = Piece.m_aLODs[nLOD];
			PieceLOD* pSrcLOD = pSrcPiece->GetLOD(nLOD);
			LOD.m_bTranslucent = pSrcLOD->m_bTranslucent;
			LOD.m_bCastShadow = pSrcLOD->m_bCastShadow;

			if (pSrcLOD->m_Tris.GetSize())
			{
				uint32 nSubPiece = m_aSubPieces.size();
				LOD.m_aSubPieces.push_back(nSubPiece);
				m_aSubPieces.push_back(SModelSubPiece());
				SModelSubPiece& SubPiece = m_aSubPieces.back();
				SubPiece.m_nMaterial = pSrcLOD->m_nMaterialIndex;
				SubPiece.m_pVertexDecl = g_ModelVertexDecl;

				for (uint32 nTri = 0; nTri < pSrcLOD->m_Tris.GetSize(); ++nTri)
				{
					const ModelTri& Tri = pSrcLOD->m_Tris.Get(nTri);

					SubPiece.m_aIndices.push_back(m_aVertices.size());
					Vert.SetVertex(pSrcLOD->m_Verts.Get(Tri.m_Indices[0]),
						LTVector2(Tri.m_UVs[0][0].tu, Tri.m_UVs[0][0].tv),
						LTVector2(Tri.m_UVs[0][1].tu, Tri.m_UVs[0][1].tv));
					m_aVertices.push_back(Vert);

					SubPiece.m_aIndices.push_back(m_aVertices.size());
					Vert.SetVertex(pSrcLOD->m_Verts.Get(Tri.m_Indices[1]),
						LTVector2(Tri.m_UVs[1][0].tu, Tri.m_UVs[1][0].tv),
						LTVector2(Tri.m_UVs[1][1].tu, Tri.m_UVs[1][1].tv));
					m_aVertices.push_back(Vert);

					SubPiece.m_aIndices.push_back(m_aVertices.size());
					Vert.SetVertex(pSrcLOD->m_Verts.Get(Tri.m_Indices[2]),
						LTVector2(Tri.m_UVs[2][0].tu, Tri.m_UVs[2][0].tv),
						LTVector2(Tri.m_UVs[2][1].tu, Tri.m_UVs[2][1].tv));
					m_aVertices.push_back(Vert);
				}
			}
		}
	}
}

void CModelMeshPacker::LimitBoneWeights(int32 nMaxWeights, float fMinWeight)
{
	if (nMaxWeights <= 1)
		nMaxWeights = 1;
	uint32 nRemoved = 0;
	for (PackerVertexList::iterator iVertex = m_aVertices.begin(); iVertex != m_aVertices.end(); ++iVertex)
	{
		while (iVertex->FindSmallestWeight()->second < fMinWeight && iVertex->m_Weights.size() > 1)
		{
			iVertex->m_Weights.erase(iVertex->FindSmallestWeight());
		}
		if (iVertex->m_Weights.size() > (uint32)nMaxWeights)
		{
			++nRemoved;
			while (iVertex->m_Weights.size() > (uint32)nMaxWeights)
				iVertex->RemoveSmallestWeight();
		}
		iVertex->NormalizeWeights();
	}
	if (nRemoved > 0)
		ReportWarning("There were %d vertices found with more than %d weight(s) over the minimum value", nRemoved, nMaxWeights);
}

void CModelMeshPacker::MergeDuplicateVertices()
{
	if (m_aVertices.size() < 2)
		return;

	for (uint32 nVertex = 0; nVertex < m_aVertices.size() - 1; ++nVertex)
	{
		const SPackerVertex& Vertex = m_aVertices[nVertex];
		for (uint32 nOther = nVertex + 1; nOther < m_aVertices.size(); ++nOther)
		{
			if (Vertex == m_aVertices[nOther])
			{
				ReplaceVertexIndex(nOther, nVertex);
				if (nOther != m_aVertices.size() - 1)
				{
					m_aVertices[nOther] = m_aVertices.back();
					ReplaceVertexIndex(m_aVertices.size() - 1, nOther);
				}
				m_aVertices.pop_back();
			}
		}
	}
}

// The original name is not known (retail inlines it).
static void NormalizeVector(TVector3<double>& v)
{
	double fMag = sqrt(v.MagSqr());
	v /= fMag;
}

void CModelMeshPacker::GenerateTangents()
{
	typedef TVector3<double> TDVector;

	for (SubPieceList::iterator iPiece = m_aSubPieces.begin();
		iPiece != m_aSubPieces.end(); ++iPiece)
	{
		for (std::vector<uint32>::const_iterator iIndex = iPiece->m_aIndices.begin();
			iIndex != iPiece->m_aIndices.end(); iIndex += 3)
		{
			SPackerVertex* aVertices[3];
			for (uint32 nVertex = 0; nVertex < 3; ++nVertex)
				aVertices[nVertex] = &m_aVertices[iIndex[nVertex]];

			TDVector vEdge1((double)aVertices[1]->m_vPosition.x - (double)aVertices[0]->m_vPosition.x, (double)aVertices[1]->m_vPosition.y - (double)aVertices[0]->m_vPosition.y, (double)aVertices[1]->m_vPosition.z - (double)aVertices[0]->m_vPosition.z);
			TDVector vEdge2((double)aVertices[2]->m_vPosition.x - (double)aVertices[0]->m_vPosition.x, (double)aVertices[2]->m_vPosition.y - (double)aVertices[0]->m_vPosition.y, (double)aVertices[2]->m_vPosition.z - (double)aVertices[0]->m_vPosition.z);

			double fDU1 = (double)aVertices[1]->m_vUV0.x - (double)aVertices[0]->m_vUV0.x;
			double fDU2 = (double)aVertices[2]->m_vUV0.x - (double)aVertices[0]->m_vUV0.x;
			double fDV1 = (double)aVertices[1]->m_vUV0.y - (double)aVertices[0]->m_vUV0.y;
			double fDV2 = (double)aVertices[2]->m_vUV0.y - (double)aVertices[0]->m_vUV0.y;

			double fTangent1 = fDU1 - (fDV1 / fDV2) * fDU2;
			if (fTangent1 != 0.0)
				fTangent1 = 1.0 / fTangent1;

			double fTangent2 = fDU2 - (fDV2 / fDV1) * fDU1;
			if (fTangent2 != 0.0)
				fTangent2 = 1.0 / fTangent2;

			TDVector vTangent = vEdge1 * fTangent1 + vEdge2 * fTangent2;
			NormalizeVector(vTangent);

			double fBinormal1 = fDV1 - (fDV2 / fDU2) * fDU1;
			if (fBinormal1 != 0.0)
				fBinormal1 = 1.0 / fBinormal1;

			double fBinormal2 = fDV2 - (fDV1 / fDU1) * fDU2;
			if (fBinormal2 != 0.0)
				fBinormal2 = 1.0 / fBinormal2;

			TDVector vBinormal = vEdge1 * fBinormal1 + vEdge2 * fBinormal2;
			NormalizeVector(vBinormal);

			for (uint32 nCorner = 0; nCorner < 3; ++nCorner)
			{
				SPackerVertex& Vert = *aVertices[nCorner];
				TDVector vNormal(Vert.m_vNormal.x, Vert.m_vNormal.y, Vert.m_vNormal.z);
				double fTangentDot = vNormal.Dot(vTangent);
				TDVector vVertexTangent = vTangent - vNormal * fTangentDot;
				NormalizeVector(vVertexTangent);
				double fBinormalDot = vNormal.Dot(vBinormal);
				TDVector vVertexBinormal = vBinormal - vNormal * fBinormalDot;
				NormalizeVector(vVertexBinormal);
				vVertexBinormal = -vVertexBinormal;
				Vert.m_vTangent.Init((float)vVertexTangent.x, (float)vVertexTangent.y, (float)vVertexTangent.z);
				Vert.m_vBinormal.Init((float)vVertexBinormal.x, (float)vVertexBinormal.y, (float)vVertexBinormal.z);
			}
		}
	}
}

void CModelMeshPacker::SplitByBoneCount()
{
	static bool bReportSplit = true;
	for (PieceList::iterator iPiece = m_aPieces.begin(); iPiece != m_aPieces.end(); ++iPiece)
	{
		std::vector<SModelPieceLOD>::iterator iLOD = iPiece->m_aLODs.begin();
		for (uint32 nLOD = 0; iLOD != iPiece->m_aLODs.end(); ++iLOD, ++nLOD)
		{
			if (iLOD->m_aSubPieces.empty())
				continue;

			for (;;)
			{
				SModelSubPiece& Src = m_aSubPieces[iLOD->m_aSubPieces.back()];
				SModelSubPiece Kept;
				SModelSubPiece Remainder;
				BoneSet UsedBones;
				Kept.m_nMaterial = Src.m_nMaterial;
				Kept.m_pVertexDecl = Src.m_pVertexDecl;
				Remainder.m_nMaterial = Src.m_nMaterial;
				Remainder.m_pVertexDecl = Src.m_pVertexDecl;

				for (std::vector<uint32>::const_iterator iIndex = Src.m_aIndices.begin();
					iIndex != Src.m_aIndices.end(); iIndex += 3)
				{
					BoneSet TriangleBones;
					for (uint32 nCorner = 0; nCorner < 3; ++nCorner)
					{
						const BoneWeightMap& Weights = m_aVertices[iIndex[nCorner]].m_Weights;
						for (BoneWeightMap::const_iterator iBone = Weights.begin();
							iBone != Weights.end(); ++iBone)
							TriangleBones.insert(iBone->first);
					}

					BoneSet CombinedBones;
					std::set_union(TriangleBones.begin(), TriangleBones.end(),
						UsedBones.begin(), UsedBones.end(),
						std::inserter(CombinedBones, CombinedBones.begin()));

					bool bFits = CombinedBones.size() <= LTARRAYSIZE(Src.m_aBones);
					if (bFits)
						UsedBones = CombinedBones;

					SModelSubPiece& Dest = bFits ? Kept : Remainder;
					for (uint32 nCorner = 0; nCorner < 3; ++nCorner)
						Dest.m_aIndices.push_back(iIndex[nCorner]);
				}

				Kept.m_nBones = UsedBones.size();
				BoneSet::iterator iUsedBone = UsedBones.begin();
				for (uint32 nBone = 0; nBone < Kept.m_nBones; ++nBone, ++iUsedBone)
					Kept.m_aBones[nBone] = (uint8)*iUsedBone;

				Src = Kept;

				if (Remainder.m_aIndices.empty())
					break;

				if (bReportSplit)
				{
					ReportWarning("Piece %s, LOD %d had more than %d bones and was split",
						iPiece->m_sName.c_str(), nLOD, LTARRAYSIZE(Src.m_aBones));
					bReportSplit = false;
				}

				iLOD->m_aSubPieces.push_back(m_aSubPieces.size());
				m_aSubPieces.push_back(Remainder);
			}
		}
	}
}

void CModelMeshPacker::ReplaceVertexIndex(uint32 nOldIndex, uint32 nNewIndex)
{
	for (SubPieceList::iterator iPiece = m_aSubPieces.begin(); iPiece != m_aSubPieces.end(); ++iPiece)
	{
		for (std::vector<uint32>::iterator iIndex = iPiece->m_aIndices.begin();
			iIndex != iPiece->m_aIndices.end(); ++iIndex)
		{
			if (*iIndex == nOldIndex)
				*iIndex = nNewIndex;
		}
	}
}

void CModelMeshPacker::ReorderVertices()
{
	PackerVertexList Vertices;
	for (SubPieceList::iterator iPiece = m_aSubPieces.begin(); iPiece != m_aSubPieces.end(); ++iPiece)
	{
		std::map<uint32, uint32> Remap;
		for (std::vector<uint32>::iterator iIndex = iPiece->m_aIndices.begin();
			iIndex != iPiece->m_aIndices.end(); ++iIndex)
		{
			std::map<uint32, uint32>::const_iterator iFound = Remap.find(*iIndex);
			if (iFound != Remap.end())
			{
				*iIndex = iFound->second;
			}
			else
			{
				uint32 nNewIndex = Vertices.size();
				uint32 nOldIndex = *iIndex;
				Remap[nOldIndex] = nNewIndex;
				*iIndex = nNewIndex;
				Vertices.push_back(m_aVertices[nOldIndex]);
			}
		}
	}
	m_aVertices.swap(Vertices);
}

void CModelMeshPacker::ReorderTriangles(uint32 nCacheSize)
{
	SetCacheSize(nCacheSize);
	SetListsOnly(true);

	for (SubPieceList::iterator iPiece = m_aSubPieces.begin(); iPiece != m_aSubPieces.end(); ++iPiece)
	{
		std::vector<uint16> Indices;
		Indices.insert(Indices.begin(), iPiece->m_aIndices.begin(), iPiece->m_aIndices.end());
		PrimitiveGroup* pPrimGroup;
		uint16 nNumPrimGroups;
		GenerateStrips(&Indices[0], Indices.size(), &pPrimGroup, &nNumPrimGroups);
#line 1612
		ASSERT(nNumPrimGroups == 1);
		ASSERT(pPrimGroup[0].type == PT_LIST);
#line 519
		iPiece->m_aIndices.clear();
		iPiece->m_aIndices.insert(iPiece->m_aIndices.begin(),
			pPrimGroup[0].indices, pPrimGroup[0].indices + pPrimGroup[0].numIndices);
		delete[] pPrimGroup;
	}
}

PackedVertexList CModelMeshPacker::GetVertices() const
{
	PackedVertexList Vertices;
	Vertices.resize(m_aVertices.size());

	PackerVertexList::const_iterator iSrc = m_aVertices.begin();
	for (PackedVertexList::iterator iDest = Vertices.begin(), iEnd = Vertices.end();
		iDest != iEnd; ++iDest, ++iSrc)
	{
		iDest->m_vPosition = iSrc->m_vPosition;
		iDest->m_vNormal = iSrc->m_vNormal;
		iDest->m_vUV0 = iSrc->m_vUV0;
		iDest->m_vTangent = iSrc->m_vTangent;
		iDest->m_vBinormal = iSrc->m_vBinormal;
		iDest->m_nWeights = 0;
		iDest->m_nBones = 0;
	}

	for (SubPieceList::const_iterator iPiece = m_aSubPieces.begin(); iPiece != m_aSubPieces.end(); ++iPiece)
	{
		for (std::vector<uint32>::const_iterator iIndex = iPiece->m_aIndices.begin();
			iIndex != iPiece->m_aIndices.end(); ++iIndex)
		{
			SPackedVertex& Dest = Vertices[*iIndex];
			if (Dest.m_nWeights)
				continue;

			const SPackerVertex& Src = m_aVertices[*iIndex];
			float fTotal = 0.0f;
			for (BoneWeightMap::const_iterator iWeight = Src.m_Weights.begin(); iWeight != Src.m_Weights.end(); ++iWeight)
				fTotal += iWeight->second;

			if (fTotal < 0.01f)
			{
				ReportWarning("Encountered a vertex with a total weight less than %.4f", 0.01f);
				Dest.m_nWeights = 0x00FF0000;
				continue;
			}

			uint8 aQuantizedWeights[4] = { 0, 0, 0, 0 };
			uint8 aLocalBones[4] = { 0, 0, 0, 0 };
			float aRemainders[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			uint32 nWeightSum = 0;
			uint32 nWeight = 0;

			for (BoneWeightMap::const_iterator iWeight = Src.m_Weights.begin(); iWeight != Src.m_Weights.end(); ++iWeight, ++nWeight)
			{
				float fScaledWeight = LTCLAMP(iWeight->second / fTotal, 0.0f, 1.0f) * 255.0f;
				aQuantizedWeights[nWeight] = (uint8)(LTCLAMP(iWeight->second / fTotal, 0.0f, 1.0f) * 255.0f);
				nWeightSum += aQuantizedWeights[nWeight];
				aRemainders[nWeight] = fScaledWeight - aQuantizedWeights[nWeight];
				aLocalBones[nWeight] = (uint8)(std::find(iPiece->m_aBones, iPiece->m_aBones + iPiece->m_nBones, (uint8)iWeight->first) -
					iPiece->m_aBones);
			}

			for (; nWeightSum < 255; ++nWeightSum)
			{
				uint32 nBest = 0;
				float fBestRemainder = aRemainders[0];
				for (uint32 n = 1; n < Src.m_Weights.size(); ++n)
				{
					if (fBestRemainder < aRemainders[n])
					{
						nBest = n;
						fBestRemainder = aRemainders[n];
					}
				}
				++aQuantizedWeights[nBest];
				aRemainders[nBest] -= 1.0f;
			}


			if (nWeight > 1)
			{
				for (uint32 n = 0; n < nWeight - 1; ++n)
				{
					for (uint32 nOther = n + 1; nOther < nWeight; ++nOther)
					{
						if (aQuantizedWeights[nOther] > aQuantizedWeights[n])
						{
							std::swap(aQuantizedWeights[n], aQuantizedWeights[nOther]);
							std::swap(aLocalBones[n], aLocalBones[nOther]);
						}
					}
				}
			}

			static const uint8 aWeightShift[] = { 16, 8, 0, 24 };
			for (uint32 n = 0; n < nWeight; ++n)
			{
				Dest.m_nWeights |= (uint32)aQuantizedWeights[n] << aWeightShift[n];
				Dest.m_nBones |= (uint32)aLocalBones[n] << (n * 8);
			}

		}
	}
	return PackedVertexList(Vertices);
}

SubPieceList CModelMeshPacker::GetSubPieces() const
{
	SubPieceList SubPieces;
	SubPieces.resize(m_aSubPieces.size());
	SubPieceList::const_iterator iSrc = m_aSubPieces.begin();
	for (SubPieceList::iterator iDest = SubPieces.begin(); iDest != SubPieces.end(); ++iDest, ++iSrc)
		*iDest = *iSrc;

	return SubPieceList(SubPieces);
}

PieceList CModelMeshPacker::GetPieces() const
{
	PieceList Pieces;
	Pieces.resize(m_aPieces.size());
	PieceList::const_iterator iSrc = m_aPieces.begin();
	for (PieceList::iterator iDest = Pieces.begin(); iDest != Pieces.end(); ++iDest, ++iSrc)
		*iDest = *iSrc;

	return PieceList(Pieces);
}

void CModelMeshPacker::GetMesh(CModelMesh& Mesh) const
{
	Mesh.m_aVertices = GetVertices();
	Mesh.m_aSubPieces = GetSubPieces();
	Mesh.m_aPieces = GetPieces();
}
