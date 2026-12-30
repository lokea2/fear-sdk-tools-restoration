// TextureAnimDependencies.h: creates the asset library file of the texture animations
//
//////////////////////////////////////////////////////////////////////

#ifndef __TEXTUREANIMDEPENDENCIES_H__
#define __TEXTUREANIMDEPENDENCIES_H__

//lists the textures that the texture animations of the project use in an asset library file.
//Returns if the file could be written
bool CreateTextureAnimationDependencies(const char* pszFilename);

#endif  // __TEXTUREANIMDEPENDENCIES_H__
