//------------------------------------------------------------------------------
// DDSFile.h
//
// Loading and saving of textures as DDS files, and the relation between our
// pixel formats and those of Direct3D
// (File name reconstructed.)
//------------------------------------------------------------------------------
#ifndef __DDSFILE_H__
#define __DDSFILE_H__

#ifndef __TEXTUREDATA_H__
#include "texturedata.h"
#endif

#include <d3d9types.h>

class ILTInStream;
class ILTOutConverter;

//conversion between the pixel formats. These fail if there is no equivalent
bool PixelFormatToD3DFormat(const CTexPixelFormat& Format, D3DFORMAT& eD3DFormat);
bool D3DFormatToPixelFormat(D3DFORMAT eD3DFormat, CTexPixelFormat& Format);

bool SaveDDS(CTextureData& Texture, ILTOutConverter& File);
bool LoadDDS(ILTInStream& File, CTextureData& Texture);

//reads only the header, any of the results can be NULL
bool ReadDDSInfo(	ILTInStream* pFile, uint32* pWidth, uint32* pHeight, uint32* pNumFaces, uint32* pMipMaps,
					CTexPixelFormat* pFormat, ETextureType* pType);

#endif
