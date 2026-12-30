// The values of an attribute. (The file name is ours: the two functions lie before GDBEditMgr.cpp in the exe.)
#include "stdafx.h"
#include "GDBEditValueArray.h"

CGDBEditValueArray::~CGDBEditValueArray()
{
	Clear();
}

void CGDBEditValueArray::Clear()
{
	m_aValues.resize(0);
}

bool CGDBEditValueArray::AddValue(const wchar_t* szValue)
{
	m_aValues.push_back(szValue);
	return true;
}
