#ifndef __STREAMINGBUILDER_H__
#define __STREAMINGBUILDER_H__

#include "objectresourcegatherer.h"
#include <vector>

class CEditBrush;
class CEditRegion;
class CEditPoly;
class CPreSectorList;
class CSector;
class CStreamingData;
class CStreamingTreeLink;

class IStreamingResourceSource
{
public:
	virtual ~IStreamingResourceSource() {}
	virtual void Report(int32 nSeverity, const char* pszName, uint32 nSourceID, const char* pszMessage) = 0;
	// Transfers ownership of the dependency strings to the builder.
	virtual void GetDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies) = 0;
	virtual bool GetFullPath(const char* pszResource, std::string& sPath) = 0;
	virtual bool GetSurfaceType(const char* pszResource, uint32& nSurface) = 0;
};

class CStreamingBuilder
{
public:
	CStreamingBuilder();
	~CStreamingBuilder();
	CStreamingData* GetData() const { return m_pData; }
	CObjectResourceArea* CreateResourceArea(CWorldNode& Node, CWorldNode* pPrefab = NULL);

	CStreamingData* Build(CWorldNode* pRoot, bool bIncludePrefabs, const char* pszWorldName,
		HCLASSMODULE hModule, const CPreSectorList* pVisibility, const LTVector& vWorldOffset,
		IStreamingResourceSource& Source);

	bool RemoveStreamingObjects(CEditRegion& Region, CWorldNode& RootNode);
	bool IsWorldModelClass(const char* pszClass, HCLASSMODULE hModule);

private:
	friend class CObjectResourceGatherer;

	struct SResourceInfo
	{
		SResourceInfo();
		~SResourceInfo();

		std::string m_sName;
		uint32 m_nSize;
		CMoArray<std::string*> m_Dependencies;
	};
	typedef std::vector<const SResourceInfo*> TResourceStack;
	typedef stdext::hash_map<const char*, SResourceInfo*, SResourceNameCompare> TResourceMap;

	bool CollectRegions(CWorldNode* pNode, CStreamingRegion* pRegion, CLinkingRegion* pLink,
		CWorldNode* pPrefab, const LTMatrix& Transform, bool bIncludePrefabs, bool& bFoundStreamingInfo);
	void RemoveStreamingNodes(CEditRegion& Region, CWorldNode* pNode,
		CMoArray<CWorldNode*>& InfoObjects);
	bool BuildData(CWorldNode* pRoot, bool bIncludePrefabs, const char* pszWorldName,
		HCLASSMODULE hModule, const CPreSectorList* pVisibility);
	CStreamingRegion* CreateStreamingRegion(CWorldNode& Node, CWorldNode* pPrefab);
	CLinkingRegion* CreateLinkingRegion(CWorldNode& Node, CWorldNode* pPrefab);
	CConvexRegion* CreateConvexRegion(CEditBrush* pBrush, CWorldNode* pPrefab, const LTMatrix& Transform);
	bool ValidateRegions();
	bool RemoveEmptyRegions();
	bool ResolveLinks();
	bool BuildTree();
	CStreamingTreeNode* BuildStreamingTree(const CMoArray<CStreamingTreeLink*>& Links);
	bool IsStreamableResource(const char* pszName);
	uint8 IsSkyPortal(CWorldNode& Node, CWorldNode* pPrefab);
	void CollectBrushResources(CWorldNode* pNode, CWorldNode* pPrefab, const LTMatrix& Transform,
		bool bIncludePrefabs, HCLASSMODULE hModule);
	bool IsRenderableBrush(CEditBrush& Brush);
	bool IsResourceObjectClass(const char* pszClass, HCLASSMODULE hModule);
	void ExpandWorldModelBounds(CWorldNode* pNode, LTRect3f& Bounds,
		const LTRigidTransform& Transform, bool bIncludePrefabs, HCLASSMODULE hModule);
	void AddPolyResource(CEditPoly* pPoly, const LTMatrix& Transform, bool bMaterial, uint8 bSky);
	void AddBrushResources(CWorldNode* pNode, CStreamingRegion* pRegion, bool bIncludePrefabs, HCLASSMODULE hModule);
	void AddWorldMeshResources(const char* pszWorldName);
	void AddWorldSoundResources(const char* pszWorldName);
	CStreamingRegion* FindAssetSection(const char* pszLine, uint32 nLine);
	void ReadAssetList(const char* pszWorldName);
	bool IsGlobalAsset(const char* pszAsset);
	void PromoteGlobalAssets();
	void RemoveGlobalAssetsFromRegions();
	void AssignSectors(const CPreSectorList& Visibility);

	uint32 GetResourceSize(const char* pszResource);
	bool GetResourceDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies);
	SResourceInfo* FindResource(const char* pszResource);
	bool AddResource(CStreamingRegion* pRegion, const char* pszResource, uint32 nReferences,
		bool bDependencies);
	bool AddResourceDependencies(CStreamingRegion* pRegion, const SResourceInfo& Resource,
		uint8 nReferences, TResourceStack& ResourceStack);
	void ClearResourceCache();
	void Report(uint32 nSeverity, CWorldNode& Node, CWorldNode* pPrefab, const char* pszMessage, ...);
	void Report(uint32 nSeverity, const CSector& Sector, const char* pszMessage, ...);
	void Report(uint32 nSeverity, const CConvexRegion& Region, const char* pszMessage, ...);
	void Report(uint32 nSeverity, const char* pszMessage, ...);
	void Report(uint32 nSeverity, const CStreamingRegion& Region, const char* pszMessage, ...);
	void Report(uint32 nSeverity, const CLinkingRegion& Link, const char* pszMessage, ...);
	void Report(uint32 nSeverity, const CObjectResourceArea& Area, const char* pszMessage, ...);

	void ReportObjectResource(uint32 nSeverity, const char* pszName,
		uint32 nSourceID, const char* pszMessage, va_list Args);

	TResourceMap m_ResourceCache;
	LTVector m_vWorldOffset;
	CStreamingData* m_pData;
	IStreamingResourceSource* m_pSource;
};

#endif
