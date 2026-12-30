#ifndef HKMOPPCODE_H
#define HKMOPPCODE_H
// Havok (third-party physics library): a compiled MOPP code, one block: a
// 0x30-byte header (the quantisation info: origin in xyz, scale in w; the
// block's total size; a reference count) and the code bytes after it.
#include "hkmath_fpu.h"

class hkMoppCode
{
public:
	hkVector4 m_info;
	long m_unknown10;
	long m_unknown14[3];
	long m_size;
	long m_referenceCount;
	long m_unknown28[2];
	unsigned char m_data[1];

	int getCodeSize() const { return m_size - 0x30; }

	/* drops one reference; the last gives the block back */
	void removeReference();
};

#endif
