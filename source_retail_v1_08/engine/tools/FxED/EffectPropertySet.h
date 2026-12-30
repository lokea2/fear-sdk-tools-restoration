#ifndef __EFFECTPROPERTYSET_H__
#define __EFFECTPROPERTYSET_H__

#include <afx.h>
#include "EffectProperty.h"

class CEffectPropertySet
{
public:
	CEffectPropertySet(const CEffectTypeDesc* pTypeDesc);
	CEffectPropertySet(const CEffectPropertySet& Other);
	~CEffectPropertySet();

	CEffectPropertySet& operator=(const CEffectPropertySet& Other);

	const CString& GetName() const { return m_sName; }
	int CompareName(const char* pszName) const { return m_sName.CompareNoCase(pszName); }
	void SetName(const char* pszName) { m_sName = pszName; }
	void SetName(const CString& sName) { m_sName = sName; }
	CString GetDisplayName() const;		// "name - type" (name ours)
	const CEffectTypeDesc* GetTypeDesc() const { return m_pTypeDesc; }
	CEffectPropertySet* GetBase() const;
	bool SetBase(CEffectPropertySet* pBase);

	uint32 GetNumProps() const;
	CEffectProperty* GetPropertyDirect(uint32 nIndex) const;
	CEffectProperty* GetProperty(uint32 nIndex) const;
	bool SetProperty(CEffectProperty* pProperty);
	void ClearProperties();

	// Own copies of the properties that come from the base (names ours)
	bool OverrideProperty(uint32 nIndex);
	bool ResetProperty(uint32 nIndex);
	bool Disconnect();
	bool DisconnectFrom(const CEffectPropertySet* pBase);

private:
	CString m_sName;
	CEffectPropertySet* m_pBase;
	const CEffectTypeDesc* m_pTypeDesc;
	std::vector<CEffectProperty*> m_Props;
};

void CreateDefaultProperties(CEffectPropertySet* pSet);
void ValidateProperties(CEffectPropertySet* pSet);

#endif
