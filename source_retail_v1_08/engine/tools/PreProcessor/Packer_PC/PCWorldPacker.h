#ifndef __PCWORLDPACKER_H__
#define __PCWORLDPACKER_H__

#include "IWorldPacker.h"

class CPCWorldPacker :
	public IWorldPacker
{
public:

	CPCWorldPacker();

	virtual bool PackWorld(const char *pszFilename, const CProjectDirInfo &ProjectDir, CPreMainWorld *pMainWorld,
						   bool bObjectsOnly, void* hClassModule);
};

#endif
