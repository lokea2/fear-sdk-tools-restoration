// This module sets up a list of texture info structures for each texture in a level,
// then you can search the list for info on each texture.

#ifndef __GETTEXTUREINFO_H__
#define __GETTEXTUREINFO_H__

	// FEAR: the texture info is the material's SurfaceFlags parameter, keyed by the surface material name
	class TInfo : public CGLLNode
	{
		public:

					TInfo()
					{
						m_pTextureName = "";
					}

			uint16					m_Flags;
			const char				*m_pTextureName;
	};


	// Builds the list of TInfos for the textures.
	uint32 GetWorldTextureInfo(CPreWorld *pWorld, CGLinkedList<TInfo*> &theList);
	uint32 GetTextureInfo(CPreMainWorld *pWorld, CGLinkedList<TInfo*> &theList);

	// Find a TInfo in the list.
	TInfo* FindTInfo(CGLinkedList<TInfo*> &theList, const char *pTextureName);

#endif  // __GETTEXTUREINFO_H__
