//------------------------------------------------------------------
//
//   MODULE  : CLIPBOARD.CPP
//
//   PURPOSE : Implements class CClipboard
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "Clipboard.h"

CClipboard::CClipboard()
{
	m_pKey = NULL;
	m_pPropertySet = NULL;
	m_pProperty = NULL;
}

CKey* CClipboard::GetKey()
{
	return m_pKey;
}

CEffectPropertySet* CClipboard::GetPropertySet()
{
	return m_pPropertySet;
}

CEffectProperty* CClipboard::GetProperty()
{
	return m_pProperty;
}

CClipboard::~CClipboard()
{
	delete m_pKey;
	m_pKey = NULL;

	delete m_pProperty;
	m_pProperty = NULL;

	delete m_pPropertySet;
	m_pPropertySet = NULL;
}

bool CClipboard::SetKey(const CKey *pKey)
{
	if (!pKey)
		return false;

	delete m_pKey;
	m_pKey = NULL;

	m_pKey = pKey->Clone();
	if (m_pKey)
	{
		m_pKey->SetID(0);
		m_pKey->SetTrack(0);
		return true;
	}
	return false;
}

bool CClipboard::SetPropertySet(const CEffectPropertySet *pPropertySet)
{
	if (!pPropertySet)
		return false;

	delete m_pPropertySet;
	m_pPropertySet = NULL;

	m_pPropertySet = new CEffectPropertySet(*pPropertySet);
	return true;
}

void CClipboard::SetProperty(const CEffectProperty *pProperty)
{
	delete m_pProperty;
	m_pProperty = NULL;

	if (pProperty)
		m_pProperty = new CEffectProperty(*pProperty);
}
