// Filename inferred from the property and curve validation routines.
#include "stdafx.h"
#include "EffectPropertySet.h"

static void GetPropertyRange(const char* pszInfo, bool& bMin, float& fMin, bool& bMax, float& fMax)
{
	bMax = false;
	bMin = false;
	fMax = 0.0f;
	fMin = 0.0f;

	CString sRange(pszInfo);
	int nSeparator = sRange.Find(';');
	if (nSeparator == -1)
		return;

	CString sMin = sRange.Left(nSeparator);
	CString sMax = sRange.Mid(nSeparator + 1);
	if (!sMin.IsEmpty())
	{
		bMin = true;
		fMin = (float)atof(sMin);
	}
	if (!sMax.IsEmpty())
	{
		bMax = true;
		fMax = (float)atof(sMax);
	}
}

static int32 RoundToInt(float fValue)
{
	if (fValue < 0.0f)
		return (int32)(fValue - 0.5f);
	return (int32)(fValue + 0.5f);
}

int32 FindEnumValue(const char* pszList, const char* pszValue)
{
	CString sList(pszList);
	CString sValue(pszValue);
	sValue.TrimLeft();
	sValue.TrimRight();

	int32 nValue = 0;
	while (!sList.IsEmpty())
	{
		int nComma = sList.Find(',');
		CString sItem = (nComma == -1) ? sList : sList.Left(nComma);
		sList = (nComma == -1) ? "" : (const char*)sList.Mid(nComma + 1);
		sItem.TrimLeft();
		sItem.TrimRight();
		if (sItem.CompareNoCase(sValue) == 0)
			return nValue;
		++nValue;
	}
	return -1;
}

bool IsValidProperty(const CEffectProperty* pProperty)
{
	if (pProperty && pProperty->GetDesc())
	{
		CEffectPropertyDesc::EPropType eType = pProperty->GetDesc()->m_eType;
		if (eType != CEffectPropertyDesc::ePropType_Invalid && eType != CEffectPropertyDesc::ePropType_UI)
			return true;
	}
	return false;
}

void ValidateEnum(CEffectProperty* pProperty)
{
	if (!pProperty || !pProperty->GetDesc() ||
		pProperty->GetDesc()->m_eType != CEffectPropertyDesc::ePropType_Enum)
		return;

	const char* pszList = pProperty->GetDesc()->m_pszInfoString;
	for (uint32 nKey = 0; nKey < pProperty->GetNumKeys(); nKey++)
	{
		SEffectPropertyKey* pKey = pProperty->GetKey(nKey);
		if (FindEnumValue(pszList, pKey->m_uData.m_pszStringVal) == -1)
			pKey->m_uData = pProperty->GetDesc()->m_uDefault;
	}
}

void ValidateKeyTimes(CEffectProperty* pProperty)
{
	if (!pProperty || !pProperty->GetDesc() ||
		pProperty->GetDesc()->m_eType == CEffectPropertyDesc::ePropType_UI)
		return;

	pProperty->SortKeys();
	if (!pProperty->GetNumKeys())
		pProperty->AddKey(0.0f);

	if (pProperty->GetDesc()->m_bFunctionCurve)
	{
		pProperty->GetKey(0)->m_fTime = 0.0f;
		if (pProperty->GetDesc()->m_bInterpolated)
		{
			if (pProperty->GetNumKeys() == 1)
				pProperty->AddKey(1.0f);
			else
				pProperty->GetKey(pProperty->GetNumKeys() - 1)->m_fTime = 1.0f;
		}
	}
	else
	{
		while (pProperty->GetNumKeys() > 1)
			pProperty->RemoveKey(1);
		if (pProperty->GetKey(0))
			pProperty->GetKey(0)->m_fTime = 0.0f;
	}
	pProperty->SortKeys();
}

void ValidateRange(CEffectProperty* pProperty)
{
	if (!pProperty || !pProperty->GetDesc())
		return;

	const CEffectPropertyDesc* pDesc = pProperty->GetDesc();
	CEffectPropertyDesc::EPropType eType = pDesc->m_eType;
	if (eType < CEffectPropertyDesc::ePropType_Int ||
		(eType > CEffectPropertyDesc::ePropType_Float && eType != CEffectPropertyDesc::ePropType_Vector))
		return;

	bool bMin, bMax;
	float fMin, fMax;
	GetPropertyRange(pDesc->m_pszInfoString, bMin, fMin, bMax, fMax);

	for (uint32 nKey = 0; nKey < pProperty->GetNumKeys(); nKey++)
	{
		SEffectPropertyKey* pKey = pProperty->GetKey(nKey);
		switch (pProperty->GetDesc()->m_eType)
		{
			case CEffectPropertyDesc::ePropType_Int:
				if (bMin)
					pKey->m_uData.m_nIntVal = LTMAX(RoundToInt(fMin), pKey->m_uData.m_nIntVal);
				if (bMax)
					pKey->m_uData.m_nIntVal = LTMIN(RoundToInt(fMax), pKey->m_uData.m_nIntVal);
				break;
			case CEffectPropertyDesc::ePropType_Float:
				if (bMin)
					pKey->m_uData.m_fFloatVal = LTMAX(fMin, pKey->m_uData.m_fFloatVal);
				if (bMax)
					pKey->m_uData.m_fFloatVal = LTMIN(fMax, pKey->m_uData.m_fFloatVal);
				break;
			case CEffectPropertyDesc::ePropType_Vector:
				if (bMin)
					pKey->m_uData.m_fVectorVal[0] = LTMAX(fMin, pKey->m_uData.m_fVectorVal[0]);
				if (bMax)
					pKey->m_uData.m_fVectorVal[0] = LTMIN(fMax, pKey->m_uData.m_fVectorVal[0]);
				if (bMin)
					pKey->m_uData.m_fVectorVal[1] = LTMAX(fMin, pKey->m_uData.m_fVectorVal[1]);
				if (bMax)
					pKey->m_uData.m_fVectorVal[1] = LTMIN(fMax, pKey->m_uData.m_fVectorVal[1]);
				if (bMin)
					pKey->m_uData.m_fVectorVal[2] = LTMAX(fMin, pKey->m_uData.m_fVectorVal[2]);
				if (bMax)
					pKey->m_uData.m_fVectorVal[2] = LTMIN(fMax, pKey->m_uData.m_fVectorVal[2]);
				break;
		}
	}
}

void ValidateProperty(CEffectProperty* pProperty)
{
	ValidateKeyTimes(pProperty);
	ValidateRange(pProperty);
	ValidateEnum(pProperty);
}

void CreateDefaultProperties(CEffectPropertySet* pSet)
{
	if (!pSet || !pSet->GetTypeDesc())
		return;

	CEffectPropertySet* pRoot = pSet;
	while (pRoot->GetBase())
		pRoot = pRoot->GetBase();

	for (uint32 nProp = 0; nProp < pRoot->GetNumProps(); nProp++)
	{
		if (!pRoot->GetPropertyDirect(nProp))
		{
			const CEffectPropertyDesc* pDesc = &pRoot->GetTypeDesc()->m_pProperties[nProp];
			CEffectProperty* pProperty = new CEffectProperty(pDesc);
			if (pProperty)
			{
				ValidateKeyTimes(pProperty);
				pRoot->SetProperty(pProperty);
			}
		}
	}
}

void ValidateProperties(CEffectPropertySet* pSet)
{
	if (pSet)
	{
		for (uint32 nProp = 0; nProp < pSet->GetNumProps(); nProp++)
			ValidateProperty(pSet->GetProperty(nProp));
	}
}
