#ifndef __EFFECTPROPERTY_H__
#define __EFFECTPROPERTY_H__

#include <string.h>
#include <vector>
#include "ltbasedefs.h"
#include "ltstrutils.h"
#include "fxedinterface.h"

// The key type name is inferred from its use in the property curves.
struct SEffectPropertyKey
{
	SEffectPropertyKey() { memset(this, 0, sizeof(*this)); }

	float m_fTime;
	UEffectPropertyData m_uData;
	bool m_bSelected;	// selected in the function curve window (name ours)
};

class CEffectProperty
{
public:
	CEffectProperty(const CEffectPropertyDesc* pDesc);

	const CEffectPropertyDesc* GetDesc() const { return m_pDesc; }
	uint32 GetNumKeys() const { return m_Keys.size(); }
	SEffectPropertyKey* GetKey(uint32 nIndex);
	const SEffectPropertyKey* GetKey(uint32 nIndex) const;
	void RemoveKey(uint32 nIndex);
	void RemoveAllKeys() { m_Keys.clear(); }	// (name ours)
	void AddKey(const SEffectPropertyKey& Key);
	void AddKey(float fTime);
	void SortKeys();

private:
	static bool CompareKeys(const SEffectPropertyKey& lhs, const SEffectPropertyKey& rhs);

	const CEffectPropertyDesc* m_pDesc;
	std::vector<SEffectPropertyKey> m_Keys;
};

bool IsValidProperty(const CEffectProperty* pProperty);
int32 FindEnumValue(const char* pszList, const char* pszValue);
void ValidateProperty(CEffectProperty* pProperty);

#endif
