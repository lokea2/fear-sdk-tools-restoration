/* GLOBALS.H (WorldPacker Havok port): only what the Havok base code needs: the memory
   Havok reaches through one global. */
#ifndef GLOBALS_H
#define GLOBALS_H

#include <stddef.h>
#include <string.h>

#include "hkMemory.h"
/* the memory Havok allocates from (hkMemory::getInstance in later SDKs) */
extern hkMemory *hkMemoryInstance;
inline hkMemory *hkMemory::getInstance()
{
	return hkMemoryInstance;
}

#endif
