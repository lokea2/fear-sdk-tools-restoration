// WorldFileList.cpp: the files that belong to a world
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "worldfilelist.h"
#include "resourceextensions.h"

//adds all of the files that belong to the specified world to the list
void AddWorldFiles(const char* pszWorldFile, std::vector<CString>& FileList)
{
	std::string sCompressed(pszWorldFile);
	CResExtUtil::SetFileExtension(sCompressed, RESEXT_WORLD_COMPRESSED);
	FileList.push_back(sCompressed.c_str());

	std::string sUncompressed(pszWorldFile);
	CResExtUtil::SetFileExtension(sUncompressed, RESEXT_WORLD_UNCOMPRESSED);
	FileList.push_back(sUncompressed.c_str());

	std::string sPacked(pszWorldFile);
	CResExtUtil::SetFileExtension(sPacked, RESEXT_WORLD_PACKED);
	FileList.push_back(sPacked.c_str());

	std::string sImage(pszWorldFile);
	CResExtUtil::SetFileExtension(sImage, "bmp");
	FileList.push_back(sImage.c_str());

	std::string sText(pszWorldFile);
	CResExtUtil::SetFileExtension(sText, "txt");
	FileList.push_back(sText.c_str());
}
