#include "bdefs.h"
#include "editpoly.h"
#include "editregion.h"
#include "findworldmodel.h"
#include "de_world.h"
#include "editobjects.h"
#include "prefabref.h"
#include "processing.h"
#include "preworld.h"

// Recursively looks for an object world model with the given name
static CWorldNode* FindNodeByName(CWorldNode* pNode, const char* pszName)
{
	const char* pszNodeName = pNode->GetName();
	if((pNode->GetType() == Node_Object) && (LTStrICmp(pszNodeName, pszName) == 0))
		return pNode;

	for(GPOS pos = pNode->m_Children; pos; )
	{
		CWorldNode* pFound = FindNodeByName(pNode->m_Children.GetNext(pos), pszName);
		if(pFound)
			return pFound;
	}

	return NULL;
}

// Given a node that was instantiated from a prefab, this finds the node in the prefab
// tree that it came from
static CWorldNode* FindPrefabSourceNode(CWorldNode* pNode)
{
	CWorldNode* pPrefab = pNode;
	while(pPrefab)
	{
		if(pPrefab->GetType() == Node_PrefabRef)
			break;
		pPrefab = pPrefab->GetParent();
	}

	if(!pPrefab)
		return NULL;

	CWorldNode* pTree = (CWorldNode*)((CPrefabRef*)pPrefab)->GetPrefabTree();
	if(!pTree)
	{
































































































		LTERROR("Error: Invalid prefab found without a tree but instantiated world model!");
		return NULL;
	}

	const char* pszNodeName = pNode->GetName();
	const char* pszPrefabName = pPrefab->GetName();

	uint32 nNodeLen = LTStrLen(pszNodeName);
	uint32 nPrefabLen = LTStrLen(pszPrefabName);

	if(nPrefabLen + 1 > nNodeLen)
	{



		LTERROR("Error: Found a world model beneath a prefab that did not have the prefab name as a prefix!");
		return NULL;
	}

	return FindNodeByName(pTree, &pszNodeName[nPrefabLen + 1]);
}

static bool IsWorldModel(HCLASSMODULE hModule, CWorldNode *pNode)
{
	if (pNode->GetType() != Node_Object)
		return false;

	// If we failed loading, use the old behavior
	if (!hModule)
		return true;

	// Look up the class flags
	CBaseEditObj *pEditObj = pNode->AsObject();
	ClassDef* pClassDef = cb_FindClass(hModule, pEditObj->GetClassName());
	// If I don't know what you are, assume you're not a worldmodel
	if (!pClassDef)
		return false;

	// Return the worldmodel class flag
	return (pClassDef->m_ClassFlags & CF_WORLDMODEL) != 0;
}

static void RecurseAndAddMainBrushes(HCLASSMODULE hModule, CWorldNode *pNode, TWorldModelBrushList &brushes, const LTRigidTransform& tTransform)
{
	if(pNode->GetType() == Node_Brush)
	{
		brushes.push_back(SWorldModelBrush(pNode->AsBrush(), tTransform));
	}
	else if(IsWorldModel(hModule, pNode))
	{
		return;
	}

	// Go into children.
	for(GPOS pos=pNode->m_Children; pos; )
		RecurseAndAddMainBrushes(hModule, pNode->m_Children.GetNext(pos), brushes, tTransform);
}

static void GatherWorldModelBrushes(HCLASSMODULE hModule, CWorldNode *pNode, TWorldModelBrushList &brushes, const LTRigidTransform& tTransform)
{
	for(GPOS pos=pNode->m_Children; pos; )
		RecurseAndAddMainBrushes(hModule, pNode->m_Children.GetNext(pos), brushes, tTransform);
}

static bool AddWMToPreWorld(CMoArray<CWMToPreWorld*> &WMToPreWorld, const char* pszName, uint32 nWorldModel)
{
	CWMToPreWorld* pMapping = new CWMToPreWorld;
	if(!pMapping)
		return false;

	pMapping->m_sName = pszName;
	pMapping->m_nWorldModel = nWorldModel;
	WMToPreWorld.Append(pMapping);
	return true;
}

static bool RecurseAndAddWorldModels(
	HCLASSMODULE hModule,
	CEditRegion *pRegion, 
	CWorldNode *pNode, 
	CMoArray<CWorldModelDef*> &worldModels,
	CMoArray<CWMToPreWorld*> &WMToPreWorld)
{
	bool bError = false;

	if(IsWorldModel(hModule, pNode))
	{
		// See if this is an instance of a prefab world model we have already built
		CWorldNode* pSourceNode = FindPrefabSourceNode(pNode);
		if(pSourceNode)
		{
			for(uint32 nCurr = 0; nCurr < WMToPreWorld.GetSize(); nCurr++)
			{
				if(worldModels[WMToPreWorld[nCurr]->m_nWorldModel]->m_pSourceNode == pSourceNode)
				{
					AddWMToPreWorld(WMToPreWorld, pNode->GetName(), WMToPreWorld[nCurr]->m_nWorldModel);
					goto RecurseChildren;
				}
			}
		}

		{
			TWorldModelBrushList brushes;
			brushes.reserve(4096);

			CWorldNode* pTransformNode = (pSourceNode) ? pSourceNode : pNode;

			LTVector vOr = pNode->GetOr();
			LTRigidTransform tWorldModel(pNode->GetPos(), LTRotation(vOr.x, vOr.y, vOr.z));
			GatherWorldModelBrushes(hModule, pNode, brushes, tWorldModel.GetInverse());

			if(!brushes.empty())
			{
				AddWMToPreWorld(WMToPreWorld, pNode->GetName(), worldModels.GetSize());

				// Make a WorldModel out of the brushes.
				CWorldModelDef *pDef = new CWorldModelDef;
				pDef->m_WorldInfoFlags = WMDEF_WORLDMODEL;
				pDef->m_pSourceNode = pTransformNode;
				pDef->m_Brushes.swap(brushes);
				LTVector vSourceOr = pTransformNode->GetOr();
				pDef->m_tTransform = LTRigidTransform(pTransformNode->GetPos(), LTRotation(vSourceOr.x, vSourceOr.y, vSourceOr.z));
				LTStrCpy(pDef->m_WorldName, pTransformNode->GetName(), LTARRAYSIZE(pDef->m_WorldName));

				worldModels.Append(pDef);
				brushes.resize(0);
			}
			else
			{
				ReportError("Found a world model '%s' with no brushes beneath it. This could be caused by having a world model with all brushes underneath it either hidden or frozen or of the type visualization. A world model must have at least one brush.", pNode->GetName());
				bError = true;
			}
		}
	}

RecurseChildren:
	// Recurse into children.
	for(GPOS pos=pNode->m_Children; pos; )
	{
		if(!RecurseAndAddWorldModels(hModule, pRegion, pNode->m_Children.GetNext(pos), worldModels, WMToPreWorld))
			bError = true;
	}

	return !bError;
}

bool FindWorldModels(CEditRegion *pRegion, HCLASSMODULE hClassModule, CMoArray<CWorldModelDef*> &worldModels, CMoArray<CWMToPreWorld*> &WMToPreWorld)
{









	LTASSERT(WMToPreWorld.GetSize() == 0, "Error: Incountered a non-empty list of pre worlds");

	// Recurse and add brushes.. stop when you hit a worldmodel
	TWorldModelBrushList mainBrushes;
	LTRigidTransform tIdentity(LTVector(0.0f, 0.0f, 0.0f), LTRotation(0.0f, 0.0f, 0.0f, 1.0f));
	GatherWorldModelBrushes(hClassModule, &pRegion->m_RootNode, mainBrushes, tIdentity);

	if(!mainBrushes.empty())
	{
		AddWMToPreWorld(WMToPreWorld, "PhysicsBSP", worldModels.GetSize());

		CWorldModelDef *pDef = new CWorldModelDef;
		pDef->m_Brushes.swap(mainBrushes);
		pDef->m_WorldInfoFlags = WMDEF_PHYSICSBSP;
		pDef->m_pSourceNode = NULL;
		pDef->m_tTransform.Init();
		LTStrCpy(pDef->m_WorldName, "PhysicsBSP", LTARRAYSIZE(pDef->m_WorldName));

		worldModels.Append(pDef);
	}

	// Fill in the worldmodels
	return RecurseAndAddWorldModels(hClassModule, pRegion, &pRegion->m_RootNode, worldModels, WMToPreWorld);
}


// ------------------------------------------------------------------------------------- //
// CWorldModelDef.
// ------------------------------------------------------------------------------------- //

CWorldModelDef::CWorldModelDef()
{
	m_WorldInfoFlags = 0;
	m_WorldName[0] = 0;
	m_tTransform.Init();
}

static inline bool GetBoolPropVal(CPropList *pList, const char *pName, bool bDefault)
{
	CBoolProp *pProp = (CBoolProp*)pList->GetMatchingProp(pName, LT_PT_BOOL);
	if(pProp)
		return (pProp->m_Value) ? true : false;
	else
		return bDefault;
}

static uint32 GetBrushFlags_Type(CEditBrush *pBrush)
{
	CStringProp *pStringProp = (CStringProp*)pBrush->m_PropList.GetMatchingProp("Type", LT_PT_STRING);
	const char *pStringValue = (pStringProp) ? pStringProp->GetString() : "Normal";

	if (LTStrICmp(pStringValue, "Normal") == 0)
		return 0x79;
	if (LTStrICmp(pStringValue, "SkyPortal") == 0)
		return 0x1B;
	if (LTStrICmp(pStringValue, "Blocker") == 0)
		return 0x100;
	if (LTStrICmp(pStringValue, "RenderOnly") == 0)
		return 0x60;
	if (LTStrICmp(pStringValue, "NonSolid") == 0)
		return 0x68;
	if (LTStrIEquals(pStringValue, "ParticleBlocker"))
		return 0x80;
	if (LTStrIEquals(pStringValue, "Sector") ||
		LTStrIEquals(pStringValue, "ExtrudeSector") ||
		LTStrIEquals(pStringValue, "SemiExtrudeSector") ||
		LTStrIEquals(pStringValue, "AINavMeshCarver"))
		return 0;
	if (LTStrIEquals(pStringValue, "ShadowMaker"))
		return 0x40;
	if (LTStrIEquals(pStringValue, "NonPhysics"))
		return 0x69;
	if (LTStrIEquals(pStringValue, "PhysicsOnly"))
		return 0x10;
	if (LTStrIEquals(pStringValue, "PhysicsWorldBsp"))
		return 0x19;
	if (LTStrIEquals(pStringValue, "WorldBspOnly"))
		return 0x9;

	static bool s_bWarned = false;
	if(!s_bWarned)
	{
		ReportWarning("Warning: Encountered an unexpected brush type '%s'", pStringValue);
		s_bWarned = true;
	}


























	ASSERT(!"Unknown brush type found!");
	return 0;
}

uint32 GetBrushType(CEditBrush *pBrush)
{
	// Get the base type
	uint32 brushType = GetBrushFlags_Type(pBrush);

	// Get the other flags
	if(GetBoolPropVal(&pBrush->m_PropList, "NotAStep", false))
		brushType |= 0x4;

	if(!GetBoolPropVal(&pBrush->m_PropList, "ClipLight", true))
		brushType &= ~0x40;

	CStringProp *pStringProp = (CStringProp*)pBrush->m_PropList.GetMatchingProp("ShadowLOD", LT_PT_STRING);
	const char *pStringValue = (pStringProp) ? pStringProp->GetString() : "Low";

	if (LTStrICmp(pStringValue, "Never") == 0)
		brushType &= ~0x40;
	else if (LTStrICmp(pStringValue, "High") == 0)
		brushType |= 0x20000;
	else if (LTStrICmp(pStringValue, "Medium") == 0)
		brushType |= 0x10000;
	else if (LTStrICmp(pStringValue, "Low") == 0)
	{
	}

	return brushType;
}
