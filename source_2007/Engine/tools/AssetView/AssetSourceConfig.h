// AssetSourceConfig.h : which files belong to the asset database, read from the project file
// (the names of the file and of the class are ours)

#ifndef __ASSETSOURCECONFIG_H__
#define __ASSETSOURCECONFIG_H__

#include "TokenStringUtils.h"

class CAssetSourceConfig
{
public:

	//a type of files and the extensions that it has
	struct SFileType
	{
		std::wstring	m_sName;
		TWStringTokens	m_Extensions;
	};
	typedef std::vector<SFileType> TFileTypeList;

	bool			Load(LPCTSTR szFile);

	TFileTypeList	m_DependencyFiles;		//the asset libraries
	TFileTypeList	m_ResourceFiles;		//files that are resources themselves
};

#endif  // __ASSETSOURCECONFIG_H__
