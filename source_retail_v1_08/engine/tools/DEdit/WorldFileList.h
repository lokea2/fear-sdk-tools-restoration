// WorldFileList.h: the files that belong to a world
//
//////////////////////////////////////////////////////////////////////

#ifndef __WORLDFILELIST_H__
#define __WORLDFILELIST_H__

#include <vector>

//adds all of the files that belong to the specified world to the list: the world in all of
//its formats, its picture and its text file. They do not have to exist
void AddWorldFiles(const char* pszWorldFile, std::vector<CString>& FileList);

#endif  // __WORLDFILELIST_H__
