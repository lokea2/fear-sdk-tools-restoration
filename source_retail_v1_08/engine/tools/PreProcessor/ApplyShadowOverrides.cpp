// The file name is ours, after ApplyAmbientOverride.cpp of Jupiter, which does the same for the ambient light.
#include "bdefs.h"
#include "editregion.h"
#include "proputils.h"
#include "processing.h"
#include "node_ops.h"
#include "classbind.h"
#include "ltstrutils.h"

static void GetShadowOverrides(CBaseEditObj* pObject, const char*& pszBrushLOD,
                               const char*& pszWorldModelLOD)
{
	CPropList& props = pObject->m_PropList;
	CStringProp* pProp = static_cast<CStringProp*>(props.GetMatchingProp("BrushOverride", LT_PT_STRING));
	if (!pProp || LTStrICmp(pszBrushLOD = pProp->GetString(), "No Override") == 0)
		pszBrushLOD = NULL;

	pProp = static_cast<CStringProp*>(props.GetMatchingProp("WMOverride", LT_PT_STRING));
	if (!pProp || LTStrICmp(pszWorldModelLOD = pProp->GetString(), "No Override") == 0)
		pszWorldModelLOD = NULL;
}

static void SetShadowLOD(CWorldNode* pNode, const char* pszLOD)
{
	if (!pszLOD)
		return;

	CPropList& props = pNode->m_PropList;
	CBaseProp* pProp = props.GetMatchingProp("ShadowLOD", LT_PT_STRING);
	if (!pProp)
	{
		pProp = new CStringProp("ShadowLOD");
		if (!pProp)
			return;

		props.m_Props.Insert(props.m_Props.GetSize(), pProp);
	}

	static_cast<CStringProp*>(pProp)->SetString(pszLOD);
}

static void ApplyNodeShadowOverrides(CWorldNode* pNode, const char* pszBrushLOD,
                                     const char* pszWorldModelLOD,
                                     CMoArray<CWorldNode*>& overrideNodes,
                                     HCLASSMODULE hClassModule)
{
	if (!pNode)
		return;

	if (pNode->GetType() == Node_Object)
	{
		CBaseEditObj* pObject = pNode->AsObject();
		if (LTStrICmp(pObject->GetClassName(), "ShadowOverride") == 0)
		{
			GetShadowOverrides(pObject, pszBrushLOD, pszWorldModelLOD);
			overrideNodes.Insert(overrideNodes.GetSize(), pNode);
		}
		else
		{
			ClassDef* pClass = cb_FindClass(hClassModule, pObject->GetClassName());
			bool bWorldModel = false;
			if (pClass)
				bWorldModel = (pClass->m_ClassFlags & CF_WORLDMODEL) != 0;
			if (bWorldModel)
			{
				SetShadowLOD(pObject, pszWorldModelLOD);
				pszBrushLOD = NULL;
				pszWorldModelLOD = NULL;
			}
		}
	}
	else if (pNode->GetType() == Node_Brush)
	{
		SetShadowLOD(pNode->AsBrush(), pszBrushLOD);
	}

	for (GPOS pos = pNode->m_Children.GetHeadPosition(); pos;)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(pos);
		ApplyNodeShadowOverrides(pChild, pszBrushLOD, pszWorldModelLOD, overrideNodes, hClassModule);
	}
}

bool ApplyShadowOverrides(CEditRegion* pRegion, HCLASSMODULE hClassModule)
{
	CMoArray<CWorldNode*> overrideNodes;
	ApplyNodeShadowOverrides(pRegion->GetRootNode(), NULL, NULL, overrideNodes, hClassModule);
	for (uint32 i = 0; i < overrideNodes.GetSize(); ++i)
		no_DestroyNode(pRegion, overrideNodes[i], FALSE);

	return true;
}
