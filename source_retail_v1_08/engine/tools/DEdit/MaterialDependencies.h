// MaterialDependencies.h: creates the asset library file of the materials
//
//////////////////////////////////////////////////////////////////////

#ifndef __MATERIALDEPENDENCIES_H__
#define __MATERIALDEPENDENCIES_H__

//lists the resources that the materials of the project use in an asset library file. Returns if
//the file could be written
bool CreateMaterialDependencies(const char* pszFilename);

#endif  // __MATERIALDEPENDENCIES_H__
