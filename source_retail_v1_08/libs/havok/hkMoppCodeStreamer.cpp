// @flags /O2 /GL-
// Havok (third-party physics library): writes a MOPP code to an output archive
// (hkMoppCodeStreamer; 5.1 keeps only the header, as hkpMoppCodeStreamer).
#include "hkOArchive.h"
#include "hkmath_fpu.h"
#include "hkMoppCode.h"
#include "hkMoppCodeStreamer.h"



// @retail 0x10063310
void hkMoppCodeStreamer::writeMoppCode(const hkMoppCode &code, hkOArchive &archive)
{
	archive.write32(*(const long *)&code.m_info.x);
	archive.write32(*(const long *)&code.m_info.y);
	archive.write32(*(const long *)&code.m_info.z);
	archive.write32(*(const long *)&code.m_info.w);
	archive.write32(code.getCodeSize());
	archive.writeRaw(code.m_data, code.getCodeSize());
}
