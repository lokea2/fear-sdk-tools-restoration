#include "stdafx.h"
#include <afx.h>
#include <algorithm>
#include "EffectProperty.h"
#include "ltassert.h"

CEffectProperty::CEffectProperty(const CEffectPropertyDesc* pDesc) :
	m_pDesc(pDesc)
{
#line 22 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\EffectProperty.cpp"
	LTASSERT(pDesc, "Error: Null property description used");
#line 13 "EffectProperty.cpp"
}

SEffectPropertyKey* CEffectProperty::GetKey(uint32 nIndex)
{
	if (nIndex >= m_Keys.size())
		return NULL;
	return &m_Keys[nIndex];
}

const SEffectPropertyKey* CEffectProperty::GetKey(uint32 nIndex) const
{
	if (nIndex >= m_Keys.size())
		return NULL;
	return &m_Keys[nIndex];
}

void CEffectProperty::RemoveKey(uint32 nIndex)
{
	if (nIndex < m_Keys.size())
		m_Keys.erase(m_Keys.begin() + nIndex);
}

void CEffectProperty::AddKey(const SEffectPropertyKey& Key)
{
	m_Keys.push_back(Key);
	SortKeys();
}

void CEffectProperty::AddKey(float fTime)
{
	SEffectPropertyKey Key;
	Key.m_fTime = fTime;
	Key.m_uData = GetDesc()->m_uDefault;
	AddKey(Key);
}

bool CEffectProperty::CompareKeys(const SEffectPropertyKey& lhs, const SEffectPropertyKey& rhs)
{
	return lhs.m_fTime < rhs.m_fTime;
}

void CEffectProperty::SortKeys()
{
	std::stable_sort(m_Keys.begin(), m_Keys.end(), CompareKeys);
}
