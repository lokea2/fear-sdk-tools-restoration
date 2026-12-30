#include "stdafx.h"
#include "EffectPropertySet.h"
#include "ltassert.h"

CEffectPropertySet::CEffectPropertySet(const CEffectTypeDesc* pTypeDesc) :
	m_pBase(NULL),
	m_pTypeDesc(pTypeDesc)
{
#line 9 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\EffectPropertySet.cpp"
	LTASSERT(m_pTypeDesc, "Error: Invalid type description used to create a property set");
#line 12 "EffectPropertySet.cpp"
	uint32 nProps = GetNumProps();
	m_Props.resize(nProps, NULL);
	for (std::vector<CEffectProperty*>::iterator i = m_Props.begin(); i != m_Props.end(); ++i)
		*i = NULL;
}

CEffectPropertySet::CEffectPropertySet(const CEffectPropertySet& Other) :
	m_pBase(NULL),
	m_pTypeDesc(NULL)
{
	*this = Other;
}

CEffectPropertySet::~CEffectPropertySet()
{
	ClearProperties();
}

void CEffectPropertySet::ClearProperties()
{
	for (std::vector<CEffectProperty*>::iterator i = m_Props.begin(); i != m_Props.end(); ++i)
	{
		delete *i;
		*i = NULL;
	}
}

uint32 CEffectPropertySet::GetNumProps() const
{
#line 37 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\EffectPropertySet.cpp"
	LTASSERT(m_pTypeDesc, "Error: No associated type description for this property set");
#line 37 "EffectPropertySet.cpp"
	return m_pTypeDesc->m_nNumProperties;
}

CEffectProperty* CEffectPropertySet::GetPropertyDirect(uint32 nIndex) const
{
#line 132 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\EffectPropertySet.cpp"
	LTASSERT(nIndex < GetNumProps(), "Error: Invalid index specified to GetPropertyDirect");
#line 45 "EffectPropertySet.cpp"
	return m_Props[nIndex];
}

CEffectProperty* CEffectPropertySet::GetProperty(uint32 nIndex) const
{
	const CEffectPropertySet* pSet = this;
	while (pSet)
	{
		if (pSet->GetPropertyDirect(nIndex))
			return pSet->GetPropertyDirect(nIndex);
		pSet = pSet->m_pBase;
	}
	return NULL;
}

bool CEffectPropertySet::SetBase(CEffectPropertySet* pBase)
{
	if (pBase && pBase->m_pTypeDesc != m_pTypeDesc)
		return false;
	m_pBase = pBase;
	return true;
}

CString CEffectPropertySet::GetDisplayName() const
{
	CString sName;
	if (!m_sName.IsEmpty())
	{
		sName += m_sName;
		sName += " - ";
	}
	sName += m_pTypeDesc ? m_pTypeDesc->m_pszName : "Unknown";
	return sName;
}

CEffectPropertySet* CEffectPropertySet::GetBase() const
{
	return m_pBase;
}

bool CEffectPropertySet::SetProperty(CEffectProperty* pProperty)
{
	if (!pProperty)
		return false;

	for (uint32 nProp = 0; nProp < m_pTypeDesc->m_nNumProperties; nProp++)
	{
		if (pProperty->GetDesc() == &m_pTypeDesc->m_pProperties[nProp])
		{
			m_Props[nProp] = pProperty;
			return true;
		}
	}
	return false;
}

bool CEffectPropertySet::OverrideProperty(uint32 nIndex)
{
	if (nIndex >= m_Props.size())
		return false;

	if (!GetPropertyDirect(nIndex))
	{
		CEffectProperty* pProperty = GetProperty(nIndex);
		if (pProperty)
			m_Props[nIndex] = new CEffectProperty(*pProperty);
	}
	return true;
}

bool CEffectPropertySet::ResetProperty(uint32 nIndex)
{
	if (nIndex >= m_Props.size())
		return false;
	if (!m_pBase)
		return false;

	delete m_Props[nIndex];
	m_Props[nIndex] = NULL;
	return true;
}

bool CEffectPropertySet::Disconnect()
{
	for (uint32 nProp = 0; nProp < GetNumProps(); nProp++)
		OverrideProperty(nProp);
	m_pBase = NULL;
	return true;
}

bool CEffectPropertySet::DisconnectFrom(const CEffectPropertySet* pBase)
{
	if (!pBase || !m_pBase)
		return false;

	if (m_pBase == pBase)
	{
		if (!Disconnect())
			return false;
		return true;
	}
	return m_pBase->DisconnectFrom(pBase);
}

CEffectPropertySet& CEffectPropertySet::operator=(const CEffectPropertySet& Other)
{
	if (this == &Other)
		return *this;

	const CEffectPropertySet* pSet = &Other;
	while (pSet)
	{
		if (this == pSet)
		{
#line 244 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\EffectPropertySet.cpp"
			LTERROR("Error: Assigning a parent to a child");
		}
		pSet = pSet->m_pBase;
	}

	ClearProperties();
	m_sName = Other.m_sName;
	m_pBase = Other.m_pBase;
	m_pTypeDesc = Other.m_pTypeDesc;
	m_Props.resize(Other.m_Props.size());
	for (uint32 nProp = 0; nProp < GetNumProps(); nProp++)
	{
		m_Props[nProp] = NULL;
		const CEffectProperty* pProperty = Other.m_Props[nProp];
		if (pProperty)
			m_Props[nProp] = new CEffectProperty(*pProperty);
	}
	return *this;
}
