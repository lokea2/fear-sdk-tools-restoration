// @flags /O2 /GL-
// Havok (third-party physics library): hkStreamWriter's defaults for a writer
// that cannot seek.
#include "hkStreamWriter.h"

// @retail 0x10071f60
int hkStreamWriter::seek(int offset, SeekWhence whence)
{
	return 1;
}

// @retail 0x10071f70
hkBool hkStreamWriter::seekTellSupported() const
{
	return false;
}
