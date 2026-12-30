//------------------------------------------------------------------
//
//	FILE	  : Texture.h
//
//	PURPOSE	  : Defines the CTexture class and its support stuff.
//
//	CREATED	  : October 15 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __TEXTURE_H__
	#define __TEXTURE_H__


	// Includes....
	#include "dibmgr.h"
	#include "ltlink.h"
	#include "load_pcx.h"


	class ILTInStream;
	class ILTOutStream;
	class ILTOutConverter;


	// Returned by LoadDibTexture.
	class CTexture
	{
		public:

						CTexture()
						{
							m_Link.SetData(this);
							m_Bindings = NULL;
							m_pIdent = NULL;
							m_pDib = NULL;
							m_nBindings = 0;
							m_MemoryUse = 0;
							m_MemorySize = 0;
						}

 			// Bindings to Direct3d textures.
 			void	**m_Bindings;
 			WORD	m_nBindings;

			LTLink<CTexture*>	m_Link;
			DWORD	m_MemoryUse; // (Approximately) how much memory it takes up.
								 // This equals height * width * 2.  Don't use this if 
								 // you don't want that.

			DWORD	m_MemorySize; // The size of all of the mipmaps (same as in the file)

			struct DFileIdent_t *m_pIdent;
			CDib				*m_pDib;

	};


	// Creates the texture on a specific mipmap.  Does not bind it to the file..
	CTexture* dib_LoadMipmap(struct DFileIdent_t *pIdent, int iMipmap);

	// Loads or creates a texture.
	CTexture* dib_GetDibTexture(struct DFileIdent_t *pIdent);
	
	// Destroys a texture.
	void dib_DestroyDibTexture(CTexture *pTexture);


	// Free all the textures in memory.
	void dib_FreeAllTextures();

	// Frees textures until the ones that are left fit into the cache size of the options.
	void dib_EnforceTextureCacheSize();
	

	// Saves a texture as an uncompressed image.
	bool	SaveTextureAsTga(ILTInStream& InFile, ILTOutStream& OutFile);

	// Saves images as textures.
	bool	SavePcxAsTexture(LoadedBitmap* pPcx, ILTOutConverter* pFile);
	bool	SaveCubeMap(LoadedBitmap* pBitmaps, ILTOutConverter* pFile);
	bool	SaveNormalMap(LoadedBitmap* pBitmap, ILTOutConverter* pFile, uint32 nHeightChannel, bool bAlpha, uint32 nAlphaChannel, float fHeightScale);


#endif  // __TEXTURE_H__


