// Havok (PC build): out-of-line hkVector4 functions, x87 vector math.
#include "hkmath_fpu.h"

// @retail 0x10071c90
void hkVector4::setTransformedPos(const hkTransform &t, const hkVector4 &v)
{
	_setTransformedPos(t, v);
}
