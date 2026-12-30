// WorldPacker processing pipeline.
//------------------------------------------------------------------

#include "bdefs.h"
#include "threads.h"
#include <time.h>
#include "brushtoworld.h"
#include "bspgen.h"
#include "gettextureflags.h"
#include "world_tree.h"
#include "packerfactory.h"
#include "editregion.h"
#include "node_ops.h"
#define PROCESSING_BSP_LIFECYCLE
#include "processing.h"
#undef PROCESSING_BSP_LIFECYCLE
#include "preworld.h"
#include "findworldmodel.h"
#include "createdecals.h"
#include "convertkeydata.h"
#include "convertscatter.h"
#include "CenterWorldAroundOrigin.h"
#include "ltassert.h"
#include "iltoutstream.h"
#include "ltoutendianconverter.h"
#include "ltoutnullconverter.h"
#include "SectorVisBuilder.h"
#include "SectorVisGeometry.h"
#include "SectorTreeNode.h"
#include <stdarg.h>
CProcessorGlobs* g_pGlobs = NULL;

// Shared task scope used by the FEAR packers.
class CPackerTask
{
public:
	CPackerTask(const char* pszName, bool bSetTask = true);
	~CPackerTask();

private:
	std::string m_sName;
	uint32 m_nStartTime;
};

static void DisplayPrefabInstantiationError(const char* pszMessage)
{
	ReportError("%s", pszMessage);
}

static void ShowStatusText(DWORD startTime, DWORD endTime)
{
	ReportMessage("Done in %.2f minutes", (float)(endTime - startTime) / 1000.0f / 60.0f);
	ReportMessage("");
	ReportMessage("Number of input polies: %d", g_pGlobs->m_nInputPolies);
	ReportMessage("Number of input vertices: %d", g_pGlobs->m_nInputVertices);
	ReportMessage("");
	ReportMessage("Number of output polies: %d", g_pGlobs->m_nOutputPolies);
	ReportMessage("Number of output vertices: %d", g_pGlobs->m_nOutputVertices);
	ReportMessage("Tree depth: %d", g_pGlobs->m_TreeDepth);
	ReportMessage("");
	ReportMessage("Number of objects: %d", g_pGlobs->m_nInputObjects);
	ReportMessage("");
}






void InitProcessOptions(CProcessorGlobs* pGlobs, const char*)
{
	ASSERT(pGlobs);

	pGlobs->m_bCreateObjectFile = false;
	pGlobs->m_bIgnoreHidden = false;
	pGlobs->m_bIgnoreFrozen = false;
	pGlobs->m_bObjectsOnly = false;
	pGlobs->m_bSplitMeshes = false;
	pGlobs->m_bCenterWorldAroundOrigin = true;
	pGlobs->m_bOptimizeVertices = true;
	pGlobs->m_bSaveRawNavMesh = false;
	LTStrCpy(pGlobs->m_ProjectDir, ".", sizeof(pGlobs->m_ProjectDir));
}

static void RecurseAndDisconnectPrefabs(CEditRegion* pRegion, CWorldNode* pRoot)
{
	if (pRoot->GetType() == Node_PrefabRef)
	{
		CPrefabRef* pPrefab = static_cast<CPrefabRef*>(pRoot);
		CWorldNode* pNewRoot = pPrefab->InstantiatePrefab(pRegion, DisplayPrefabInstantiationError, true);
		if (!pNewRoot)
			ReportError("Unable to instantiate prefab %s (%s)", pPrefab->GetName(), pPrefab->GetPrefabFilename());
		else
			no_AttachNode(pRegion, pNewRoot, pRoot);
	}

	for (GPOS pos = pRoot->m_Children.GetHeadPosition(); pos; )
	{
		CWorldNode* pChild = pRoot->m_Children.GetNext(pos);
		RecurseAndDisconnectPrefabs(pRegion, pChild);
	}
}

static void GetWorldStats(CPreMainWorld* pMainWorld)
{
	g_pGlobs->m_nOutputPolies = 0;
	g_pGlobs->m_nOutputVertices = 0;
	g_pGlobs->m_TreeDepth = 0;
	for (uint32 i = 0; i < pMainWorld->m_WorldModels.GetSize(); ++i)
	{
		CPreWorld* pWorld = pMainWorld->m_WorldModels[i];
		if (pWorld->m_WorldInfoFlags & WMDEF_PHYSICSBSP)
		{
			g_pGlobs->m_nOutputPolies += pWorld->m_Polies.GetSize();
			g_pGlobs->m_nOutputVertices += pWorld->m_nPointsSaved;
			g_pGlobs->m_TreeDepth += pWorld->GetTreeDepth();
		}
	}
}

bool ShouldIgnoreNode(const CWorldNode* pNode)
{
	return (g_pGlobs->m_bIgnoreHidden && pNode->IsFlagSet(NODEFLAG_HIDDEN)) ||
	       (g_pGlobs->m_bIgnoreFrozen && pNode->IsFlagSet(NODEFLAG_FROZEN));
}

static void CollectIgnoredNodes(CWorldNode* pNode, CMoArray<CWorldNode*>& nodes)
{
	if (!pNode)
		return;

	if (pNode->GetType() != Node_Null && ShouldIgnoreNode(pNode))
		nodes.Append(pNode);

	for (GPOS pos = pNode->m_Children.GetHeadPosition(); pos; )
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		CollectIgnoredNodes(pChild, nodes);
	}
}

static void RemoveIgnoredNodes(CEditRegion* pRegion)
{
	CMoArray<CWorldNode*> nodes;
	CollectIgnoredNodes(pRegion->GetRootNode(), nodes);
	for (uint32 i = 0; i < nodes.GetSize(); ++i)
		no_DestroyNode(pRegion, nodes[i], FALSE);
}

static void RemoveVisualizationBrushes(CEditRegion* pRegion)
{
	uint32 i = 0;
	while (i < pRegion->m_Brushes.size())
	{
		CEditBrush* pBrush = pRegion->m_Brushes[i];
		CStringProp* pType = static_cast<CStringProp*>(pBrush->GetPropertyList()->GetMatchingProp("Type", LT_PT_STRING));
		if (pType)
		{
			const char* pszType = pType->m_String;
			if (LTStrICmp(pszType, "Visualization") == 0)
				no_DestroyNode(pRegion, pBrush, FALSE);
			else
				++i;
		}
		else
			no_DestroyNode(pRegion, pBrush, FALSE);
	}
}

static bool LoadInputRegionLTA(const char* pszInputFile, CEditRegion* pRegion, LTVector* volatile pWorldOffset)
{
	if (!pRegion)
		return false;

	uint32 nVersion;
	{
		CPackerTask task("Loading World");
		if (pRegion->LoadLTA(pszInputFile, NULL, nVersion) == REGIONLOAD_INVALIDFILE)
		{
			ReportError("The file is corrupt (error code %d).", pRegion->m_LoadErrorCode);
			return false;
		}
	}
	{
		CPackerTask task("Loading Prefabs");
		pRegion->GetPrefabMgr()->SetRootPath(g_pGlobs->m_ProjectDir);
		pRegion->GetPrefabMgr()->BindAllRefs(pRegion->GetRootNode());
	}

	bool bModified;
	pRegion->PostLoadUpdateVersion(nVersion, bModified);
	ReportMessage("Removing hidden and frozen objects");
	if (g_pGlobs->m_bIgnoreFrozen || g_pGlobs->m_bIgnoreHidden)
		RemoveIgnoredNodes(pRegion);

	{
		CPackerTask task("Instantiating Prefabs");
		RecurseAndDisconnectPrefabs(pRegion, pRegion->GetRootNode());
	}
	RemoveVisualizationBrushes(pRegion);

	if (g_pGlobs->m_bCenterWorldAroundOrigin)
	{
		CPackerTask task("Centering World");
		LTVector& vWorldOffset = *pWorldOffset;
		CenterWorldAroundOrigin(*pRegion, vWorldOffset);
		ReportMessage("World offset by (%.2f %.2f %.2f)", vWorldOffset.x, vWorldOffset.y, vWorldOffset.z);
	}
	else
	{
		pWorldOffset->Init();
		ReportWarning("Not offsetting world. This is only recommended for engineering and should not be used for other purposes");
	}

	{
		CPackerTask task("Creating Decal Geometry");
		CreateDecals(pRegion, !g_pGlobs->m_bObjectsOnly);
	}

	g_pGlobs->m_nInputPolies = pRegion->GetTotalNumPolies();
	g_pGlobs->m_nInputVertices = pRegion->GetTotalNumPoints();
	g_pGlobs->m_nInputObjects = pRegion->m_Objects.GetSize();
	pRegion->ClearSelections();
	return true;
}

ILTOutConverter* CreateOutConverter(const char* pszPlatform, ILTOutStream* pStream)
{
	if (LTStrICmp(pszPlatform, "PC") == 0)
		return new LTOutNullConverter(*pStream);
	if (LTStrICmp(pszPlatform, "Xenon") == 0)
		return new LTOutEndianConverter(*pStream);
	return NULL;
}

ILTOutConverter* CreateOutConverter(ILTOutStream* pStream)
{
	return CreateOutConverter("PC", pStream);
}

ILTOutStream* OpenOutMemoryStream(std::vector<uint8>& buffer);

ILTOutConverter* CreateBlindDataConverter(std::vector<uint8>& buffer)
{
	ILTOutStream* pStream = OpenOutMemoryStream(buffer);
	if (!pStream)
		return NULL;
	return CreateOutConverter("PC", pStream);
}

// The project locator owns fifteen strings. The loader reads the game module
// path at 0xC4, and the processing driver uses the project root at 0x38.
class CProjectDirInfo
{
public:
	CProjectDirInfo();
	~CProjectDirInfo();
	bool MakeRelativePath(const char* pszSrc, char* pszDest, uint32 nDestLen) const;

private:
	std::string m_LocatorFields[2];
public:
	std::string m_ProjectDir;
private:
	std::string m_ResourcePaths[4];
public:
	std::string m_GameModulePath;
private:
	std::string m_OtherPaths[7];
};

void* cb_GetFunctionPointer(HCLASSMODULE hClassModule, const char* pszName);

bool LocateProject(const char* pszInputFile, CProjectDirInfo& projectDir, bool bSearchParent);
int cb_LoadModule(const char* pszModule, HCLASSMODULE* phModule, int* pVersion,
                  const char* pszSetup, const char* pszProjectDir);
void cb_UnloadModule(HCLASSMODULE hModule, const char* pszTeardown);
void thd_GetTimeString(char* pszTime);
void thd_GetDateString(char* pszDate);

static bool PackForPlatform(const char* pszPlatform, const char* pszFilename,
                            const CProjectDirInfo& projectDir, CPreMainWorld* pMainWorld,
                            HCLASSMODULE hClassModule)
{
	IWorldPacker* pPacker = CPackerFactory::Create(pszPlatform);
	if (!pPacker)
	{
		ReportError("Unable to find a packer for the %s platform", pszPlatform);
		return false;
	}

	char szTask[128];
	LTSNPrintF(szTask, sizeof(szTask), "Packing For %s", pszPlatform);
	CPackerTask task(szTask);
	bool bSuccess = pPacker->PackWorld(pszFilename, projectDir, pMainWorld, g_pGlobs->m_bObjectsOnly, hClassModule);
	if (!bSuccess)
		ReportError("An error occurred packing the file for the %s platform", pszPlatform);

	delete pPacker;
	return bSuccess;
}

bool CreateWorldTree(WorldTree* pTree, CPreWorld* pWorld, const char* pszInfo);

bool MakeBsp(CPreWorld* pWorld)
{
	CProcessingBspGen bspGen;
	bool bSuccess = bspGen.GenerateBspTree(pWorld);

	for (GPOS pos = pWorld->m_Polies.GetHeadPosition(); pos; )
	{
		CPrePoly* pPoly = pWorld->m_Polies.GetNext(pos);
		for (uint32 i = 0; i < pPoly->NumVerts(); ++i)
			pPoly->Color(i).Init(255.0f, 255.0f, 255.0f);
	}

	return bSuccess;
}

static bool CreateMainWorldTree(WorldTree* pTree, CPreWorld* pWorld, const char* pszInfo)
{
	if (pWorld)
	{
		if (!CreateWorldTree(pTree, pWorld, pszInfo))
			return false;
	}
	else
	{
		LTVector vMin(-100.0f, -100.0f, -100.0f);
		LTVector vMax(100.0f, 100.0f, 100.0f);
		pTree->m_RootNode.TermChildren();
		pTree->m_RootNode.SetBBox(vMin, vMax);
	}
	return true;
}

namespace
{
	struct CStandardNormalKey : SNormalKey
	{
		explicit CStandardNormalKey(const LTVector& normal);
	};
}

static bool AddStandardNormals(std::vector<CPrePlane*>& planes, TPhysicalNormalMap& normals)
{
	const float diagonal = 1.41421354f;
	LTVector directions[18];

	directions[0].z = 1.0f;
	directions[1].z = -1.0f;
	directions[2].y = 1.0f;
	directions[3].y = -1.0f;
	directions[4].x = 1.0f;
	directions[5].x = -1.0f;
	directions[0].x = 0.0f;
	directions[0].y = 0.0f;
	directions[1].x = 0.0f;
	directions[1].y = 0.0f;
	directions[2].x = 0.0f;
	directions[2].z = 0.0f;
	directions[3].x = 0.0f;
	directions[3].z = 0.0f;
	directions[4].y = 0.0f;
	directions[4].z = 0.0f;
	directions[5].y = 0.0f;
	directions[5].z = 0.0f;
	directions[6].Init(0, diagonal, diagonal);
	directions[7].Init(0, diagonal, -diagonal);
	directions[8].Init(0, -diagonal, -diagonal);
	directions[9].Init(0, -diagonal, diagonal);
	directions[10].Init(diagonal, 0, diagonal);
	directions[11].Init(diagonal, 0, -diagonal);
	directions[12].Init(-diagonal, 0, -diagonal);
	directions[13].Init(-diagonal, 0, diagonal);
	directions[14].Init(diagonal, diagonal, 0);
	directions[15].Init(diagonal, -diagonal, 0);
	directions[16].Init(-diagonal, -diagonal, 0);
	directions[17].Init(-diagonal, diagonal, 0);

	for (uint32 i = 0; i < LTARRAYSIZE(directions); ++i)
	{
		CPrePlane* pPlane = new CPrePlane(directions[i]);
		if (!pPlane)
			return false;
		CStandardNormalKey key(directions[i]);
		normals[key] = pPlane;
		planes.push_back(pPlane);
	}

	return true;
}

namespace
{
	CStandardNormalKey::CStandardNormalKey(const LTVector& normal) : SNormalKey(normal)
	{
	}
}

bool COcclusionGroupTable::Load(HCLASSMODULE hClassModule)
{
	m_nGroups = 0;
	if (!hClassModule)
		return false;

	typedef void (*TGetOcclusionInfo)(SOcclusionGroup*, uint32*, uint32, uint32);
	TGetOcclusionInfo pfnGetOcclusionInfo = reinterpret_cast<TGetOcclusionInfo>(
		cb_GetFunctionPointer(hClassModule, "DEditGetOcclusionInfo"));
	if (pfnGetOcclusionInfo)
	{
		pfnGetOcclusionInfo(m_Groups, &m_nGroups, LTARRAYSIZE(m_Groups), sizeof(m_Groups[0].m_Name));
		return true;
	}
	return false;
}

uint32 COcclusionGroupTable::FindGroup(const char* pszName) const
{
	bool bFound = false;
	uint32 nResult = 255;
	if (pszName)
	{
		for (uint32 i = 0; i < m_nGroups && !bFound; ++i)
		{
			if (LTStrCmp(m_Groups[i].m_Name, pszName) == 0)
			{
				nResult = i;
				bFound = true;
			}
		}
	}
	return nResult;
}

bool ExtractPhysicsShapes(CEditRegion* pRegion, CMoArray<CWorldModelDef*>& models);
bool CreatePhysicsBSP(CEditRegion*, CWorldModelDef* pModel, CPreWorld* pWorld,
                                          bool bMainWorld, TPhysicalNormalMap& normals, COcclusionGroupTable* pGroups);

static bool BuildMainWorldTree(CPreMainWorld* pWorld, CEditRegion* pRegion)
{
	CPreWorld* pPhysicsWorld = pWorld->GetMainWorldBSP();
	return CreateMainWorldTree(&pWorld->m_WorldTree, pPhysicsWorld, pRegion->m_pInfoString);
}

static void ActivateBSPTask(const char* pszWorldName)
{
	char szTask[512];
	LTSNPrintF(szTask, sizeof(szTask), "%s BSP", pszWorldName);
	ActivateSubTask(szTask);
}

struct SImportWorldArg
 { CPreMainWorld* m_pWorld; };

static bool ImportGeometry(CEditRegion* pRegion, SImportWorldArg worldArg, HCLASSMODULE hClassModule)
{
	CPreMainWorld* pMainWorld = worldArg.m_pWorld;
	CMoArray<CWorldModelDef*> models;


	if (!FindWorldModels(pRegion, hClassModule, models, pMainWorld->m_WorldModelNames))
		return false;

	if (!models.GetSize())
	{
		ReportError("A level must have at least one world model in order to process");
		return false;
	}

	pMainWorld->SortWorldModelNames();
	{
		CPackerTask task("Extracting Physics Shapes");
		if (!ExtractPhysicsShapes(pRegion, models))
			return false;
	}

	COcclusionGroupTable* pGroups = new COcclusionGroupTable;
	pGroups->Load(hClassModule);
	{
		CPackerTask task("Creating Physics BSPs", false);
		TPhysicalNormalMap normals;
		if (!AddStandardNormals(pMainWorld->m_PhysicalNormals, normals))
		{
			ReportError("Unable to add the standard normals to the global plane map");
			return false;
		}

		for (uint32 i = 0; i < models.GetSize(); ++i)
		{
			CWorldModelDef* pModel = models[i];
			CPreWorld* pWorld = new CPreWorld(pMainWorld);
			pMainWorld->m_WorldModels.Append(pWorld);
			pWorld->m_PhysicsShapeList = pModel->m_PhysicsShapeList;
			const char* pszModelName = pModel->m_WorldName;
			pWorld->m_WorldInfoFlags = pModel->m_WorldInfoFlags;
			LTStrCpy(pWorld->m_WorldName, pszModelName, sizeof(pWorld->m_WorldName));

			ActivateBSPTask(pszModelName);



			const bool bMainWorld = pModel->m_WorldInfoFlags & WMDEF_PHYSICSBSP;
			g_pGlobs->m_bMakingWorldModel = !bMainWorld;
			if (!CreatePhysicsBSP(pRegion, pModel, pWorld, bMainWorld, normals, pGroups))
			{
				delete pGroups;
				return false;
			}
		}

		ReportMessage("Generated %d unique planes for the world and world models", normals.size());
		g_pGlobs->m_bMakingWorldModel = false;
	}
	delete pGroups;

	{
		CPackerTask task("Creating World Tree");
		if (!BuildMainWorldTree(pMainWorld, pRegion))
		{
			ReportError("Error creating world tree!");
			return false;
		}
		ReportMessage("WorldTree nodes: %d", pMainWorld->m_WorldTree.m_nNodes);
		ReportMessage("WorldTree depth: %d", pMainWorld->m_WorldTree.m_nDepth);
		ReportMessage("WorldTree root size: %.2f", pMainWorld->m_WorldTree.m_RootNode.m_MinSize);
	}


	{
		CPackerTask task("Applying Textures");
		GetTextureFlags(pMainWorld);
		pMainWorld->MinimizeSurfaceTCoords();
	}

	GetWorldStats(pMainWorld);
	return true;
}
























bool ApplyShadowOverrides(CEditRegion* pRegion, HCLASSMODULE hClassModule);
bool FillInGroupObjects(CEditRegion* pRegion, HCLASSMODULE hClassModule);
bool ConvertAINodes(CPreMainWorld* pWorld, CEditRegion* pRegion);
static void ReportVisibilityMessage(uint32 nSeverity, const CSector* pSector, const char* pszMessage, void* pUserData);

static bool BuildVisibility(CEditRegion* pRegion, CPreMainWorld* pWorld)
{
	if (!pWorld || !pRegion)
		return false;

	ActivateTask("Visibility");
	CPackerTask task("Creating Visibility");
	CSectorVisBuilder builder;
	pWorld->m_pSectorTree = builder.Build(pRegion->GetRootNode(), false, false, ReportVisibilityMessage, NULL);
	builder.RemoveSectorBrushes(pRegion, pRegion->GetRootNode());

	if (!pWorld->m_pSectorTree)
	{
		ReportError("Error building visibility");
		return false;
	}

	ReportMessage("Visibility successfully compiled.");
	ReportMessage("Sectors: %d", pWorld->m_pSectorTree->m_Sectors.GetSize());
	ReportMessage("Portals: %d", pWorld->m_pSectorTree->m_Portals.GetSize());
	if (pWorld->m_pSectorTree->m_pTree)
		ReportMessage("Sector Tree Depth: %d", pWorld->m_pSectorTree->m_pTree->GetDepth());

	return true;
}

static void ReportVisibilityMessage(uint32 nSeverity, const CSector* pSector, const char* pszMessage, void* pUserData)
{
	char szMessage[512];
	if (pSector)
		LTSNPrintF(szMessage, sizeof(szMessage), "Sector %s: %s", pSector->m_sName.c_str(), pszMessage);
	else
		LTStrCpy(szMessage, pszMessage, sizeof(szMessage));

	if (nSeverity == 1)
		ReportWarning(szMessage);
	else
		ReportError(szMessage);
}

class IGameWorldPacker
{
public:
	enum ESeverity { eMessage, eWarning, eError, eDebugMessage };
	typedef void (*TErrorCallback)(ESeverity eSeverity, const char* pszFormat, ...);

	virtual ~IGameWorldPacker() {}
	virtual bool NavMeshProcess(const uint8* pRawMesh, ILTOutConverter& out, const LTVector& vWorldOffset,
	                            TErrorCallback pfnReport) = 0;
};

static void ReportNavMeshMessage(IGameWorldPacker::ESeverity nSeverity, const char* pszFormat, ...)
{
	char szMessage[512];
	va_list args;
	va_start(args, pszFormat);
	LTVSNPrintF(szMessage, sizeof(szMessage), pszFormat, args);
	va_end(args);

	switch (nSeverity)
	{
		case 0: ReportMessage(szMessage); break;
		case 1: ReportWarning(szMessage); break;
		case 2: ReportError(szMessage); break;
		case 3: ReportVerbose(szMessage); break;
	}
}

// Included here and not at the top: from there it changes the register order of ImportGeometry
#include "AINavMeshBuilder.h"

void ReleaseOutConverter(ILTOutConverter*& pOut);
static bool BuildAINavMesh(CEditRegion* pRegion, CPreMainWorld* pWorld, HCLASSMODULE hClassModule, const LTVector& vOffset)
{
	if (!pWorld || !pRegion || !hClassModule)
		return false;

	ActivateTask("AINavMesh");
	CPackerTask task("Building AINavMesh");
	CAINavMeshBuilder builder;
	CNavMeshData* pData = builder.Collect(pRegion, vOffset);
	if (!pData)
		goto FinishedNavMesh;

	{
		ILTOutConverter* pOut;
		if (g_pGlobs && g_pGlobs->m_bSaveRawNavMesh)
		{
			std::vector<uint8> rawMesh;
			pOut = CreateBlindDataConverter(rawMesh);
			if (!pOut)
				return false;
			*pOut << uint32(0);
			if (!pData->Save(pOut))
				return false;
			ReleaseOutConverter(pOut);
			if (!pData->AddBlindData(pWorld, rawMesh))
				return false;
			ReportMessage("\nAINavMesh successfully compiled.");
			pData->ReportStats();
		}
		else
		{
			typedef IGameWorldPacker* (*TGetGameWorldPacker)();
			TGetGameWorldPacker pfnGetPacker = reinterpret_cast<TGetGameWorldPacker>(
				cb_GetFunctionPointer(hClassModule, "GetIGameWorldPacker"));
			if (!pfnGetPacker)
			{
				ReportError("\nFailed to locate 'GetIGameWorldPacker' export function");
				return false;
			}

			IGameWorldPacker* pGamePacker = pfnGetPacker();
			if (!pGamePacker)
			{
				ReportError("\nFailed to acquire 'IGameWorldPacker' interface");
				return false;
			}

			std::vector<uint8> rawMesh;
			ILTOutStream* pStream = OpenOutMemoryStream(rawMesh);
			if (!pStream)
				return false;
			pOut = CreateOutConverter("PC", pStream);
			if (!pData->Save(pOut))
				return false;
			ReleaseOutConverter(pOut);

			std::vector<uint8> packedMesh;
			pOut = CreateBlindDataConverter(packedMesh);
			if (!pOut)
				return false;
			*pOut << uint32(1);
			if (!pGamePacker->NavMeshProcess(&rawMesh.front(), *pOut, pWorld->m_vWorldOffset, ReportNavMeshMessage))
				return false;
			ReleaseOutConverter(pOut);
			if (!pData->AddBlindData(pWorld, packedMesh))
				return false;

			ReportMessage("\nAINavMesh successfully compiled.");
			pData->ReportStats();
		}
	}

FinishedNavMesh:
	return true;
}

void ReleaseOutConverter(ILTOutConverter*& pOut)
{
	if (pOut)
	{
		pOut->Release();
		pOut = NULL;
	}
}

bool BuildStreamingTree(const char* pszRelativePath, CPreMainWorld* pWorld, CEditRegion* pRegion, HCLASSMODULE hClassModule);
void RemoveEditorObjects(CEditRegion* pRegion);
bool ConvertShatter(CPreMainWorld* pWorld);
void RemovePhysicsShapeObjects(CMoArray<CBaseEditObj*>& objects);

static HCLASSMODULE LoadGameModule(const CProjectDirInfo& projectDir);
static void UnloadGameModule(HCLASSMODULE& hModule);

bool DoProcessing(const char* pszInputFile, CProcessorGlobs* pGlobs)
{
	CPreMainWorld world;
	CEditRegion* pRegion = NULL;
	HCLASSMODULE hClassModule = NULL;
	g_pGlobs = pGlobs;
	g_pGlobs->m_bMakingWorldModel = false;
	ActivateTask("Initializing");

	CProjectDirInfo projectDir;
	if (!LocateProject(pszInputFile, projectDir, true))
	{
		ReportError("Unable to find a project locator file for the resource %s. Packing failed", pszInputFile);
		return false;
	}

	LTStrCpy(g_pGlobs->m_ProjectDir, projectDir.m_ProjectDir.c_str(), sizeof(g_pGlobs->m_ProjectDir));
	const char* pszProjectDir = g_pGlobs->m_ProjectDir;
	uint32 nLength = pszProjectDir ? strlen(pszProjectDir) : 0;
	if ((nLength > 0 && g_pGlobs->m_ProjectDir[nLength - 1] == '\\') ||
	    reinterpret_cast<char*>(g_pGlobs)[nLength] == '/')
		g_pGlobs->m_ProjectDir[nLength - 1] = '\0';

	DWORD startTime = clock();
	ReportMessage("Processing %s", pszInputFile);
	ReportMessage("");

	char szTime[128], szDate[128];
	thd_GetTimeString(szTime);
	thd_GetDateString(szDate);
	ReportMessage("Date: %s, Time: %s", szDate, szTime);

	pRegion = new CEditRegion;
	CStringHolder stringHolder;
	pRegion->m_pStringHolder = &stringHolder;

	if (!LoadInputRegionLTA(pszInputFile, pRegion, &world.m_vWorldOffset))
		goto Failed;

	hClassModule = LoadGameModule(projectDir);
	if (!hClassModule)
		goto Failed;

	{
		CPackerTask task("Applying Shadow Overrides");
		if (!ApplyShadowOverrides(pRegion, hClassModule))
			goto Failed;
	}
	{
		CPackerTask task("Filling in Group Objects");
		FillInGroupObjects(pRegion, hClassModule);
	}
	{
		CPackerTask task("Converting Key Data");
		if (!ConvertKeyData(pRegion, &world))
			goto Failed;
	}
	{
		CPackerTask task("Converting AI Nodes");
		ConvertAINodes(&world, pRegion);
	}

	if (!BuildAINavMesh(pRegion, &world, hClassModule, world.m_vWorldOffset))
		goto Failed;

	if (!g_pGlobs->m_bObjectsOnly)
	{
		if (!BuildVisibility(pRegion, &world))
			goto Failed;
		char szRelativePath[MAX_PATH];
		projectDir.MakeRelativePath(pszInputFile, szRelativePath, sizeof(szRelativePath));
		if (!BuildStreamingTree(szRelativePath, &world, pRegion, hClassModule))
			goto Failed;

		RemoveEditorObjects(pRegion);
		CopyObjectList(pRegion->m_Objects, world.m_Objects);
		world.TermGeometry();

		ActivateTask("Import Geometry");
		SImportWorldArg worldArg = { &world };
		if (!ImportGeometry(pRegion, worldArg, hClassModule))
			goto Failed;

		world.RemoveAllUnusedGeometry();
		world.UpdateBoundingBox();
		if (!ConvertShatter(&world))
			goto Failed;
		if (!ConvertScatter(&world))
			goto Failed;
	}
	else
	{
		RemoveEditorObjects(pRegion);
		CopyObjectList(pRegion->m_Objects, world.m_Objects);
	}
	RemovePhysicsShapeObjects(world.m_Objects);
	ActivateTask("Packing");
	if (!PackForPlatform("PC", pszInputFile, projectDir, &world, hClassModule))
		goto Failed;

	GetWorldStats(&world);
	{
		DWORD endTime = clock();
		ReportMessage("");
		ReportMessage("-------------------");
		ShowStatusText(startTime, endTime);
	}
	pRegion->Term();
	delete pRegion;
	UnloadGameModule(hClassModule);
	return true;

Failed:
	pRegion->Term();
	delete pRegion;
	UnloadGameModule(hClassModule);

	return false;
}

static void UnloadGameModule(HCLASSMODULE& hModule)
{
	if (hModule)
	{
		cb_UnloadModule(hModule, "DEditUnloadModule");
		hModule = NULL;
	}
}

static HCLASSMODULE LoadGameModule(const CProjectDirInfo& projectDir)
{
	CPackerTask task("Loading Game Server");
	HCLASSMODULE hModule;
	int nVersion = 0;
	const char* pszModule = projectDir.m_GameModulePath.c_str();
	if (cb_LoadModule(pszModule, &hModule, &nVersion,
	                  "DEditLoadModule", g_pGlobs->m_ProjectDir) != CB_NOERROR)
	{
		hModule = NULL;
		ReportError("Unable to load game module for packing. Please make sure that the game path is setup correctly.");
		return NULL;
	}
	return hModule;
}
