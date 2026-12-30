// The values of an attribute, as text. (Class, file and member names are ours; the accessor GetValueArray of
// CGDBEditAttrib is named in the 2007 build.)
#ifndef __GDBEDITVALUEARRAY_H__
#define __GDBEDITVALUEARRAY_H__

#include <string>
#include <vector>
#include "GDBEditRef.h"

class CGDBEditValueArray : public CGDBEditRef
{
public:
	CGDBEditValueArray() {}
	virtual ~CGDBEditValueArray();

	void	Clear();
	bool	AddValue(const wchar_t* szValue);
	bool	InsertValue(uint32 nIndex, const wchar_t* szValue)
	{
		m_aValues.insert(m_aValues.begin() + nIndex, szValue);
		return true;
	}
	bool	DeleteValue(uint32 nIndex)
	{
		if (nIndex >= m_aValues.size())
			return false;
		m_aValues.erase(m_aValues.begin() + nIndex);
		return true;
	}

	bool	SetValue(uint32 nIndex, const wchar_t* szValue)
	{
		if (nIndex >= m_aValues.size())
			return AddValue(szValue);
		m_aValues[nIndex] = szValue;
		return true;
	}
	std::vector<std::wstring>&	GetValueList() { return m_aValues; }
	uint32	GetNumValues() const { return (uint32)m_aValues.size(); }

	std::vector<std::wstring>	m_aValues;
};

#endif
