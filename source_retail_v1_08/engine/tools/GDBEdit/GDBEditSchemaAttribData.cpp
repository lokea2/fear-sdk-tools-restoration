// What the schema says about an attribute.
// (The file name is ours: the code stands between GDBEditSchema.cpp and GDBEditSchemaAttribDataMgr.cpp in the executable.)
#include "stdafx.h"
#include "GDBEditSchemaAttribData.h"

void CGDBEditSchemaAttribData::ParseData(const wchar_t* szData, wchar_t chDelimiter)
{
	uint32 nOffset = 0;
	std::wstring sItem;
	while (szData[nOffset])
	{
		const wchar_t* szNext = wcschr(szData + nOffset, chDelimiter);
		if (szNext)
		{
			uint32 nLength = szNext - (szData + nOffset);
			sItem.assign(szData + nOffset, nLength);
			nOffset += nLength + 1;
		}
		else
		{
			sItem = szData + nOffset;
			nOffset += sItem.length();
		}
		ParseDataItem(sItem.c_str());
	}
}

CGDBEditSchemaAttribData::~CGDBEditSchemaAttribData()
{
}
