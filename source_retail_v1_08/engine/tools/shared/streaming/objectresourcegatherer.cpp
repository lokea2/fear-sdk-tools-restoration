#include "bdefs.h"
#include "objectresourcegatherer.h"
#include "streamingbuilder.h"
#include "SectorVisGeometry.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "PrefabRef.h"
#include "ltstrutils.h"

#include <float.h>
#include <math.h>

CObjectResourceArea::CObjectResourceArea() : m_nSourceID(uint32(-1)), m_bGlobal(false),
	m_vDims(0.0f, 0.0f, 0.0f)
{
	m_Transform.Init();
}

CObjectResourceArea::~CObjectResourceArea()
{
}

bool CObjectResourceArea::HasDimensions() const
{
	return m_vDims.MagSqr() > 0.001f;
}

bool CObjectResourceArea::IsValid() const
{
	return m_bGlobal || HasDimensions() || (m_StreamingRegions.GetSize() > 0);
}

CObjectResourceGatherer::CObjectResourceGatherer() :
	m_pCurrentObject(NULL), m_hClassModule(NULL), m_pBuilder(NULL)

{
}

CObjectResourceGatherer::~CObjectResourceGatherer()
{
	m_hClassModule = NULL;
	m_pBuilder = NULL;
	m_pAreas = NULL;
	m_pCurrentObject = NULL;
	m_Objects.ClearObjects();
}

bool CObjectResourceGatherer::TObjectMap::ClearObjects()
{
	for (TObjectMap::iterator iObject = begin(); iObject != end(); ++iObject)
		delete iObject->second;
	clear();
	return true;
}

bool CObjectResourceGatherer::Reset()
{
	m_hClassModule = NULL;
	m_pBuilder = NULL;
	m_pAreas = NULL;
	m_pCurrentObject = NULL;
	return m_Objects.ClearObjects();
}

const char* CObjectResourceGatherer::GetWorldName()
{
	return m_sWorldName.c_str();
}

uint32 CObjectResourceGatherer::GetNumRegions()
{
	return m_pBuilder->GetData()->m_Regions.GetSize();
}

const char* CObjectResourceGatherer::GetRegionName(uint32 nRegion)
{
	if (nRegion >= GetNumRegions())
		return NULL;
	return m_pBuilder->GetData()->m_Regions.Get(nRegion)->m_sName.c_str();
}

bool CObjectResourceGatherer::DoesRegionHaveSkyPortal(const char* pszRegion)
{
	const CStreamingRegion* pRegion = FindRegion(pszRegion);
	if (!pRegion)
		return false;
	return pRegion->m_bSkyPortal;
}

uint32 CObjectResourceGatherer::GetNumRegionSurfaceTypes(const char* pszRegion)
{
	const CStreamingRegion* pRegion = FindRegion(pszRegion);
	if (!pRegion)
		return 0;
	return pRegion->m_SurfaceTypes.GetSize();
}

uint32 CObjectResourceGatherer::GetRegionSurfaceType(const char* pszRegion, uint32 nIndex)
{
	const CStreamingRegion* pRegion = FindRegion(pszRegion);
	if (pRegion && nIndex < pRegion->m_SurfaceTypes.GetSize())
		return pRegion->m_SurfaceTypes.Get(nIndex);
	return 0;
}

bool CObjectResourceGatherer::ContainedByResourceArea(const char* pszObject)
{
	return m_pAreas->FindArea(pszObject) != NULL;
}

static inline LTVector RotateHalfDims(const LTRotation& Rotation, const LTVector& vDims)
{
	LTMatrix3x4 Matrix;
	Rotation.ConvertToMatrix(Matrix);
	return LTVector(
		static_cast<float>(fabs(Matrix.m[0][0])) * vDims.x +
			static_cast<float>(fabs(Matrix.m[0][1])) * vDims.y +
			static_cast<float>(fabs(Matrix.m[0][2])) * vDims.z,
		static_cast<float>(fabs(Matrix.m[1][0])) * vDims.x +
			static_cast<float>(fabs(Matrix.m[1][1])) * vDims.y +
			static_cast<float>(fabs(Matrix.m[1][2])) * vDims.z,
		static_cast<float>(fabs(Matrix.m[2][0])) * vDims.x +
			static_cast<float>(fabs(Matrix.m[2][1])) * vDims.y +
			static_cast<float>(fabs(Matrix.m[2][2])) * vDims.z);
}






































































































































































































































































































const char* CObjectResourceGatherer::GetResourceAreaName(const char* pszObject)
{
	const CObjectResourceArea* pArea = m_pAreas->FindArea(pszObject);
	LTASSERT(pArea, "GetResourceAreaIsGlobal - object resource area not found");
	return pArea->m_sName.c_str();
}

bool CObjectResourceGatherer::GetResourceAreaIsGlobal(const char* pszObject)
{
	const CObjectResourceArea* pArea = m_pAreas->FindArea(pszObject);
	LTASSERT(pArea, "GetResourceAreaIsGlobal - object resource area not found");
	return pArea->m_bGlobal;
}

bool CObjectResourceGatherer::ResourceAreaHasDimensions(const char* pszObject)
{
	const CObjectResourceArea* pArea = m_pAreas->FindArea(pszObject);
	LTASSERT(pArea, "GetResourceAreaIsGlobal - object resource area not found");
	return pArea->HasDimensions();
}

void CObjectResourceGatherer::GetResourceAreaDimensions(const char* pszObject, LTRect3f& rDims)
{
	const CObjectResourceArea* pArea = m_pAreas->FindArea(pszObject);
	LTASSERT(pArea, "GetResourceAreaIsGlobal - object resource area not found");
	LTMatrix3x4 Matrix;
	pArea->m_Transform.m_rRot.ConvertToMatrix(Matrix);
	const LTVector& vDims = pArea->m_vDims;
	LTVector vWorldDims;
	const float fAbs0Y = static_cast<float>(fabs(Matrix.m[0][1]));
	const float fAbs0Z = static_cast<float>(fabs(Matrix.m[0][2]));
	vWorldDims.x = (static_cast<float>(fabs(Matrix.m[0][0])) * vDims.x + fAbs0Y * vDims.y) + fAbs0Z * vDims.z;

	const float fAbs1Y = static_cast<float>(fabs(Matrix.m[1][1]));
	const float fAbs1Z = static_cast<float>(fabs(Matrix.m[1][2]));
	vWorldDims.y = (static_cast<float>(fabs(Matrix.m[1][0])) * vDims.x + fAbs1Y * vDims.y) + fAbs1Z * vDims.z;

	const float fAbs2Y = static_cast<float>(fabs(Matrix.m[2][1]));
	const float fAbs2Z = static_cast<float>(fabs(Matrix.m[2][2]));
	vWorldDims.z = (static_cast<float>(fabs(Matrix.m[2][0])) * vDims.x + fAbs2Y * vDims.y) + fAbs2Z * vDims.z;

	const LTVector& vCenter = pArea->m_Transform.m_vPos;
	rDims = LTRect3f(vCenter - vWorldDims, vWorldDims + vCenter);
}
uint32 CObjectResourceGatherer::GetNumResourceAreaRegions(const char* pszObject)
{
	const CObjectResourceArea* pArea = m_pAreas->FindArea(pszObject);
	LTASSERT(pArea, "GetResourceAreaIsGlobal - object resource area not found");
	return pArea->m_StreamingRegions.GetSize();
}

const char* CObjectResourceGatherer::GetResourceAreaRegionName(const char* pszObject, uint32 nRegion)
{
	const CObjectResourceArea* pArea = m_pAreas->FindArea(pszObject);
	LTASSERT(pArea, "GetResourceAreaIsGlobal - object resource area not found");
	LTASSERT(nRegion < pArea->m_StreamingRegions.GetSize(), "Bad resource area region index");
	const CStreamingRegion* pRegion = pArea->m_StreamingRegions.Get(nRegion);
	return pRegion ? pRegion->m_sName.c_str() : NULL;
}

void CObjectResourceGatherer::WarningMsg(const char* pszError, ...)
{
	va_list Args;
	va_start(Args, pszError);
	if (m_pCurrentObject)
		m_pBuilder->ReportObjectResource(1, m_pCurrentObject->GetName(),
			m_pCurrentObject->GetUniqueID(), pszError, Args);
	else
		m_pBuilder->ReportObjectResource(1, "", uint32(-1), pszError, Args);
	va_end(Args);
}

void CObjectResourceGatherer::ErrorMsg(const char* pszError, ...)
{
	va_list Args;
	va_start(Args, pszError);
	if (m_pCurrentObject)
		m_pBuilder->ReportObjectResource(2, m_pCurrentObject->GetName(),
			m_pCurrentObject->GetUniqueID(), pszError, Args);
	else
		m_pBuilder->ReportObjectResource(2, "", uint32(-1), pszError, Args);
	va_end(Args);
}

static bool IntersectsResourceBounds(const CStreamingRegion& Region, const LTRect3f& Bounds)
{
	for (uint32 nLink = 0; nLink < Region.m_Links.GetSize(); ++nLink)
	{
		const CLinkingRegion* pLink = Region.m_Links.Get(nLink);
		for (uint32 nRegion = 0; nRegion < pLink->m_Regions.GetSize(); ++nRegion)
		{
			if (pLink->m_Regions.Get(nRegion)->Intersects(Bounds))
				return true;
		}
	}
	for (uint32 nRegion = 0; nRegion < Region.m_Regions.GetSize(); ++nRegion)
	{
		if (Region.m_Regions.Get(nRegion)->Intersects(Bounds))
			return true;
	}
	return false;
}

bool CObjectResourceGatherer::AddResourceToRegion(const char* pszResource, const char* pszRegion)
{
	CStreamingRegion* pRegion = FindRegion(pszRegion);
	if (!pRegion)
		return false;
	return m_pBuilder->AddResource(pRegion, pszResource, CRegionAssetList::eOptional, true);
}

bool CObjectResourceGatherer::AddResourceToOBB(const char* pszResource, const LTRigidTransform& tCenter,
	const LTVector& vHalfDims)
{
	LTMatrix3x4 Matrix;
	tCenter.m_rRot.ConvertToMatrix(Matrix);
	LTVector vWorldDims;
	const float fAbs0Y = static_cast<float>(fabs(Matrix.m[0][1]));
	const float fAbs0Z = static_cast<float>(fabs(Matrix.m[0][2]));
	vWorldDims.x = (static_cast<float>(fabs(Matrix.m[0][0])) * vHalfDims.x + fAbs0Y * vHalfDims.y) + fAbs0Z * vHalfDims.z;
	const float fAbs1Y = static_cast<float>(fabs(Matrix.m[1][1]));
	const float fAbs1Z = static_cast<float>(fabs(Matrix.m[1][2]));
	vWorldDims.y = (static_cast<float>(fabs(Matrix.m[1][0])) * vHalfDims.x + fAbs1Y * vHalfDims.y) + fAbs1Z * vHalfDims.z;
	const float fAbs2Y = static_cast<float>(fabs(Matrix.m[2][1]));
	const float fAbs2Z = static_cast<float>(fabs(Matrix.m[2][2]));
	vWorldDims.z = (static_cast<float>(fabs(Matrix.m[2][0])) * vHalfDims.x + fAbs2Y * vHalfDims.y) + fAbs2Z * vHalfDims.z;

	return AddResourceToAABB(pszResource,
		LTRect3f(tCenter.m_vPos - vWorldDims, vWorldDims + tCenter.m_vPos));
}










bool CObjectResourceGatherer::AddResourceToAABB(const char* pszResource, const LTRect3f& rAABB)
{
	uint32 nHits = 0;
	const uint32 nRegions = GetNumRegions();
	for (uint32 nRegion = 0; nRegion < nRegions; ++nRegion)
	{
		CStreamingRegion* pRegion = m_pBuilder->GetData()->m_Regions.Get(nRegion);
		if (IntersectsResourceBounds(*pRegion, rAABB))
		{
			m_pBuilder->AddResource(pRegion, pszResource, CRegionAssetList::eOptional, true);
			++nHits;
		}
	}
	if (!nHits)
		m_pBuilder->AddResource(NULL, pszResource, CRegionAssetList::eOptional, true);
	return true;
}

bool CObjectResourceGatherer::AddWorldModelToAABB(const char* pszWorldModel, const LTRect3f& rAABB)
{
	uint32 nHits = 0;
	const uint32 nRegions = GetNumRegions();
	for (uint32 nRegion = 0; nRegion < nRegions; ++nRegion)
	{
		CStreamingRegion* pRegion = m_pBuilder->GetData()->m_Regions.Get(nRegion);
		if (IntersectsResourceBounds(*pRegion, rAABB))
		{
			AddWorldModelToRegion(pszWorldModel, pRegion->m_sName.c_str());
			++nHits;
		}
	}
	if (!nHits)
		AddWorldModelToRegion(pszWorldModel, NULL);
	return true;
}







bool CObjectResourceGatherer::AddWorldModelToRegion(const char* pszWorldModel, const char* pszRegion)
{
	CStreamingRegion* pRegion = FindRegion(pszRegion);
	if (!pRegion)
		return false;

	SObject* pObject = FindObject(pszWorldModel);
	if (!pObject)
		return false;

	if (!m_pBuilder->IsWorldModelClass(pObject->m_pNode->GetClassName(), m_hClassModule))
		return false;

	GPOS Pos = pObject->m_pNode->m_Children.GetHeadPosition();
	while (Pos)
		m_pBuilder->AddBrushResources(pObject->m_pNode->m_Children.GetNext(Pos),
			pRegion, m_bIncludePrefabs, m_hClassModule);
	return true;
}

bool CObjectResourceGatherer::GetWorldModelAABB(const char* pszWorldModel, LTRect3f& rRect)
{
	SObject* pObject = FindObject(pszWorldModel);
	if (!pObject)
		return false;

	LTRect3f Bounds(FLT_MAX, FLT_MAX, FLT_MAX, FLT_MIN, FLT_MIN, FLT_MIN);
	GPOS Pos = pObject->m_pNode->m_Children.GetHeadPosition();
	if (Pos)
	{
		do
		{
			m_pBuilder->ExpandWorldModelBounds(pObject->m_pNode->m_Children.GetNext(Pos),
				Bounds, pObject->m_PrefabTransform, m_bIncludePrefabs, m_hClassModule);
		}
		while (Pos);
	}
	if (Bounds.m_vMin.x >= FLT_MAX)
		return false;
	rRect = Bounds;
	return true;
}

CObjectResourceGatherer::SObject* CObjectResourceGatherer::FindObject(const char* pszObject) const
{
	TObjectMap::const_iterator iObject = m_Objects.find(pszObject);
	return iObject == m_Objects.end() ? NULL : iObject->second;
}

LTRigidTransform CObjectResourceGatherer::GetTransform(const char* pszObject)
{
	SObject* pObject = FindObject(pszObject);
	if (!pObject)
		return LTRigidTransform::GetIdentity();
	const LTVector vPos = pObject->m_pNode->GetPos();
	const LTVector vAngles = pObject->m_pNode->GetOr();
	return pObject->m_PrefabTransform * LTRigidTransform(vPos, LTRotation(vAngles.x, vAngles.y, vAngles.z));
}

LTRigidTransform CObjectResourceGatherer::GetPrefabTransform(const char* pszObject)
{
	SObject* pObject = FindObject(pszObject);
	if (!pObject)
		return LTRigidTransform::GetIdentity();
	return pObject->m_PrefabTransform;
}

CBaseProp* CObjectResourceGatherer::FindProperty(const char* pszObject, const char* pszProp) const
{
	SObject* pObject = FindObject(pszObject);
	if (!pObject)
		return NULL;

	return pObject->m_pNode->m_PropList.GetProp(pszProp);
}

CBaseProp* CObjectResourceGatherer::FindProperty(const char* pszObject, const char* pszProp, uint32 nType) const
{
	SObject* pObject = FindObject(pszObject);
	if (!pObject)
		return NULL;

	CBaseProp* pProp = pObject->m_pNode->m_PropList.GetProp(pszProp);
	if (!pProp || pProp->m_Type != nType)
		return NULL;
	return pProp;
}

bool CObjectResourceGatherer::GetPropBool(const char* pszObject, const char* pszProp, bool bDefault)
{
	CBoolProp* pProp = static_cast<CBoolProp*>(FindProperty(pszObject, pszProp, LT_PT_BOOL));
	if (!pProp)
		return bDefault;
	return pProp->m_Value != 0;
}

int32 CObjectResourceGatherer::GetPropLongInt(const char* pszObject, const char* pszProp, int32 nDefault)
{
	CRealProp* pProp = static_cast<CRealProp*>(FindProperty(pszObject, pszProp, LT_PT_LONGINT));
	if (!pProp)
		return nDefault;
	return static_cast<int32>(static_cast<uint64>(pProp->m_Value));
}

float CObjectResourceGatherer::GetPropReal(const char* pszObject, const char* pszProp, float fDefault)
{
	CRealProp* pProp = static_cast<CRealProp*>(FindProperty(pszObject, pszProp, LT_PT_REAL));
	if (!pProp)
		return fDefault;
	return pProp->m_Value;
}

LTVector CObjectResourceGatherer::GetPropVector(const char* pszObject, const char* pszProp, const LTVector& vDefault)
{
	CVectorProp* pProp = static_cast<CVectorProp*>(FindProperty(pszObject, pszProp, LT_PT_VECTOR));
	if (!pProp)
		return vDefault;
	return pProp->GetVector();
}

static void ExpandPrefabName(const char* pszText, const char* pszName, char* pszBuffer, uint32 nBuffSize)
{
	if (!nBuffSize)
		return;
	const uint32 nNameLength = LTStrLen(pszName);
	uint32 nWrite = 0;
	for (const char* pszCurr = pszText; *pszCurr && nWrite < nBuffSize; ++pszCurr)
	{
		if (*pszCurr == '#')
		{
			LTStrCpy(pszBuffer + nWrite, pszName, nBuffSize - nWrite);
			nWrite += nNameLength;
		}
		else
			pszBuffer[nWrite++] = *pszCurr;
	}
	pszBuffer[(nWrite < nBuffSize - 1) ? nWrite : nBuffSize - 1] = '\0';
}

bool CObjectResourceGatherer::GetPropString(const char* pszObject, const char* pszProp,
	char* pszBuffer, uint32 nBuffSize, const char* pszDefault)
{
	SObject* pObject = FindObject(pszObject);
	CStringProp* pProp = static_cast<CStringProp*>(FindProperty(pszObject, pszProp, LT_PT_STRING));
	if (pObject && pProp)
	{
		ExpandPrefabName(pProp->GetString(), pObject->m_sPrefabName.c_str(), pszBuffer, nBuffSize);
		return true;
	}
	LTStrCpy(pszBuffer, pszDefault, nBuffSize);
	return false;
}

bool CObjectResourceGatherer::GetPropStringID(const char* pszObject, const char* pszProp,
	char* pszBuffer, uint32 nBuffSize, const char* pszDefault)
{
	SObject* pObject = FindObject(pszObject);
	CBaseProp* pProp = FindProperty(pszObject, pszProp, LT_PT_STRINGID);
	if (pObject && pProp)
		return true;
	LTStrCpy(pszBuffer, pszDefault, nBuffSize);
	return false;
}

bool CObjectResourceGatherer::GetPropCommand(const char* pszObject, const char* pszProp,
	char* pszBuffer, uint32 nBuffSize, const char* pszDefault)
{
	SObject* pObject = FindObject(pszObject);
	CCommandProp* pProp = static_cast<CCommandProp*>(FindProperty(pszObject, pszProp, LT_PT_COMMAND));
	if (pObject && pProp)
	{
		ExpandPrefabName(pProp->GetParsedString(), pObject->m_sPrefabName.c_str(), pszBuffer, nBuffSize);
		return true;
	}
	LTStrCpy(pszBuffer, pszDefault, nBuffSize);
	return false;
}

const char* CObjectResourceGatherer::GetObjectClass(const char* pszObject)
{
	SObject* pObject = FindObject(pszObject);
	if (!pObject)
		return NULL;
	return pObject->m_pNode->GetClassName();
}

uint32 CObjectResourceGatherer::GetObjectsOfClass(const char* pszClass, const char** pszOutObjectList,
	uint32 nObjectListSize, uint32* pnTotalObjectsOfClass)
{
	uint32 nFound = 0;
	for (TObjectMap::const_iterator iObject = m_Objects.begin(); iObject != m_Objects.end(); ++iObject)
	{
		const SObject* pObject = iObject->second;
		const CWorldNode* pNode = pObject->m_pNode;
		if (pNode && !LTStrICmp(pszClass, pNode->GetClassName()))
		{
			if (nFound < nObjectListSize)
				pszOutObjectList[nFound] = pObject->m_pNode->GetName();
			++nFound;
		}
	}
	if (pnTotalObjectsOfClass)
		*pnTotalObjectsOfClass = nFound;
	return nFound < nObjectListSize ? nFound : nObjectListSize;
}

bool CObjectResourceGatherer::DoesObjectExist(const char* pszObject)
{
	return FindObject(pszObject) != NULL;
}

bool CObjectResourceGatherer::DoesPropExist(const char* pszObject, const char* pszProp)
{
	SObject* pObject = FindObject(pszObject);
	CBaseProp* pProp = !pObject ? NULL : pObject->m_pNode->m_PropList.GetProp(pszProp);
	return pProp != NULL;
}

CObjectResourceGatherer::SObject::SObject() :
	m_PrefabTransform(LTVector::GetIdentity(), LTRotation::GetIdentity()),
	m_pNode(NULL), m_bReserved(false)
{
}

bool CObjectResourceGatherer::CollectObjects(CWorldNode* pNode, TObjectMap& Objects, const char* pszPrefab,
	const LTRigidTransform& Transform, bool bIncludePrefabs, HCLASSMODULE hModule,
	const char* pszArea, SResourceAreas& Areas)
{
	if (!pNode)
		return true;

	const char* pszChildArea = pszArea;
	const uint32 nNodeType = pNode->GetType();
	if (nNodeType == Node_Object)
	{
		if (!LTStrICmp(pNode->GetClassName(), "ObjectResourceArea"))
			pszChildArea = pNode->GetName();
		else
		{
			SObject* pObject = new SObject;
			if (!pObject)
				return false;

			pObject->m_sPrefabName = pszPrefab;
			pObject->m_PrefabTransform = Transform;
			pObject->m_pNode = pNode->AsObject();
			if (pObject->m_sPrefabName.empty())
				pObject->m_sName = pNode->GetName();
			else
			{
				pObject->m_sName = pObject->m_sPrefabName;
				pObject->m_sName += '.';
				pObject->m_sName += pNode->GetName();
			}

			Objects.insert(TObjectMap::value_type(pObject->m_sName.c_str(), pObject));

			if (pszArea)
				Areas.MapObjectToArea(pObject->m_sName.c_str(), pszArea);
		}
	}
	else if (nNodeType == Node_PrefabRef && bIncludePrefabs)
	{
		const LTVector vPos = pNode->GetPos();
		const LTVector vAngles = pNode->GetOr();
		const LTRotation Rotation(vAngles.x, vAngles.y, vAngles.z);
		const LTRigidTransform LocalTransform(vPos, Rotation);
		const LTRigidTransform PrefabTransform = Transform * LocalTransform;

		std::string sName(pszPrefab);
		if (!sName.empty())
			sName += '.';
		sName += pNode->GetName();
		CWorldNode* pPrefabRoot = const_cast<CWorldNode*>(static_cast<CPrefabRef*>(pNode)->GetPrefabTree());
		if (!CollectObjects(pPrefabRoot, Objects, sName.c_str(), PrefabTransform, bIncludePrefabs, hModule, pszArea, Areas))
			return false;
	}

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);
		if (!CollectObjects(pChild, Objects, pszPrefab, Transform, bIncludePrefabs, hModule, pszChildArea, Areas))
			return false;
	}
	return true;
}

void* cb_GetFunctionPointer(HCLASSMODULE hClassModule, const char* pszName);

bool CObjectResourceGatherer::Gather(CWorldNode* pRoot, HCLASSMODULE hModule, CStreamingBuilder* pBuilder,
	bool bIncludePrefabs, const char* pszWorldName)
{
	if (!pRoot || !hModule || !pBuilder || !pBuilder->GetData())
		return false;

	m_pBuilder = pBuilder;
	m_hClassModule = hModule;
	m_bIncludePrefabs = bIncludePrefabs;
	m_sWorldName = pszWorldName;
	SResourceAreas Areas;
	if (!Areas.CollectAreas(pRoot, this))
		return false;
	m_pAreas = &Areas;
	if (!CollectObjects(pRoot, m_Objects, "", LTRigidTransform::GetIdentity(), bIncludePrefabs, hModule, NULL, Areas))
	{
		Reset();
		return false;
	}

	TGatherFn pPreObjects = reinterpret_cast<TGatherFn>(cb_GetFunctionPointer(hModule, "GatherResourcesPreObjects"));
	if (pPreObjects)
		pPreObjects(this);

	for (TObjectMap::iterator iObject = m_Objects.begin(); iObject != m_Objects.end(); ++iObject)
	{
		SObject* pObject = iObject->second;
		ClassDef* pClass = cb_FindClass(hModule, pObject->m_pNode->GetClassName());
		if (pClass && pClass->m_GatherResourcesFn)
		{
			m_pCurrentObject = pObject->m_pNode;
			pClass->m_GatherResourcesFn(pObject->m_sName.c_str(), this);
			m_pCurrentObject = NULL;
		}
	}
	TGatherFn pPostObjects = reinterpret_cast<TGatherFn>(cb_GetFunctionPointer(hModule, "GatherResourcesPostObjects"));
	if (pPostObjects)
		pPostObjects(this);
	m_hClassModule = NULL;
	m_pBuilder = NULL;
	m_pAreas = NULL;
	m_pCurrentObject = NULL;
	m_Objects.ClearObjects();
	return true;
}

CObjectResourceGatherer::TObjectMap::~TObjectMap()
{
	ClearObjects();
}


















































































CStreamingRegion* CObjectResourceGatherer::FindRegion(const char* pszRegion)
{
	if (!pszRegion)
		return &m_pBuilder->GetData()->m_GlobalRegion;

	const uint32 nRegions = m_pBuilder->GetData()->m_Regions.GetSize();
	for (uint32 nRegion = 0; nRegion < nRegions; ++nRegion)
	{
		const std::string& sName = m_pBuilder->GetData()->m_Regions.Get(nRegion)->m_sName;
		if (!LTStrICmp(pszRegion, sName.c_str()))
			return m_pBuilder->GetData()->m_Regions.Get(nRegion);
	}
	return NULL;
}
