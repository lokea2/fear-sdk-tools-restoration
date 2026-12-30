// AssetSourceConfig.cpp : which files belong to the asset database, read from the project file
//

#include "stdafx.h"
#include "AssetSourceConfig.h"
#include "UnicodeFileParse.h"

bool CAssetSourceConfig::Load(LPCTSTR szFile)
{
	CUnicodeFileParse_ReadOnly Parser;
	if(!Parser.Import(szFile))
		return false;

	for(uint32 nSection = 0; nSection < Parser.GetSections().size(); nSection++)
	{
		const CUnicodeFileParse_ReadOnly::SSection& Section = Parser.GetSections()[nSection];
		const CUnicodeFileParse_ReadOnly::TKeyList& Keys = Section.m_Keys;

		if(LTStrICmp(Section.GetName(), L"Dependency Files") == 0)
		{
			for(uint32 nKey = 0; nKey < Keys.size(); nKey++)
			{
				const CUnicodeFileParse_ReadOnly::SKey& Key = Keys[nKey];

				SFileType Type;
				Type.m_sName = Key.GetName();
				TokenizeString(Key.GetValue(), Type.m_Extensions, L";");
				m_DependencyFiles.push_back(Type);
			}
		}
		else if(LTStrICmp(Section.GetName(), L"Resource Files") == 0)
		{
			for(uint32 nKey = 0; nKey < Keys.size(); nKey++)
			{
				const CUnicodeFileParse_ReadOnly::SKey& Key = Keys[nKey];

				SFileType Type;
				Type.m_sName = Key.GetName();
				TokenizeString(Key.GetValue(), Type.m_Extensions, L";");
				m_ResourceFiles.push_back(Type);
			}
		}
	}

	return true;
}
