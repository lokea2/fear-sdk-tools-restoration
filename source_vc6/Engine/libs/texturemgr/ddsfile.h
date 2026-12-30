//------------------------------------------------------------------------------
// DDSFile.h
//
// Reads and writes textures as .dds files
// (File name reconstructed.)
//------------------------------------------------------------------------------
#ifndef __DDSFILE_H__
#define __DDSFILE_H__

class ILTStream;
class CTextureData;

bool LoadDDS(ILTStream* pFile, CTextureData& Texture);
bool SaveDDS(CTextureData& Texture, ILTStream* pFile);

#endif
