#ifndef __OBJECTRESOURCEGATHERER_H__
#define __OBJECTRESOURCEGATHERER_H__

#include "streamingregion.h"
#include "lttransform.h"
#include "iobjectresourcegatherer.h"
#include "classbind.h"
#include <stdarg.h>

class CWorldNode;
class CBaseProp;
class CStreamingBuilder;

class CObjectResourceArea
{
public:
	CObjectResourceArea();
	virtual ~CObjectResourceArea();

	bool HasDimensions() const;
	bool IsValid() const;

	std::string m_sName;
	uint32 m_nSourceID;
	LTRigidTransform m_Transform;
	bool m_bGlobal;
	LTVector m_vDims;
	CMoArray<CStreamingRegion*> m_StreamingRegions;
};

class CObjectResourceGatherer : public IObjectResourceGatherer
{
public:
	typedef void (*TGatherFn)(IObjectResourceGatherer*);

	CObjectResourceGatherer();
	virtual ~CObjectResourceGatherer();

	bool Gather(CWorldNode* pRoot, HCLASSMODULE hModule, CStreamingBuilder* pBuilder,
		bool bIncludePrefabs, const char* pszWorldName);

	virtual const char* GetWorldName();
	virtual uint32 GetNumRegions();
	virtual const char* GetRegionName(uint32 nRegion);
	virtual bool DoesRegionHaveSkyPortal(const char* pszRegion);
	virtual uint32 GetNumRegionSurfaceTypes(const char* pszRegion);
	virtual uint32 GetRegionSurfaceType(const char* pszRegion, uint32 nIndex);

	virtual bool ContainedByResourceArea(const char* pszObject);
	virtual const char* GetResourceAreaName(const char* pszObject);
	virtual bool GetResourceAreaIsGlobal(const char* pszObject);
	virtual bool ResourceAreaHasDimensions(const char* pszObject);
	virtual void GetResourceAreaDimensions(const char* pszObject, LTRect3f& rDims);
	virtual uint32 GetNumResourceAreaRegions(const char* pszObject);
	virtual const char* GetResourceAreaRegionName(const char* pszObject, uint32 nRegion);
	virtual void WarningMsg(const char* pszError, ...);
	virtual void ErrorMsg(const char* pszError, ...);

	virtual bool AddResourceToRegion(const char* pszResource, const char* pszRegion);
	virtual bool AddWorldModelToRegion(const char* pszWorldModel, const char* pszRegion);
	virtual bool AddResourceToOBB(const char* pszResource, const LTRigidTransform& tCenter,
		const LTVector& vHalfDims);
	virtual bool AddResourceToAABB(const char* pszResource, const LTRect3f& rAABB);
	virtual bool AddWorldModelToAABB(const char* pszWorldModel, const LTRect3f& rAABB);
	virtual LTRigidTransform GetTransform(const char* pszObject);
	virtual LTRigidTransform GetPrefabTransform(const char* pszObject);
	virtual bool GetWorldModelAABB(const char* pszWorldModel, LTRect3f& rRect);

	virtual bool GetPropBool(const char* pszObject, const char* pszProp, bool bDefault);
	virtual int32 GetPropLongInt(const char* pszObject, const char* pszProp, int32 nDefault);
	virtual float GetPropReal(const char* pszObject, const char* pszProp, float fDefault);
	virtual LTVector GetPropVector(const char* pszObject, const char* pszProp, const LTVector& vDefault);
	virtual bool GetPropString(const char* pszObject, const char* pszProp, char* pszBuffer,
		uint32 nBuffSize, const char* pszDefault);
	virtual bool GetPropCommand(const char* pszObject, const char* pszProp, char* pszBuffer,
		uint32 nBuffSize, const char* pszDefault);
	virtual const char* GetObjectClass(const char* pszObject);
	virtual uint32 GetObjectsOfClass(const char* pszClass, const char** pszOutObjectList,
		uint32 nObjectListSize, uint32* pnTotalObjectsOfClass);
	virtual bool DoesObjectExist(const char* pszObject);
	virtual bool DoesPropExist(const char* pszObject, const char* pszProp);
	virtual bool GetPropStringID(const char* pszObject, const char* pszProp, char* pszBuffer,
		uint32 nBuffSize, const char* pszDefault);

private:
	struct SObject
	{
		SObject();

		std::string m_sName;
		LTRigidTransform m_PrefabTransform;
		std::string m_sPrefabName;
		CWorldNode* m_pNode;
		bool m_bReserved;
	};

	struct TObjectMap : stdext::hash_map<const char*, SObject*, SResourceNameCompare>
	{
		~TObjectMap();
		bool ClearObjects();
	};
	typedef stdext::hash_map<const char*, CObjectResourceArea*, SResourceNameCompare> TAreaMap;

	struct SResourceAreaMaps
	{
		SResourceAreaMaps();
		~SResourceAreaMaps();
		void Clear();

		TAreaMap m_Areas;
		TAreaMap m_ObjectAreas;
	};

	struct SResourceAreas
	{
		SResourceAreas();
		virtual ~SResourceAreas();
		bool CollectAreas(CWorldNode* pRoot, CObjectResourceGatherer* pGatherer);
		bool CollectAreas(TAreaMap& Areas, CWorldNode* pNode, CWorldNode* pPrefab);
		CObjectResourceArea* FindArea(const char* pszObject) const;
		void MapObjectToArea(const char* pszObject, const char* pszArea);

		CObjectResourceGatherer* m_pGatherer;
		CStreamingBuilder* m_pBuilder;
		SResourceAreaMaps m_Maps;
	};

	static bool CollectObjects(CWorldNode* pNode, TObjectMap& Objects, const char* pszPrefab,
		const LTRigidTransform& Transform, bool bIncludePrefabs, HCLASSMODULE hModule,
		const char* pszArea, SResourceAreas& Areas);
	SObject* FindObject(const char* pszObject) const;
	CBaseProp* FindProperty(const char* pszObject, const char* pszProp) const;
	CBaseProp* FindProperty(const char* pszObject, const char* pszProp, uint32 nType) const;
	CStreamingRegion* FindRegion(const char* pszRegion);
	bool Reset();

	CWorldNode* m_pCurrentObject;
	HCLASSMODULE m_hClassModule;
	std::string m_sWorldName;
	TObjectMap m_Objects;
	CStreamingBuilder* m_pBuilder;
	bool m_bIncludePrefabs;
	SResourceAreas* m_pAreas;
};

#endif
