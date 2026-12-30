// @flags /O2 /GL-
// Havok (third-party physics library): 3x3 matrix products (hkMatrix3.cpp;
// the 5.1 tree keeps only the header).
#include "hkmath_fpu.h"

// @retail 0x10071b10
void hkMatrix3::setMul(const hkMatrix3 &a, const hkMatrix3 &b)
{
	hkReal b0 = b.m_col0.x, b1 = b.m_col0.y, b2 = b.m_col0.z;
	m_col0.x = a.m_col1.x * b1 + (a.m_col0.x * b0 + a.m_col2.x * b2);
	m_col0.y = a.m_col0.y * b0 + (a.m_col2.y * b2 + a.m_col1.y * b1);
	m_col0.z = a.m_col0.z * b0 + (a.m_col2.z * b2 + a.m_col1.z * b1);
	m_col0(3) = 0;

	b0 = b.m_col1.x; b1 = b.m_col1.y; b2 = b.m_col1.z;
	m_col1.x = a.m_col1.x * b1 + (a.m_col0.x * b0 + a.m_col2.x * b2);
	m_col1.y = a.m_col0.y * b0 + (a.m_col2.y * b2 + a.m_col1.y * b1);
	m_col1.z = a.m_col0.z * b0 + (a.m_col2.z * b2 + a.m_col1.z * b1);
	m_col1(3) = 0;

	b0 = b.m_col2.x; b1 = b.m_col2.y; b2 = b.m_col2.z;
	m_col2.x = a.m_col1.x * b1 + (a.m_col0.x * b0 + a.m_col2.x * b2);
	m_col2.y = a.m_col0.y * b0 + (a.m_col2.y * b2 + a.m_col1.y * b1);
	m_col2.z = a.m_col0.z * b0 + (a.m_col2.z * b2 + a.m_col1.z * b1);
	m_col2(3) = 0;
}

// @retail 0x10071c10
void hkMatrix3::mul(const hkMatrix3 &a)
{
	hkMatrix3 t;
	t.setMul(*this, a);
	*this = t;
}
