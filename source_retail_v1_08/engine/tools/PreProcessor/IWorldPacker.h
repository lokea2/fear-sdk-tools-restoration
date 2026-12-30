//-------------------------------------------------------------------
// IWorldPacker.h
//
// Provides the definition for an interface that all world packers
// must derive from so that preprocessor can communicate with them.
// 
// Author: John O'Rorke
// Created: 3/14/01
// Modification History:
//
//--------------------------------------------------------------------

#ifndef __IWORLDPACKER_H__
#define __IWORLDPACKER_H__

#ifndef __BDEFS_H__
	#include "bdefs.h"
#endif

//forward declarations
class CPreMainWorld;
class CProjectDirInfo;

//--------------------
class IWorldPacker
{
public:

	// enumeration of valid platform types
	enum PackerPlatformType
	{
		ePackerPlatform_PC				= 0,
		ePackerPlatform_PS2				= 1,
		ePackerPlatform_XBOX			= 2,
		ePackerPlatform_MAX_PLATFORMS
	};


	IWorldPacker()					{}
	virtual ~IWorldPacker()			{}


	//handles the saving of the file to disk in the appropriate format.
	//the parameters are 
	//
	//pszFilename - the path, and filename, but not the extension of the 
	//				world that is being processed. It is the packer's
	//				job to append the extension.
	//
	//pMainWorld -	a pointer to the CPreMainWorld structure that holds
	//				all the data that needs to be saved to the file.
	//
	//pfnDisplay -	a pointer to a function that allows for messages to
	//				be printed out
	//
	//bObjectsOnly - determines if only objects need to be updated
	//
	//Return Val:	The return value should be true if successful, otherwise
	//				it should be false

	virtual bool		PackWorld(	const char* pszFilename,
									const CProjectDirInfo& projectDir,
									CPreMainWorld* pMainWorld,
									bool bObjectsOnly, void* hClassModule)	= 0;

	// FEAR: the packer interface has only the destructor and PackWorld (retail vtable 0x1008F288 has two entries)

private:

};

#endif
