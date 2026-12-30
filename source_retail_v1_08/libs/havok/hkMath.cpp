// @flags /O2 /GL-
// Havok (third-party physics library): branch-free float rounding on the
// IEEE bit pattern (hkMath.cpp; the 5.1 tree keeps only the declarations
// in hkFpuMathFuncs.inl).
#include "hkmath_fpu.h"

namespace hkMath
{
	hkReal __cdecl hkFloor(hkReal r);
	int __cdecl hkFloatToInt(hkReal r);
}

// @retail 0x10071d00
hkReal __cdecl hkMath::hkFloor(hkReal r)
{
	union { hkReal f; int i; } u;
	u.f = r;
	int bits = u.i;
	int exponent = (int)(((unsigned int)bits >> 23) & 0xff) - 127;
	int rightShift = 23 - exponent;
	int smallExponent = ~(rightShift >> 31);
	int isNonZero = ~(((bits & 0x7fffffff) - 1) >> 31);
	bits &= isNonZero;
	int shift = (smallExponent & 23) - (smallExponent & rightShift);
	int keepMask = (int(0xff800000) >> shift) | ~smallExponent;
	int fraction = ~keepMask & bits;
	int one = 0x800000 >> exponent;
	int isNegative = bits >> 31;
	int isBelowOne = exponent >> 31;
	int result = ((((~(fraction - 1)) & one & isNegative) + bits) & ~isBelowOne & keepMask)
		| (isBelowOne & isNegative & int(0xbf800000));
	u.i = result;
	return u.f;
}

// @retail 0x10071da0
int __cdecl hkMath::hkFloatToInt(hkReal r)
{
	union { hkReal f; int i; } u;
	u.f = r;
	int fracMask = int(0xff800000);
	unsigned int e = u.i & 0x7f800000;
	e >>= 23;
	e -= 127;
	int lshift = e - 23;
	int rshift = 23 - e;
	int sign = (lshift - 1) >> 31;
	lshift &= ~sign;
	rshift &= sign;
	int nexp = u.i & 0x7fffffff;
	nexp = (nexp - 1) >> 31;
	u.i &= ~nexp;
	fracMask >>= (sign & 23) - rshift;
	fracMask |= ~sign;
	sign = u.i & 0x80000000;
	sign >>= 31;
	u.i &= 0x7fffff;
	u.i |= 0x800000;
	u.i &= fracMask;
	int temp = 0;
	temp = u.i + u.i - 1;
	temp |= sign;
	u.i = temp - u.i + 1;
	nexp = e;
	nexp = ~(nexp >> 31);
	u.i &= nexp;
	u.i >>= rshift;
	u.i <<= lshift;
	return u.i;
}

// the zero vector (static storage: all four components zero)
extern const hkVector4 hkVector4Zero;
const hkVector4 hkVector4Zero;
