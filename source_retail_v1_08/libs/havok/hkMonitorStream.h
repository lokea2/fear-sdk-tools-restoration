#ifndef HKMONITORSTREAM_H
#define HKMONITORSTREAM_H
// Havok (third-party physics library): a scratch buffer shared through four
// globals, owned by a reference-counted object.
#include "hkReferencedObject.h"

extern char *hkMonitorStreamStart; // start
extern char *hkMonitorStreamEnd; // cursor
extern char *hkMonitorStreamCapacityMinus16; // limit, 16 bytes before the end
extern char *hkMonitorStreamCapacity; // end

class hkMonitorStream : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x16)

	hkMonitorStream()
	{
		hkMonitorStreamStart = 0;
		hkMonitorStreamCapacity = 0;
		hkMonitorStreamEnd = 0;
		hkMonitorStreamCapacityMinus16 = 0;
	}
	~hkMonitorStream();
};

#endif
