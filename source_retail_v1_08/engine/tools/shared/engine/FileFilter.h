//-----------------------------------------------------------------------------------------
// FileFilter.h
//
// Builds the filter strings used by the file dialogs from the resource extensions of the
// product, see resourceextensions.h. (The original name of this file is not known.)
//
//-----------------------------------------------------------------------------------------
#ifndef __FILEFILTER_H__
#define __FILEFILTER_H__

#include "ltbasedefs.h"
#include <string>

//the different file types that can be placed in a filter
enum EFileFilter
{
	eFileFilter_All,
	eFileFilter_World,
	eFileFilter_WorldPacked,
	eFileFilter_Model,
	eFileFilter_ModelPacked,
	eFileFilter_Effect,
	eFileFilter_EffectPacked,
	eFileFilter_Key,
	eFileFilter_TextureSource,
	eFileFilter_Material,
	eFileFilter_MaterialDependency,
	eFileFilter_TextureAnim,
	eFileFilter_TextureAnimDependency,
	eFileFilter_Video,
	eFileFilter_Shader,
	eFileFilter_ShaderAll,
	eFileFilter_Sound,
	eFileFilter_WorldCompressed,
	eFileFilter_WorldUncompressed,
	eFileFilter_ModelCompressed,
	eFileFilter_ModelUncompressed,
	eFileFilter_EffectCompressed,
	eFileFilter_EffectUncompressed,
	eFileFilter_KeyCompressed,
	eFileFilter_KeyUncompressed,
	eFileFilter_AllSupported,
	eFileFilter_GameDatabase,
	eFileFilter_GameDatabasePacked,
	eFileFilter_GameDatabaseDependency,
	eFileFilter_StringEdit,
	eFileFilter_StringEditPacked,
	eFileFilter_StringEditPackLocation,
	eFileFilter_StringEditDependency,
	eFileFilter_Archive,
	eFileFilter_ArchiveScript,
	eFileFilter_TextureResource,
	eFileFilter_TextureAnimResource,
	eFileFilter_MaterialResource,
	eFileFilter_ShaderResource,
	eFileFilter_VideoResource,
	eFileFilter_SoundResource,
	eFileFilter_SoundXWB,
	eFileFilter_AssetDatabase,
};

//builds a filter string for a file dialog. This takes the number of filters followed by
//that many EFileFilter values, and fills in the string with the filters in that order
void BuildFileFilter(std::string& sFilter, uint32 nNumFilters, ...);
void BuildFileFilter(std::wstring& sFilter, uint32 nNumFilters, ...);

#endif
