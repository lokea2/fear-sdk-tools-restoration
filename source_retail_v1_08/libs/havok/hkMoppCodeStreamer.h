#ifndef HKMOPPCODESTREAMER_H
#define HKMOPPCODESTREAMER_H
// Havok (third-party physics library): writes a MOPP code to an output archive.
class hkMoppCode;
class hkOArchive;

namespace hkMoppCodeStreamer
{
	void writeMoppCode(const hkMoppCode &code, hkOArchive &archive);
}

#endif
