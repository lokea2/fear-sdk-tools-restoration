#include "bdefs.h"
#include "editregion.h"
#include "FillInGroupObjects.h"
#include "Processing.h"

static bool AddObjectToGroup(CWorldNode* pGroup, const char* pszName)
{
	CPropList& props = pGroup->m_PropList;
	uint32 nSlot = 1;
	CStringProp* pEmpty = 0;
	char szProp[256];
	LTSNPrintF(szProp, sizeof(szProp), "Object%d", nSlot);

	for (CBaseProp* pProp = props.GetPropA(szProp); pProp; pProp = props.GetPropA(szProp))
	{
		if (pProp->GetType() == LT_PT_STRING)
		{
			CStringProp* pString = static_cast<CStringProp*>(pProp);
			if (!LTStrICmp(pszName, pString->GetString()))
				return true;
			if (!pEmpty && LTStrLen(pString->GetString()) == 0)
				pEmpty = pString;
		}
		LTSNPrintF(szProp, sizeof(szProp), "Object%d", ++nSlot);
	}

	if (!pEmpty)
	{
		ReportError("There was not enough room in group object %s to add the object %s",
		            pGroup->GetName(), pszName);
		return false;
	}
	pEmpty->SetString(pszName);
	return true;
}

static void FillInGroupObjects(CWorldNode* pNode, CWorldNode* pGroup, HCLASSMODULE hClassModule)
{
	if (!pNode)
		return;

	CWorldNode* pChildGroup = pGroup;
	if (pNode->GetType() == Node_Object)
	{
		if (!LTStrICmp(pNode->GetClassName(), "Group"))
			pChildGroup = pNode;

		if (pGroup)
		{
			ClassDef* pClass = cb_FindClass(hClassModule, pNode->AsObject()->GetClassName());
			bool bInclude = true;
			if (pClass)
				bInclude = (pClass->m_ClassFlags & CF_NORUNTIME) == 0;
			if (bInclude)
				AddObjectToGroup(pGroup, pNode->GetName());
		}
	}

	GPOS pos = pNode->m_Children.GetHeadPosition();
	while (pos)
		FillInGroupObjects(pNode->m_Children.GetNext(pos), pChildGroup, hClassModule);
}

bool FillInGroupObjects(CEditRegion* pRegion, HCLASSMODULE hClassModule)
{
	FillInGroupObjects(pRegion->GetRootNode(), 0, hClassModule);
	return false;
}
