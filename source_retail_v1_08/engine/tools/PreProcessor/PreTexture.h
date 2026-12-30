#ifndef __PRETEXTURE_H__
#define __PRETEXTURE_H__

class CPreTexture
{
public:
	PVector m_TextureO, m_TextureP, m_TextureQ;
};

class CPreTextureProperties
{
public:
	bool IsValid() const
	{
		return m_pTextureName && stricmp(m_pTextureName, "Default") != 0;
	}

	//Inverse length versions of TextureP and TextureQ.  When a texture is
	//stretched larger on the poly, these vars get bigger, and TextureP/Q
	//get smaller.
	PVector			m_InverseTextureP, m_InverseTextureQ;

	//A pointer to the actual string representation of the name
	const char		*m_pTextureName;

	// Texture width/height
	uint16			m_TextureWidth;
	uint16			m_TextureHeight;

	// Texture flags (from the DTX file).
	uint16			m_TextureFlags;
};

#endif
