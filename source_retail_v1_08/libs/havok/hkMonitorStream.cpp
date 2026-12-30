// @flags /O2 /GL-
// Havok (third-party physics library): hkMonitorStream, the timer stream
// buffer shared through four globals (start, end of the written part,
// capacity less 16 bytes, capacity), and its singleton's create function.
#include "hkMonitorStream.h"
#include "hkSingleton.h"

char *hkMonitorStreamStart; // start
char *hkMonitorStreamEnd; // cursor
char *hkMonitorStreamCapacityMinus16; // limit
char *hkMonitorStreamCapacity; // end

// @retail 0x2d88a0
hkMonitorStream::~hkMonitorStream()
{
	hkMemoryInstance->deallocate(hkMonitorStreamStart);
	hkMonitorStreamStart = 0;
	hkMonitorStreamCapacity = 0;
	hkMonitorStreamEnd = 0;
	hkMonitorStreamCapacityMinus16 = 0;
}

// @retail 0x2d8910
void __cdecl hkMonitorStreamResize(long size)
{
	if (size != hkMonitorStreamCapacity - hkMonitorStreamStart)
	{
		hkMemoryInstance->deallocate(hkMonitorStreamStart);
		hkMonitorStreamStart = (char *)hkMemoryInstance->allocate(size, 0x16);
		hkMonitorStreamEnd = hkMonitorStreamStart;
		hkMonitorStreamCapacity = hkMonitorStreamStart + size;
		hkMonitorStreamCapacityMinus16 = hkMonitorStreamCapacity - 16;
	}
}

// @retail 0x2d8960 deleting hkMonitorStream

// @retail 0x2d8990
hkMonitorStream *__cdecl hkCreateMonitorStream()
{
	return new hkMonitorStream();
}

// retail 0x1009f48c: the monitor stream's home; nothing else names it
hkMonitorStream *hkMonitorStreamInstance;

// the service's record (retail 0x1009c32c, linked by the initialiser at 0x10086be0)
static hkSingletonInitNode hkMonitorStreamRegistration = { (hkSingletonCreateFunc)hkCreateMonitorStream, 0, (hkReferencedObject **)&hkMonitorStreamInstance };
static hkSingletonRegistrar hkMonitorStreamRegistrar(&hkMonitorStreamRegistration);
