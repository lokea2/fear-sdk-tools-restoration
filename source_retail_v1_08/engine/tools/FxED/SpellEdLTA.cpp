#include "stdafx.h"
#include "SpellEdLTA.h"
#include "ltamgr.h"
#include "ltassert.h"

#ifndef PREPROCESSOR_BUILD
#include "AssetLibrarySource.h"
#include "MultiSelTreeCtrl.h"
#include "TokenStringUtils.h"
#endif // PREPROCESSOR_BUILD

// The packer only reads the files: the writing functions are not in FxPacker.dll. That the authors
// used this define for it is our guess.
#ifndef PREPROCESSOR_BUILD

//------------------------------------------------------------------
//
//   Writing
//
//------------------------------------------------------------------

static void WriteIndent(CLTAFile& File, uint32 nIndent)
{
	for (uint32 i = 0; i < nIndent; i++)
		File.WriteStr("\t");
}

static void WriteLine(CLTAFile& File, uint32 nIndent, const char* pszLine)
{
	WriteIndent(File, nIndent);
	File.WriteStr(pszLine);
	File.WriteStr("\r\n");
}

static void WriteLineF(CLTAFile& File, uint32 nIndent, const char* pszFormat, ...)
{
	WriteIndent(File, nIndent);

	va_list Args;
	va_start(Args, pszFormat);
	File.WriteStrFA(pszFormat, Args);
	va_end(Args);

	File.WriteStr("\r\n");
}

static void WriteHeader(CLTAFile& File, uint32 nIndent)
{
	WriteLine(File, nIndent, "( header");
	WriteLineF(File, nIndent + 1, "( version %d )", 1);
	WriteLine(File, nIndent, ")");
}

static const char* GetPropTypeName(CEffectPropertyDesc::EPropType eType)
{
	switch (eType)
	{
		case CEffectPropertyDesc::ePropType_Animation:		return "Animation";
		case CEffectPropertyDesc::ePropType_ClientFXRef:	return "ClientFXRef";
		case CEffectPropertyDesc::ePropType_String:			return "String";
		case CEffectPropertyDesc::ePropType_Filename:		return "Filename";
		case CEffectPropertyDesc::ePropType_Enum:			return "Enum";
		case CEffectPropertyDesc::ePropType_Int:			return "Int";
		case CEffectPropertyDesc::ePropType_Float:			return "Float";
		case CEffectPropertyDesc::ePropType_Vector:			return "Vector";
		case CEffectPropertyDesc::ePropType_Color:			return "Color";
		default:
#line 77 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdLTA.cpp"
			LTERROR("Error: Found property with unknown type");
#line 81 "SpellEdLTA.cpp"
			break;
	}
	return "Unknown";
}

static void WritePropertyValue(CLTAFile& File, uint32 nIndent, const CEffectProperty* pProp, const SEffectPropertyKey* pPropKey)
{
#line 85 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdLTA.cpp"
	LTASSERT(pProp && pPropKey, "Error: Invalid parameters passed into WritePropertyValue");
#line 91 "SpellEdLTA.cpp"

	switch (pProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_String:
		case CEffectPropertyDesc::ePropType_Filename:
		case CEffectPropertyDesc::ePropType_Enum:
		case CEffectPropertyDesc::ePropType_Animation:
		case CEffectPropertyDesc::ePropType_ClientFXRef:
			WriteLineF(File, nIndent, "( data \"%s\" )", pPropKey->m_uData.m_pszStringVal);
			break;

		case CEffectPropertyDesc::ePropType_Int:
			WriteLineF(File, nIndent, "( data %d )", pPropKey->m_uData.m_nIntVal);
			break;

		case CEffectPropertyDesc::ePropType_Float:
			WriteLineF(File, nIndent, "( data %.6f )", pPropKey->m_uData.m_fFloatVal);
			break;

		case CEffectPropertyDesc::ePropType_Vector:
			WriteLineF(File, nIndent, "( data %.6f %.6f %.6f )", pPropKey->m_uData.m_fVectorVal[0],
				pPropKey->m_uData.m_fVectorVal[1], pPropKey->m_uData.m_fVectorVal[2]);
			break;

		case CEffectPropertyDesc::ePropType_Color:
		{
			uint32 nColor = pPropKey->m_uData.m_nColorVal;
			WriteLineF(File, nIndent, "( data %d %d %d %d )", GETR(nColor), GETG(nColor), GETB(nColor), GETA(nColor));
			break;
		}

		default:
#line 113 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdLTA.cpp"
			LTERROR("Error: Unexpected property value");
#line 126 "SpellEdLTA.cpp"
			break;
	}
}

static void WriteProperty(CLTAFile& File, uint32 nIndent, CEffectProperty* pProp)
{
	if (!IsValidProperty(pProp))
		return;

	WriteLine(File, nIndent, "( property");
	WriteLineF(File, nIndent + 1, "( name \"%s\" )", pProp->GetDesc()->m_pszName);
	WriteLineF(File, nIndent + 1, "( type \"%s\" )", GetPropTypeName(pProp->GetDesc()->m_eType));
	WriteLine(File, nIndent + 1, "( value-list");

	for (uint32 nKey = 0; nKey < pProp->GetNumKeys(); nKey++)
	{
		const SEffectPropertyKey* pKey = pProp->GetKey(nKey);

		WriteLine(File, nIndent + 2, "( value");
		WriteLineF(File, nIndent + 3, "( time %.6f )", pKey->m_fTime);
		WritePropertyValue(File, nIndent + 3, pProp, pKey);
		WriteLine(File, nIndent + 2, ")");
	}

	WriteLine(File, nIndent + 1, ")");
	WriteLine(File, nIndent, ")");
}

static void WriteKey(CLTAFile& File, uint32 nIndent, CKey* pKey)
{
	if (!pKey || !pKey->GetTypeDesc())
		return;

	WriteLine(File, nIndent, "( key");
	WriteLineF(File, nIndent + 1, "( name \"%s\" )", pKey->GetName());
	WriteLineF(File, nIndent + 1, "( type \"%s\" )", pKey->GetTypeDesc()->m_pszName);
	WriteLineF(File, nIndent + 1, "( id %d )", pKey->GetID());
	WriteLineF(File, nIndent + 1, "( start-time %d )", pKey->GetStartTime());
	WriteLineF(File, nIndent + 1, "( end-time %d )", pKey->GetEndTime());
	WriteLineF(File, nIndent + 1, "( track %d )", pKey->GetTrack());

	if (pKey->GetBase())
		WriteLineF(File, nIndent + 1, "( parent \"%s\" )", pKey->GetBase()->GetName());

	if (pKey->IsLinked())
	{
		WriteLine(File, nIndent + 1, "( motion-link");
		WriteLineF(File, nIndent + 2, "( id %d )", pKey->GetLinkedID());
		WriteLine(File, nIndent + 1, ")");
	}

	WriteLine(File, nIndent + 1, "( properties");
	for (uint32 nProp = 0; nProp < pKey->GetNumProps(); nProp++)
		WriteProperty(File, nIndent + 2, pKey->GetPropertyDirect(nProp));
	WriteLine(File, nIndent + 1, ")");

	WriteLine(File, nIndent, ")");
}

static void WriteEffect(CLTAFile& File, uint32 nIndent, CSpell* pEffect)
{
	if (!pEffect)
		return;

	WriteLine(File, nIndent, "( effect");
	WriteLineF(File, nIndent + 1, "( name \"%s\" )", pEffect->GetName());
	WriteLineF(File, nIndent + 1, "( length %d )", pEffect->GetPhase()->GetPhaseLength());

	WriteLine(File, nIndent + 1, "( key-list");
	CLinkListNode<CTrack *> *pTrackNode = pEffect->GetPhase()->GetTracks()->GetHead();
	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();
		while (pKeyNode)
		{
			WriteKey(File, nIndent + 2, pKeyNode->m_Data);
			pKeyNode = pKeyNode->m_pNext;
		}
		pTrackNode = pTrackNode->m_pNext;
	}
	WriteLine(File, nIndent + 1, ")");

	WriteLine(File, nIndent, ")");
}

static void WriteEffectTree(CLTAFile& File, uint32 nIndent, CMultiSelTreeCtrl* pTree, HTREEITEM hItem)
{
	if (pTree->GetItemType(hItem) == 0)
	{
		WriteLine(File, nIndent, "( container");
		WriteLineF(File, nIndent + 1, "( name \"%s\" )", pTree->GetItemText(hItem));

		WriteLine(File, nIndent + 1, "( children");
		HTREEITEM hChild = pTree->GetChildItem(hItem);
		while (hChild)
		{
			WriteEffectTree(File, nIndent + 2, pTree, hChild);
			hChild = pTree->GetNextSiblingItem(hChild);
		}
		WriteLine(File, nIndent + 1, ")");
		WriteLine(File, nIndent, ")");
	}
	else if (pTree->GetItemType(hItem) == 2)
	{
		WriteEffect(File, nIndent, (CSpell*)pTree->GetItemData(hItem));
	}
}

static void WritePrefab(CLTAFile& File, uint32 nIndent, CEffectPropertySet* pPrefab)
{
	if (!pPrefab)
		return;

	WriteLine(File, nIndent, "( prefab");
	WriteLineF(File, nIndent + 1, "( name \"%s\" )", pPrefab->GetName());
	WriteLineF(File, nIndent + 1, "( type \"%s\" )", pPrefab->GetTypeDesc()->m_pszName);

	WriteLine(File, nIndent + 1, "( properties");
	for (uint32 nProp = 0; nProp < pPrefab->GetNumProps(); nProp++)
		WriteProperty(File, nIndent + 2, pPrefab->GetProperty(nProp));
	WriteLine(File, nIndent + 1, ")");

	WriteLine(File, nIndent, ")");
}

static void WritePrefabTree(CLTAFile& File, uint32 nIndent, CMultiSelTreeCtrl* pTree, HTREEITEM hItem)
{
	if (pTree->GetItemType(hItem) == 0)
	{
		WriteLine(File, nIndent, "( container");
		WriteLineF(File, nIndent + 1, "( name \"%s\" )", pTree->GetItemText(hItem));

		WriteLine(File, nIndent + 1, "( children");
		HTREEITEM hChild = pTree->GetChildItem(hItem);
		while (hChild)
		{
			WritePrefabTree(File, nIndent + 2, pTree, hChild);
			hChild = pTree->GetNextSiblingItem(hChild);
		}
		WriteLine(File, nIndent + 1, ")");
		WriteLine(File, nIndent, ")");
	}
	else if (pTree->GetItemType(hItem) == 2)
	{
		WritePrefab(File, nIndent, (CEffectPropertySet*)pTree->GetItemData(hItem));
	}
}

// What the effects need: files, animations and other effects

static bool AddPropertyDependencies(CEffectProperty* pProp, CAssetLibrarySource& Library, const char* pszSource, const char* pszType)
{
	if (!pProp || !pProp->GetDesc())
		return true;

	switch (pProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Filename:
		{
			for (uint32 nKey = 0; nKey < pProp->GetNumKeys(); nKey++)
			{
				SEffectPropertyKey* pKey = pProp->GetKey(nKey);
				if (pKey && !LTStrEmpty(pKey->m_uData.m_pszStringVal))
					Library.AddDependency(pszSource, pKey->m_uData.m_pszStringVal, NULL, pszType, NULL, 1);
			}
			break;
		}

		case CEffectPropertyDesc::ePropType_Animation:
		{
			for (uint32 nKey = 0; nKey < pProp->GetNumKeys(); nKey++)
			{
				SEffectPropertyKey* pKey = pProp->GetKey(nKey);
				if (pKey && !LTStrEmpty(pKey->m_uData.m_pszStringVal))
					Library.AddDependency(pszSource, pKey->m_uData.m_pszStringVal, "Animation", pszType, NULL, 1);
			}
			break;
		}

		case CEffectPropertyDesc::ePropType_ClientFXRef:
		{
			for (uint32 nKey = 0; nKey < pProp->GetNumKeys(); nKey++)
			{
				SEffectPropertyKey* pKey = pProp->GetKey(nKey);
				if (pKey && !LTStrEmpty(pKey->m_uData.m_pszStringVal))
				{
					// Several effects are divided by semicolons

					std::vector<std::string> Tokens;
					TokenizeString(pKey->m_uData.m_pszStringVal, Tokens, ";");
					for (uint32 nToken = 0; nToken < Tokens.size(); nToken++)
					{
						CString sName = Tokens[nToken].c_str();
						sName.Trim();
						if (!LTStrEmpty(sName))
							Library.AddDependency(pszSource, sName, "FX", pszType, NULL, 1);
					}
				}
			}
			break;
		}
	}
	return true;
}

static bool AddEffectDependencies(CAssetLibrarySource& Library, CSpell* pEffect)
{
	if (!pEffect)
		return true;

	CLinkListNode<CTrack *> *pTrackNode = pEffect->GetPhase()->GetTracks()->GetHead();
	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();
		while (pKeyNode)
		{
			CKey* pKey = pKeyNode->m_Data;
			if (pKey)
			{
				for (uint32 nProp = 0; nProp < pKey->GetNumProps(); nProp++)
				{
					CEffectProperty* pProp = pKey->GetPropertyDirect(nProp);
					if (pProp)
					{
						if (!AddPropertyDependencies(pProp, Library, pEffect->GetName(), "FX"))
							return false;
					}
				}
			}
			pKeyNode = pKeyNode->m_pNext;
		}
		pTrackNode = pTrackNode->m_pNext;
	}
	return true;
}

static bool AddTreeDependencies(CAssetLibrarySource& Library, CMultiSelTreeCtrl* pTree, HTREEITEM hItem)
{
	if (pTree->GetItemType(hItem) == 2)
	{
		CSpell* pEffect = (CSpell*)pTree->GetItemData(hItem);
		if (pEffect)
		{
			if (!LTStrEmpty(pEffect->GetName()))
				Library.AddResource(pEffect->GetName(), "FX");
			if (!AddEffectDependencies(Library, pEffect))
				return false;
		}
	}

	HTREEITEM hChild = pTree->GetChildItem(hItem);
	while (hChild)
	{
		if (!AddTreeDependencies(Library, pTree, hChild))
			return false;
		hChild = pTree->GetNextSiblingItem(hChild);
	}
	return true;
}

static bool WriteDependencies(CLTAFile& File, CMultiSelTreeCtrl* pTree)
{
	CAssetLibrarySource Library;
	if (!AddTreeDependencies(Library, pTree, pTree->GetRootItem()))
		return false;

	CLTADefaultAlloc Alloc;
	CLTANodeBuilder Builder(&Alloc);
	Library.ExportLTAData(Builder);
	CLTANode* pHead = Builder.DetachHead();

	CLTAWriter Writer(&File);
	if (!CLTANodeWriter::SaveNode(pHead, &Writer))
		return false;
	return true;
}

bool SaveEffectFile(const char* pszFilename, CMultiSelTreeCtrl* pEffectTree, CMultiSelTreeCtrl* pPrefabTree)
{
	CWaitCursor Wait;

	CLTAFile File;
	if (!File.Open(pszFilename, false, CLTAUtil::IsFileCompressed(pszFilename)))
		return false;

	WriteDependencies(File, pEffectTree);
	WriteHeader(File, 0);

	WriteLine(File, 0, "( prefab-tree");
	WritePrefabTree(File, 1, pPrefabTree, pPrefabTree->GetRootItem());
	WriteLine(File, 0, ")");

	WriteLine(File, 0, "( effect-tree");
	WriteEffectTree(File, 1, pEffectTree, pEffectTree->GetRootItem());
	WriteLine(File, 0, ")");

	return File.Close();
}

#endif // PREPROCESSOR_BUILD

//------------------------------------------------------------------
//
//   Reading
//
//------------------------------------------------------------------

static void AppendError(CString& sError, const char* pszFormat, ...)
{
	va_list Args;
	va_start(Args, pszFormat);
	CString sMessage;
	sMessage.FormatV(pszFormat, Args);
	va_end(Args);
	if (!sError.IsEmpty())
		sError += "\r\n";
	sError += sMessage;
}

static CLTANode* FindValue(CLTANode* pNode, const char* pszName)
{
	CLTANode* pList = CLTAUtil::ShallowFindList(pNode, pszName);
	if (!pList)
		return NULL;

#line 419 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdLTA.cpp"
	LTASSERT(pList->IsList(), "Error: FindList returned a value node");
#line 454 "SpellEdLTA.cpp"
	if (pList->GetNumElements() >= 2 && pList->GetElement(1)->IsAtom())
		return pList->GetElement(1);
	return NULL;
}

static bool CheckVersion(CLTANode* pRoot)
{
	CLTANode* pVersion = CLTAUtil::ShallowFindList(pRoot, "header");
	if (!pVersion)
		return false;
	pVersion = FindValue(pVersion, "version");
	if (!pVersion)
		return false;
	if (atoi(pVersion->GetValue()) != 1)
		return false;
	return true;
}

static bool HasValues(CLTANode* pList, uint32 nValues)
{
	if (!pList->IsList())
		return false;
	uint32 nElements = nValues + 1;
	if (pList->GetNumElements() < nElements)
		return false;
	for (uint32 nValue = 1; nValue < nElements; nValue++)
	{
		if (!pList->GetElement(nValue)->IsAtom())
			return false;
	}
	return true;
}

static bool IsNamedList(CLTANode* pList, const char* pszName)
{
	if (pList->IsList() && pList->GetNumElements() > 0 && pList->GetElement(0)->IsAtom())
	{
		if (LTStrCmp(pszName, pList->GetElement(0)->GetValue()) == 0)
			return true;
	}
	return false;
}

static bool GetPropertyType(const char* pszType, CEffectPropertyDesc::EPropType& eType)
{
	if (LTStrICmp(pszType, "Animation") == 0)
		eType = CEffectPropertyDesc::ePropType_Animation;
	else if (LTStrICmp(pszType, "ClientFXRef") == 0)
		eType = CEffectPropertyDesc::ePropType_ClientFXRef;
	else if (LTStrICmp(pszType, "String") == 0)
		eType = CEffectPropertyDesc::ePropType_String;
	else if (LTStrICmp(pszType, "Filename") == 0)
		eType = CEffectPropertyDesc::ePropType_Filename;
	else if (LTStrICmp(pszType, "Enum") == 0)
		eType = CEffectPropertyDesc::ePropType_Enum;
	else if (LTStrIEquals(pszType, "Int"))
		eType = CEffectPropertyDesc::ePropType_Int;
	else if (LTStrIEquals(pszType, "Float"))
		eType = CEffectPropertyDesc::ePropType_Float;
	else if (LTStrIEquals(pszType, "Vector"))
		eType = CEffectPropertyDesc::ePropType_Vector;
	else if (LTStrIEquals(pszType, "Color"))
		eType = CEffectPropertyDesc::ePropType_Color;
	else
		return false;
	return true;
}

static bool LoadPropertyValue(CLTANode* pData, CEffectPropertyDesc::EPropType eType, SEffectPropertyKey& Key)
{
#line 468 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdLTA.cpp"
	LTASSERT(pData, "Error: Invalid parameters passed into LoadPropertyValue");
#line 527 "SpellEdLTA.cpp"

	switch (eType)
	{
		case CEffectPropertyDesc::ePropType_String:
		case CEffectPropertyDesc::ePropType_Filename:
		case CEffectPropertyDesc::ePropType_Enum:
		case CEffectPropertyDesc::ePropType_Animation:
		case CEffectPropertyDesc::ePropType_ClientFXRef:
			if (!HasValues(pData, 1))
				return false;
			LTStrCpy(Key.m_uData.m_pszStringVal, pData->GetElement(1)->GetValue(),
				sizeof(Key.m_uData.m_pszStringVal));
			return true;

		case CEffectPropertyDesc::ePropType_Int:
			if (!HasValues(pData, 1))
				return false;
			Key.m_uData.m_nIntVal = atoi(pData->GetElement(1)->GetValue());
			return true;

		case CEffectPropertyDesc::ePropType_Float:
			if (!HasValues(pData, 1))
				return false;
			Key.m_uData.m_fFloatVal = (float)atof(pData->GetElement(1)->GetValue());
			return true;

		case CEffectPropertyDesc::ePropType_Vector:
			if (!HasValues(pData, 3))
				return false;
			Key.m_uData.m_fVectorVal[0] = (float)atof(pData->GetElement(1)->GetValue());
			Key.m_uData.m_fVectorVal[1] = (float)atof(pData->GetElement(2)->GetValue());
			Key.m_uData.m_fVectorVal[2] = (float)atof(pData->GetElement(3)->GetValue());
			return true;

		case CEffectPropertyDesc::ePropType_Color:
		{
			if (!HasValues(pData, 4))
				return false;
			Key.m_uData.m_nColorVal = SETRGBA(
				(uint8)atoi(pData->GetElement(1)->GetValue()),
				(uint8)atoi(pData->GetElement(2)->GetValue()),
				(uint8)atoi(pData->GetElement(3)->GetValue()),
				(uint8)atoi(pData->GetElement(4)->GetValue()));
			return true;
		}

		default:
#line 519 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdLTA.cpp"
			LTERROR("Error: Unexpected property value");
#line 577 "SpellEdLTA.cpp"
			break;
	}
	return true;
}

static bool LoadProperty(CLTANode* pNode, const CEffectTypeDesc* pTypeDesc,
	CEffectProperty*& pProperty, CString& sError)
{
	pProperty = NULL;
	CLTANode* pName = FindValue(pNode, "name");
	CLTANode* pType = FindValue(pNode, "type");
	if (!pName || !pType)
	{
		AppendError(sError, "Error loading name or type for property");
		return false;
	}

	CEffectPropertyDesc::EPropType eType;
	if (!GetPropertyType(pType->GetValue(), eType))
		return true;

	const CEffectPropertyDesc* pDesc = NULL;
	for (uint32 nProp = 0; nProp < pTypeDesc->m_nNumProperties; ++nProp)
	{
		const char* pszName = pName->GetValue();
		const CEffectPropertyDesc& Desc = pTypeDesc->m_pProperties[nProp];
		if (LTStrICmp(Desc.m_pszName, pszName) == 0)
		{
			pDesc = &pTypeDesc->m_pProperties[nProp];
			break;
		}
	}
	if (!pDesc)
		return true;

	pProperty = new CEffectProperty(pDesc);
	if (!pProperty)
	{
		AppendError(sError, "Unable to allocate memory for property %s", pName->GetValue());
		return false;
	}

	CLTANode* pValues = CLTAUtil::ShallowFindList(pNode, "value-list");
	if (pValues)
	{
		for (uint32 nValue = 1; nValue < pValues->GetNumElements(); nValue++)
		{
			CLTANode* pValue = pValues->GetElement(nValue);
			if (!IsNamedList(pValue, "value"))
				continue;

			CLTANode* pTime = FindValue(pValue, "time");
			CLTANode* pData = CLTAUtil::ShallowFindList(pValue, "data");
			if (pTime && pData)
			{
				SEffectPropertyKey Key;
				Key.m_fTime = (float)atof(pTime->GetValue());
				if (LoadPropertyValue(pData, eType, Key))
					pProperty->AddKey(Key);
			}
		}
	}
	return true;
}

static bool LoadPrefab(CLTANode* pNode, CSpellMgr& SpellMgr, const CFxMgr& FxMgr,
	HTREEITEM hParent, CTreeCtrl* pTree, CString& sError)
{
	CLTANode* pName = FindValue(pNode, "name");
	CLTANode* pType = FindValue(pNode, "type");
	CLTANode* pProps = CLTAUtil::ShallowFindList(pNode, "properties");
	if (!pName || !pType)
	{
		AppendError(sError, "Unable to find a required parameter for prefab");
		return false;
	}

	const CEffectTypeDesc* pDesc = FxMgr.FindFX(pType->GetValue());
	if (!pDesc)
		return false;

	CEffectPropertySet* pPrefab = SpellMgr.AddPrefab(pDesc);
	const char* pszName = pName->GetValue();
	if (!pPrefab)
	{
		AppendError(sError, "Failed to allocate memory for Prefab %s", pszName);
		return false;
	}
	pPrefab->SetName(pszName);
	if (pProps)
	{
		for (uint32 nProp = 1; nProp < pProps->GetNumElements(); ++nProp)
		{
			CLTANode* pPropNode = pProps->GetElement(nProp);
			if (!IsNamedList(pPropNode, "property"))
				continue;

			CEffectProperty* pProperty = NULL;
			if (!LoadProperty(pPropNode, pDesc, pProperty, sError))
			{
				AppendError(sError, "Error loading property of key %s", pName->GetValue());
				// Retail leaves the failed prefab registered in SpellMgr.
				delete pPrefab;
				return false;
			}
			if (!pPrefab->SetProperty(pProperty) && pProperty)
				delete pProperty;
		}
	}
	CreateDefaultProperties(pPrefab);
	ValidateProperties(pPrefab);

	if (pTree)
	{
		typedef HTREEITEM (CTreeCtrl::*InsertItemFn)(LPCTSTR, int, int, HTREEITEM, HTREEITEM);
		InsertItemFn const InsertItem = &CTreeCtrl::InsertItem;
		BOOL (CTreeCtrl::*const SetItemData)(HTREEITEM, DWORD_PTR) = &CTreeCtrl::SetItemData;
		HTREEITEM hItem = (pTree->*InsertItem)(pPrefab->GetName(), 2, 2, hParent, TVI_LAST);
		(pTree->*SetItemData)(hItem, (DWORD_PTR)pPrefab);
	}
	return true;
}

static bool LoadPrefabTree(CLTANode* pNode, CSpellMgr& SpellMgr, HTREEITEM hParent, CTreeCtrl* pTree,
	const CFxMgr& FxMgr, CString& sError)
{
	if (IsNamedList(pNode, "container"))
	{
		CLTANode* pName = FindValue(pNode, "name");
		if (!pName)
		{
			AppendError(sError, "Unable to find container name");
			return false;
		}
		HTREEITEM hContainer = hParent;
		if (pTree)
			hContainer = pTree->InsertItem(pName->GetValue(), 0, 1, hParent);

		CLTANode* pChildren = CLTAUtil::ShallowFindList(pNode, "children");
		if (pChildren)
		{
			for (uint32 nChild = 1; nChild < pChildren->GetNumElements(); nChild++)
			{
				if (!LoadPrefabTree(pChildren->GetElement(nChild), SpellMgr, hContainer, pTree, FxMgr, sError))
				{
					AppendError(sError, "Failed loading children of container %s", pName->GetValue());
					return false;
				}
			}
		}
	}
	else if (IsNamedList(pNode, "prefab") && !LoadPrefab(pNode, SpellMgr, FxMgr, hParent, pTree, sError))
	{
		AppendError(sError, "Error loading prefab");
		return false;
	}
	return true;
}

static CKey* LoadKey(CLTANode* pNode, CSpellMgr& SpellMgr, const CFxMgr& FxMgr, CString& sError)
{
	CLTANode* pName = FindValue(pNode, "name");
	CLTANode* pType = FindValue(pNode, "type");
	CLTANode* pID = FindValue(pNode, "id");
	CLTANode* pStart = FindValue(pNode, "start-time");
	CLTANode* pEnd = FindValue(pNode, "end-time");
	CLTANode* pTrack = FindValue(pNode, "track");
	CLTANode* pParent = FindValue(pNode, "parent");
	CLTANode* pLink = CLTAUtil::ShallowFindList(pNode, "motion-link");
	CLTANode* pProps = CLTAUtil::ShallowFindList(pNode, "properties");
	if (!pTrack || !pID || !pStart || !pEnd || !pType)
	{
		AppendError(sError, "Unable to find a required parameter for key");
		return NULL;
	}

	const CEffectTypeDesc* pDesc = FxMgr.FindFX(pType->GetValue());
	if (!pDesc)
		return NULL;

	// Retail error diagnostics dereference pName even when the name is optional.
	CKey* pKey = new CKey(pDesc);
	if (!pKey)
	{
		AppendError(sError, "Failed to allocate memory for key %s", pName->GetValue());
		return NULL;
	}
	if (pName)
		pKey->SetName(pName->GetValue());

	if (pParent)
	{
		CEffectPropertySet* pPrefab = SpellMgr.FindPrefabByName(pParent->GetValue());
		if (!pPrefab)
		{
			AppendError(sError, "Failed to find prefab %s for key %s", pParent->GetValue(), pName->GetValue());
			delete pKey;
			return NULL;
		}
		pKey->SetBase(pPrefab);
	}

	pKey->SetID(atoi(pID->GetValue()));
	pKey->SetTrack(atoi(pTrack->GetValue()));
	pKey->SetStartTime(atoi(pStart->GetValue()));
	pKey->SetEndTime(atoi(pEnd->GetValue()));
	pKey->ClearMotionLink();
	if (pLink)
	{
		CLTANode* pLinkID = FindValue(pLink, "id");
		if (pLinkID)
			pKey->SetMotionLink(atoi(pLinkID->GetValue()));
	}

	if (pProps)
	{
		for (uint32 nProp = 1; nProp < pProps->GetNumElements(); ++nProp)
		{
			CLTANode* pPropNode = pProps->GetElement(nProp);
			if (!IsNamedList(pPropNode, "property"))
				continue;

			CEffectProperty* pProperty = NULL;
			if (!LoadProperty(pPropNode, pDesc, pProperty, sError))
			{
				AppendError(sError, "Error loading property of key %s", pName->GetValue());
				delete pKey;
				return NULL;
			}
			if (!pKey->SetProperty(pProperty))
				delete pProperty;
		}
	}
	CreateDefaultProperties(pKey);
	ValidateProperties(pKey);
	return pKey;
}

static bool LoadEffect(CLTANode* pNode, CSpellMgr& SpellMgr, HTREEITEM hParent, CTreeCtrl* pTree,
	const CFxMgr& FxMgr, CString& sError)
{
	CLTANode* pName = FindValue(pNode, "name");
	CLTANode* pLength = FindValue(pNode, "length");
	CLTANode* pKeys = CLTAUtil::ShallowFindList(pNode, "key-list");
	if (!pName || !pLength)
	{
		AppendError(sError, "Error finding name and length of effect");
		return false;
	}

	CSpell* pEffect = SpellMgr.AddSpell();
	const char* pszName = pName->GetValue();
	if (!pEffect)
	{
		AppendError(sError, "Unable to allocate memory for effect %s", pszName);
		return false;
	}

	pEffect->SetName(pszName);
	CPhase* pPhase = pEffect->GetPhase();
	pPhase->SetPhaseLength(atoi(pLength->GetValue()));
	if (pKeys)
	{
		for (uint32 nKey = 1; nKey < pKeys->GetNumElements(); nKey++)
		{
			CLTANode* pChild = pKeys->GetElement(nKey);
			if (!IsNamedList(pChild, "key"))
				continue;

			CKey* pKey = LoadKey(pChild, SpellMgr, FxMgr, sError);
			if (!pKey)
			{
				AppendError(sError, "Error loading key for effect %s", pName->GetValue());
				return false;
			}
			while (pKey->GetTrack() >= pPhase->GetTracks()->GetSize())
			{
				if (!pPhase->AddTrack())
				{
					AppendError(sError, "Unable to allocate track for effect %s", pName->GetValue());
					delete pKey;
					return false;
				}
			}
			CTrack* pTrack = pPhase->GetTracks()->Get(pKey->GetTrack());
			pTrack->GetKeys()->AddTail(pKey);
			pTrack->ArrangeKeys(pKey);
		}
	}

	pPhase->SetupUniqueID();
	if (pTree)
	{
		HTREEITEM hItem = pTree->InsertItem(pEffect->GetName(), 2, 2, hParent);
		pTree->SetItemData(hItem, (DWORD_PTR)pEffect);
	}
	return true;
}

static bool LoadEffectTree(CLTANode* pNode, CSpellMgr& SpellMgr, HTREEITEM hParent, CTreeCtrl* pTree,
	const CFxMgr& FxMgr, CString& sError)
{
	if (IsNamedList(pNode, "container"))
	{
		CLTANode* pName = FindValue(pNode, "name");
		if (!pName)
		{
			AppendError(sError, "Unable to find container name");
			return false;
		}
		HTREEITEM hContainer = hParent;
		if (pTree)
			hContainer = pTree->InsertItem(pName->GetValue(), 0, 1, hParent);

		CLTANode* pChildren = CLTAUtil::ShallowFindList(pNode, "children");
		if (pChildren)
		{
			for (uint32 nChild = 1; nChild < pChildren->GetNumElements(); nChild++)
			{
				if (!LoadEffectTree(pChildren->GetElement(nChild), SpellMgr, hContainer, pTree, FxMgr, sError))
				{
					AppendError(sError, "Failed loading children of container %s", pName->GetValue());
					return false;
				}
			}
		}
	}
	else if (IsNamedList(pNode, "effect") && !LoadEffect(pNode, SpellMgr, hParent, pTree, FxMgr, sError))
	{
		AppendError(sError, "Error loading effect");
		return false;
	}
	return true;
}

bool LoadEffectFile(const char* pszFilename, CSpellMgr& SpellMgr, const CFxMgr& FxMgr,
	CTreeCtrl* pEffectTree, CTreeCtrl* pPrefabTree, CString& sError)
{
	CWaitCursor WaitCursor;
	if (!FxMgr.IsLoaded())
	{
		AppendError(sError, "No ClientFX DLL was loaded");
		return false;
	}

	CLTANode Root;
	CLTALoadOnlyAlloc Allocator(0x40000);
	if (!CLTANodeReader::LoadEntireFile(pszFilename, CLTAUtil::IsFileCompressed(pszFilename), &Root, &Allocator))
	{
		AppendError(sError, "Failed to load the file from disk into memory");
		Root.Free(&Allocator);
		return false;
	}
	if (!CheckVersion(&Root))
	{
		AppendError(sError, "Invalid file version");
		Root.Free(&Allocator);
		return false;
	}

	CLTANode* pPrefabs = CLTAUtil::ShallowFindList(&Root, "prefab-tree");
	if (pPrefabs)
	{
		for (uint32 nChild = 1; nChild < pPrefabs->GetNumElements(); nChild++)
		{
			if (!LoadPrefabTree(pPrefabs->GetElement(nChild), SpellMgr, NULL, pPrefabTree, FxMgr, sError))
			{
				AppendError(sError, "Failed loading prefab tree");
				Root.Free(&Allocator);
				return false;
			}
		}
	}
	else if (pPrefabTree)
		pPrefabTree->InsertItem("[Prefabs]", 0, 1, NULL);

	CLTANode* pEffects = CLTAUtil::ShallowFindList(&Root, "effect-tree");
	if (!pEffects)
	{
		AppendError(sError, "No effect list found in the file");
		Root.Free(&Allocator);
		return false;
	}
	for (uint32 nChild = 1; nChild < pEffects->GetNumElements(); nChild++)
	{
		if (!LoadEffectTree(pEffects->GetElement(nChild), SpellMgr, NULL, pEffectTree, FxMgr, sError))
		{
			AppendError(sError, "Failed loading effect tree");
			Root.Free(&Allocator);
			return false;
		}
	}
	Root.Free(&Allocator);
	return true;
}
