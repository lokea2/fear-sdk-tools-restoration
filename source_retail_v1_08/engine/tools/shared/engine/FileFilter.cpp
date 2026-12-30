//-----------------------------------------------------------------------------------------
// FileFilter.cpp
//
// Builds the filter strings used by the file dialogs from the resource extensions of the
// product.
//
// NOTE: The names of this file and of its header are ours. The list of the include files was found
// by matching (it decides the registers of the string constants), the original list is not known.
//
//-----------------------------------------------------------------------------------------
#include "ltmodule.h"
#include <string>
#include "FileFilter.h"
#include "resourceextensions.h"

void BuildFileFilter(std::string& sFilter, uint32 nNumFilters, ...)
{
	sFilter.clear();

	va_list FilterList;
	va_start(FilterList, nNumFilters);

	for(uint32 nCurrFilter = 0; nCurrFilter < nNumFilters; nCurrFilter++)
	{
		EFileFilter eFilter = va_arg(FilterList, EFileFilter);

		char szFilter[256];
		LTStrCpy(szFilter, "", LTARRAYSIZE(szFilter));

		switch(eFilter)
		{
			case eFileFilter_All:
				LTStrCpy(szFilter, "All Files (*.*)|*.*|", LTARRAYSIZE(szFilter));
				break;
			case eFileFilter_World:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s World Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_WORLD_COMPRESSED, RESEXT_WORLD_UNCOMPRESSED, RESEXT_WORLD_COMPRESSED, RESEXT_WORLD_UNCOMPRESSED);
				break;
			case eFileFilter_WorldPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Packed World Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_WORLD_PACKED, RESEXT_WORLD_PACKED);
				break;
			case eFileFilter_WorldCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Compressed World Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_WORLD_COMPRESSED, RESEXT_WORLD_COMPRESSED);
				break;
			case eFileFilter_WorldUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Uncompressed World Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_WORLD_UNCOMPRESSED, RESEXT_WORLD_UNCOMPRESSED);
				break;
			case eFileFilter_Model:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Model Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_MODEL_COMPRESSED, RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_COMPRESSED, RESEXT_MODEL_UNCOMPRESSED);
				break;
			case eFileFilter_ModelCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Compressed Model Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_MODEL_COMPRESSED, RESEXT_MODEL_COMPRESSED);
				break;
			case eFileFilter_ModelUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Uncompressed Model Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_UNCOMPRESSED);
				break;
			case eFileFilter_ModelPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Packed Model Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_MODEL_PACKED, RESEXT_MODEL_PACKED);
				break;
			case eFileFilter_Effect:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Effect Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_EFFECT_COMPRESSED, RESEXT_EFFECT_UNCOMPRESSED, RESEXT_EFFECT_COMPRESSED, RESEXT_EFFECT_UNCOMPRESSED);
				break;
			case eFileFilter_EffectCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Compressed Effect Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_EFFECT_COMPRESSED, RESEXT_EFFECT_COMPRESSED);
				break;
			case eFileFilter_EffectUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Uncompressed Effect Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_EFFECT_UNCOMPRESSED, RESEXT_EFFECT_UNCOMPRESSED);
				break;
			case eFileFilter_EffectPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Packed Effect Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_EFFECT_PACKED, RESEXT_EFFECT_PACKED);
				break;
			case eFileFilter_Key:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Key Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_KEY_COMPRESSED, RESEXT_KEY_UNCOMPRESSED, RESEXT_KEY_COMPRESSED, RESEXT_KEY_UNCOMPRESSED);
				break;
			case eFileFilter_KeyCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Compressed Key Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_KEY_COMPRESSED, RESEXT_KEY_COMPRESSED);
				break;
			case eFileFilter_KeyUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Uncompressed Key Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_KEY_UNCOMPRESSED, RESEXT_KEY_UNCOMPRESSED);
				break;
			case eFileFilter_TextureSource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Texture Source Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_TEXTURE, RESEXT_TEXTURE);
				break;
			case eFileFilter_Material:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Material Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_MATERIAL, RESEXT_MATERIAL);
				break;
			case eFileFilter_MaterialDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Material Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_MATERIAL_DEPENDENCY_COMPRESSED, RESEXT_MATERIAL_DEPENDENCY_UNCOMPRESSED, RESEXT_MATERIAL_DEPENDENCY_COMPRESSED, RESEXT_MATERIAL_DEPENDENCY_UNCOMPRESSED);
				break;
			case eFileFilter_TextureAnim:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Texture Animation Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_TEXTUREANIM, RESEXT_TEXTUREANIM);
				break;
			case eFileFilter_TextureAnimDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Texture Animation Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_TEXTUREANIM_DEPENDENCY_COMPRESSED, RESEXT_TEXTUREANIM_DEPENDENCY_UNCOMPRESSED, RESEXT_TEXTUREANIM_DEPENDENCY_COMPRESSED, RESEXT_TEXTUREANIM_DEPENDENCY_UNCOMPRESSED);
				break;
			case eFileFilter_Video:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Video Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_VIDEO_BINK, RESEXT_VIDEO_BINK);
				break;
			case eFileFilter_Shader:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Shader Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_SHADER_SOURCE, RESEXT_SHADER_SOURCE);
				break;
			case eFileFilter_ShaderAll:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Shader Files (*.%s;*.%s;*.%s)|*.%s;*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_SHADER_SOURCE, RESEXT_SHADER_INTERNAL, RESEXT_SHADER_HEADER, RESEXT_SHADER_SOURCE, RESEXT_SHADER_INTERNAL, RESEXT_SHADER_HEADER);
				break;
			case eFileFilter_Sound:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Sound Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_SOUND, RESEXT_SOUND);
				break;
			case eFileFilter_AllSupported:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "All Supported Files |*.%s;*.%s;*.%s;*.%s;*.%s;*.%s;*.%s;*.%s|",
					RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_COMPRESSED, RESEXT_WORLD_UNCOMPRESSED, RESEXT_WORLD_COMPRESSED, RESEXT_EFFECT_UNCOMPRESSED, RESEXT_EFFECT_COMPRESSED, RESEXT_KEY_UNCOMPRESSED, RESEXT_KEY_COMPRESSED);
				break;
			case eFileFilter_GameDatabase:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "Game Database Root Files (*.%s)|*.%s|",
					RESEXT_GAMEDATABASE_SOURCE, RESEXT_GAMEDATABASE_SOURCE);
				break;
			case eFileFilter_GameDatabasePacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "Game Database Packed Files (*.%s)|*.%s|",
					RESEXT_GAMEDATABASE_PACKED, RESEXT_GAMEDATABASE_PACKED);
				break;
			case eFileFilter_GameDatabaseDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "Game Database Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED, RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED, RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED, RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED);
				break;
			case eFileFilter_StringEdit:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "StringEdit Source Files (*.%s)|*.%s|",
					RESEXT_STRINGEDIT_SOURCE, RESEXT_STRINGEDIT_SOURCE);
				break;
			case eFileFilter_StringEditPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "StringEdit Packed Files (*.%s)|*.%s|",
					RESEXT_STRINGEDIT_PACKED, RESEXT_STRINGEDIT_PACKED);
				break;
			case eFileFilter_StringEditPackLocation:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "StringEdit Pack Location Files (*.%s)|*.%s|",
					RESEXT_STRINGEDIT_PACKLOC, RESEXT_STRINGEDIT_PACKLOC);
				break;
			case eFileFilter_StringEditDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "StringEdit Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED, RESEXT_STRINGEDIT_DEPENDENCY_UNCOMPRESSED, RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED, RESEXT_STRINGEDIT_DEPENDENCY_UNCOMPRESSED);
				break;
			case eFileFilter_Archive:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "Archive Files (*.%s)|*.%s|",
					RESEXT_ARCHIVE, RESEXT_ARCHIVE);
				break;
			case eFileFilter_ArchiveScript:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "Archive Script Files (*.%s)|*.%s|",
					RESEXT_ARCHIVE_SCRIPT, RESEXT_ARCHIVE_SCRIPT);
				break;
			case eFileFilter_TextureResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Texture Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_TEXTURE_COMPRESSED, RESEXT_TEXTURE_UNCOMPRESSED, RESEXT_TEXTURE_COMPRESSED, RESEXT_TEXTURE_UNCOMPRESSED);
				break;
			case eFileFilter_TextureAnimResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Texture Animation Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_TEXTUREANIM_COMPRESSED, RESEXT_TEXTUREANIM_UNCOMPRESSED, RESEXT_TEXTUREANIM_COMPRESSED, RESEXT_TEXTUREANIM_UNCOMPRESSED);
				break;
			case eFileFilter_MaterialResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Material Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_MATERIAL_COMPRESSED, RESEXT_MATERIAL_UNCOMPRESSED, RESEXT_MATERIAL_COMPRESSED, RESEXT_MATERIAL_UNCOMPRESSED);
				break;
			case eFileFilter_ShaderResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Shader Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_SHADER_COMPRESSED, RESEXT_SHADER_UNCOMPRESSED, RESEXT_SHADER_COMPRESSED, RESEXT_SHADER_UNCOMPRESSED);
				break;
			case eFileFilter_VideoResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Video Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_VIDEO_COMPRESSED, RESEXT_VIDEO_UNCOMPRESSED, RESEXT_VIDEO_COMPRESSED, RESEXT_VIDEO_UNCOMPRESSED);
				break;
			case eFileFilter_SoundResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Sound Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_GAMENAME, RESEXT_SOUND_COMPRESSED, RESEXT_SOUND_UNCOMPRESSED, RESEXT_SOUND_COMPRESSED, RESEXT_SOUND_UNCOMPRESSED);
				break;
			case eFileFilter_SoundXWB:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s XAct Sound Resource Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_SOUND_XWB, RESEXT_SOUND_XWB);
				break;
			case eFileFilter_AssetDatabase:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), "%s Asset Database Files (*.%s)|*.%s|",
					RESEXT_GAMENAME, RESEXT_ASSETDATABASE_SOURCE, RESEXT_ASSETDATABASE_SOURCE);
				break;
			default:
				break;
		}

		sFilter += szFilter;
	}

	va_end(FilterList);

	//terminate the filter list
	sFilter += '|';
}

void BuildFileFilter(std::wstring& sFilter, uint32 nNumFilters, ...)
{
	sFilter.clear();

	va_list FilterList;
	va_start(FilterList, nNumFilters);

	for(uint32 nCurrFilter = 0; nCurrFilter < nNumFilters; nCurrFilter++)
	{
		EFileFilter eFilter = va_arg(FilterList, EFileFilter);

		wchar_t szFilter[256];
		LTStrCpy(szFilter, L"", LTARRAYSIZE(szFilter));

		switch(eFilter)
		{
			case eFileFilter_All:
				LTStrCpy(szFilter, L"All Files (*.*)|*.*|", LTARRAYSIZE(szFilter));
				break;
			case eFileFilter_World:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s World Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_WORLD_COMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_COMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_UNCOMPRESSED));
				break;
			case eFileFilter_WorldPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Packed World Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_WORLD_PACKED), RESEXT_UNICODE(RESEXT_WORLD_PACKED));
				break;
			case eFileFilter_WorldCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Compressed World Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_WORLD_COMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_COMPRESSED));
				break;
			case eFileFilter_WorldUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Uncompressed World Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_WORLD_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_UNCOMPRESSED));
				break;
			case eFileFilter_Model:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Model Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MODEL_COMPRESSED), RESEXT_UNICODE(RESEXT_MODEL_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_MODEL_COMPRESSED), RESEXT_UNICODE(RESEXT_MODEL_UNCOMPRESSED));
				break;
			case eFileFilter_ModelCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Compressed Model Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MODEL_COMPRESSED), RESEXT_UNICODE(RESEXT_MODEL_COMPRESSED));
				break;
			case eFileFilter_ModelUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Uncompressed Model Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MODEL_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_MODEL_UNCOMPRESSED));
				break;
			case eFileFilter_ModelPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Packed Model Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MODEL_PACKED), RESEXT_UNICODE(RESEXT_MODEL_PACKED));
				break;
			case eFileFilter_Effect:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Effect Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_EFFECT_COMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_COMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_UNCOMPRESSED));
				break;
			case eFileFilter_EffectCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Compressed Effect Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_EFFECT_COMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_COMPRESSED));
				break;
			case eFileFilter_EffectUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Uncompressed Effect Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_EFFECT_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_UNCOMPRESSED));
				break;
			case eFileFilter_EffectPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Packed Effect Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_EFFECT_PACKED), RESEXT_UNICODE(RESEXT_EFFECT_PACKED));
				break;
			case eFileFilter_Key:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Key Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_KEY_COMPRESSED), RESEXT_UNICODE(RESEXT_KEY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_KEY_COMPRESSED), RESEXT_UNICODE(RESEXT_KEY_UNCOMPRESSED));
				break;
			case eFileFilter_KeyCompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Compressed Key Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_KEY_COMPRESSED), RESEXT_UNICODE(RESEXT_KEY_COMPRESSED));
				break;
			case eFileFilter_KeyUncompressed:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Uncompressed Key Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_KEY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_KEY_UNCOMPRESSED));
				break;
			case eFileFilter_TextureSource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Texture Source Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_TEXTURE), RESEXT_UNICODE(RESEXT_TEXTURE));
				break;
			case eFileFilter_Material:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Material Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MATERIAL), RESEXT_UNICODE(RESEXT_MATERIAL));
				break;
			case eFileFilter_MaterialDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Material Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MATERIAL_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_MATERIAL_DEPENDENCY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_MATERIAL_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_MATERIAL_DEPENDENCY_UNCOMPRESSED));
				break;
			case eFileFilter_TextureAnim:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Texture Animation Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_TEXTUREANIM), RESEXT_UNICODE(RESEXT_TEXTUREANIM));
				break;
			case eFileFilter_TextureAnimDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Texture Animation Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_TEXTUREANIM_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_TEXTUREANIM_DEPENDENCY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_TEXTUREANIM_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_TEXTUREANIM_DEPENDENCY_UNCOMPRESSED));
				break;
			case eFileFilter_Video:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Video Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_VIDEO_BINK), RESEXT_UNICODE(RESEXT_VIDEO_BINK));
				break;
			case eFileFilter_Shader:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Shader Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_SHADER_SOURCE), RESEXT_UNICODE(RESEXT_SHADER_SOURCE));
				break;
			case eFileFilter_ShaderAll:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Shader Files (*.%s;*.%s;*.%s)|*.%s;*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_SHADER_SOURCE), RESEXT_UNICODE(RESEXT_SHADER_INTERNAL), RESEXT_UNICODE(RESEXT_SHADER_HEADER), RESEXT_UNICODE(RESEXT_SHADER_SOURCE), RESEXT_UNICODE(RESEXT_SHADER_INTERNAL), RESEXT_UNICODE(RESEXT_SHADER_HEADER));
				break;
			case eFileFilter_Sound:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Sound Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_SOUND), RESEXT_UNICODE(RESEXT_SOUND));
				break;
			case eFileFilter_AllSupported:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"All Supported Files |*.%s;*.%s;*.%s;*.%s;*.%s;*.%s;*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_MODEL_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_MODEL_COMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_WORLD_COMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_EFFECT_COMPRESSED), RESEXT_UNICODE(RESEXT_KEY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_KEY_COMPRESSED));
				break;
			case eFileFilter_GameDatabase:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"Game Database Root Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMEDATABASE_SOURCE), RESEXT_UNICODE(RESEXT_GAMEDATABASE_SOURCE));
				break;
			case eFileFilter_GameDatabasePacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"Game Database Packed Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMEDATABASE_PACKED), RESEXT_UNICODE(RESEXT_GAMEDATABASE_PACKED));
				break;
			case eFileFilter_GameDatabaseDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"Game Database Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_GAMEDATABASE_DEPENDENCY_UNCOMPRESSED));
				break;
			case eFileFilter_StringEdit:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"StringEdit Source Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE), RESEXT_UNICODE(RESEXT_STRINGEDIT_SOURCE));
				break;
			case eFileFilter_StringEditPacked:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"StringEdit Packed Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_STRINGEDIT_PACKED), RESEXT_UNICODE(RESEXT_STRINGEDIT_PACKED));
				break;
			case eFileFilter_StringEditPackLocation:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"StringEdit Packed Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_STRINGEDIT_PACKLOC), RESEXT_UNICODE(RESEXT_STRINGEDIT_PACKLOC));
				break;
			case eFileFilter_StringEditDependency:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"StringEdit Dependency Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_STRINGEDIT_DEPENDENCY_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_STRINGEDIT_DEPENDENCY_COMPRESSED), RESEXT_UNICODE(RESEXT_STRINGEDIT_DEPENDENCY_UNCOMPRESSED));
				break;
			case eFileFilter_Archive:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"Archive Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_ARCHIVE), RESEXT_UNICODE(RESEXT_ARCHIVE));
				break;
			case eFileFilter_ArchiveScript:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"Archive Script Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_ARCHIVE_SCRIPT), RESEXT_UNICODE(RESEXT_ARCHIVE_SCRIPT));
				break;
			case eFileFilter_TextureResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Texture Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_TEXTURE_COMPRESSED), RESEXT_UNICODE(RESEXT_TEXTURE_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_TEXTURE_COMPRESSED), RESEXT_UNICODE(RESEXT_TEXTURE_UNCOMPRESSED));
				break;
			case eFileFilter_TextureAnimResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Texture Animation Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_TEXTUREANIM_COMPRESSED), RESEXT_UNICODE(RESEXT_TEXTUREANIM_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_TEXTUREANIM_COMPRESSED), RESEXT_UNICODE(RESEXT_TEXTUREANIM_UNCOMPRESSED));
				break;
			case eFileFilter_MaterialResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Material Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_MATERIAL_COMPRESSED), RESEXT_UNICODE(RESEXT_MATERIAL_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_MATERIAL_COMPRESSED), RESEXT_UNICODE(RESEXT_MATERIAL_UNCOMPRESSED));
				break;
			case eFileFilter_ShaderResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Shader Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_SHADER_COMPRESSED), RESEXT_UNICODE(RESEXT_SHADER_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_SHADER_COMPRESSED), RESEXT_UNICODE(RESEXT_SHADER_UNCOMPRESSED));
				break;
			case eFileFilter_VideoResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Video Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_VIDEO_COMPRESSED), RESEXT_UNICODE(RESEXT_VIDEO_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_VIDEO_COMPRESSED), RESEXT_UNICODE(RESEXT_VIDEO_UNCOMPRESSED));
				break;
			case eFileFilter_SoundResource:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Sound Resource Files (*.%s;*.%s)|*.%s;*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_SOUND_COMPRESSED), RESEXT_UNICODE(RESEXT_SOUND_UNCOMPRESSED), RESEXT_UNICODE(RESEXT_SOUND_COMPRESSED), RESEXT_UNICODE(RESEXT_SOUND_UNCOMPRESSED));
				break;
			case eFileFilter_SoundXWB:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s XAct Sound Resource Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_SOUND_XWB), RESEXT_UNICODE(RESEXT_SOUND_XWB));
				break;
			case eFileFilter_AssetDatabase:
				LTSNPrintF(szFilter, LTARRAYSIZE(szFilter), L"%s Asset Database Files (*.%s)|*.%s|",
					RESEXT_UNICODE(RESEXT_GAMENAME), RESEXT_UNICODE(RESEXT_ASSETDATABASE_SOURCE), RESEXT_UNICODE(RESEXT_ASSETDATABASE_SOURCE));
				break;
			default:
				break;
		}

		sFilter += szFilter;
	}

	va_end(FilterList);

	//terminate the filter list
	sFilter += L'|';
}
