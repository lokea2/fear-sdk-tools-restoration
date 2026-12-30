/* HKMATH_FPU.H (WorldPacker Havok, PC build)
 * The PC Havok in WorldPacker has SIMD disabled: hkVector4 is four aligned floats and all vector math is x87
 * code (the Havok block of the DLL has no SSE instruction). Layout and inline bodies follow the FPU math of the
 * Havok SDK (hkFpuMathTypes.inl / hkFpuVector4.inl). */
#ifndef HKMATH_FPU_H
#define HKMATH_FPU_H

#include "hkbasedefs.h"

#include <math.h>

#define HK_REAL_MAX 3.402823466e+38f
#define HK_REAL_EPSILON 1.192092896e-07f

class hkTransform;
class hkMatrix3;

namespace hkMath
{
	template <typename T>
	inline T __cdecl max2(T x, T y)
	{
		return x > y ? x : y;
	}

	template <typename T>
	inline T __cdecl min2(T x, T y)
	{
		return x < y ? x : y;
	}

	inline hkReal __cdecl fabs(hkReal r)
	{
		return ::fabsf(r);
	}

	hkReal __cdecl hkFloor(hkReal r);
	int __cdecl hkFloatToInt(hkReal r);

	inline int __cdecl hkFloorToInt(hkReal r)
	{
		return hkFloatToInt(hkFloor(r));
	}
}

class hkVector4
{
public:
	HK_ALIGN16(hkReal x);
	hkReal y;
	hkReal z;
	hkReal w;

	HK_FORCE_INLINE hkVector4() {}
	HK_FORCE_INLINE hkVector4(hkReal a, hkReal b, hkReal c, hkReal d = 0) : x(a), y(b), z(c), w(d) {}
	HK_FORCE_INLINE hkVector4(const hkVector4 &v) { *this = v; }
	HK_FORCE_INLINE void operator=(const hkVector4 &v) { x = v.x; y = v.y; z = v.z; w = v.w; }
	HK_FORCE_INLINE void set(hkReal a, hkReal b, hkReal c, hkReal d = 0) { x = a; y = b; z = c; w = d; }

	HK_FORCE_INLINE hkReal &operator()(int i) { return (&x)[i]; }
	HK_FORCE_INLINE const hkReal &operator()(int i) const { return (&x)[i]; }
	HK_FORCE_INLINE void setXYZ(const hkVector4 &v) { x = v.x; y = v.y; z = v.z; }

	HK_FORCE_INLINE void setInt24W(int value) { (reinterpret_cast<int *>(this))[3] = (value | 0x3f000000); }
	HK_FORCE_INLINE int getInt24W() const { return (reinterpret_cast<const int *>(this))[3] & ~0x3f000000; }

	HK_FORCE_INLINE void setAll(hkReal a) { x = a; y = a; z = a; w = a; }
	HK_FORCE_INLINE void setAbs4(const hkVector4 &v) { x = hkMath::fabs(v.x); y = hkMath::fabs(v.y); z = hkMath::fabs(v.z); w = hkMath::fabs(v.w); }
	// a mask of the components where this < a (x is bit 3, w bit 0)
	HK_FORCE_INLINE int compareLessThan4(const hkVector4 &a) const
	{
		const bool lessX = x < a.x;
		const bool lessY = y < a.y;
		const bool lessZ = z < a.z;
		const bool lessW = w < a.w;
		return (lessZ * 2) | (lessY * 4) | (lessX * 8) | lessW;
	}
	HK_FORCE_INLINE hkBool equals4(const hkVector4 &v, hkReal epsilon) const
	{
		hkVector4 t;
		t.setSub4(*this, v);
		t.setAbs4(t);
		hkVector4 epsilon_v;
		epsilon_v.setAll(epsilon);
		return epsilon_v.compareLessThan4(t) == 0;
	}
	HK_FORCE_INLINE void setZero4() { x = y = z = w = 0; }
	HK_FORCE_INLINE void setAdd4(const hkVector4 &v0, const hkVector4 &v1) { x = v0.x + v1.x; y = v0.y + v1.y; z = v0.z + v1.z; w = v0.w + v1.w; }
	HK_FORCE_INLINE hkReal dot3(const hkVector4 &a) const { return (x * a.x) + ((y * a.y) + (z * a.z)); }
	HK_FORCE_INLINE hkReal dot3fpu(const hkVector4 &a) const { return (x * a.x) + (y * a.y) + (z * a.z); }
	HK_FORCE_INLINE hkReal dot4(const hkVector4 &a) const { return (x * a.x) + (y * a.y) + (z * a.z) + (w * a.w); }
	HK_FORCE_INLINE hkReal lengthSquared4() const { return this->dot4(*this); }
	HK_FORCE_INLINE hkReal dot4xyz1(const hkVector4 &a) const { return (x * a.x) + (y * a.y) + (z * a.z) + w; }
	HK_FORCE_INLINE hkReal lengthSquared3() const { return this->dot3(*this); }
	HK_FORCE_INLINE void mul4(hkReal rs)
	{
		hkReal s = rs;
		x *= s;
		y *= s;
		z *= s;
		w *= s;
	}
	HK_FORCE_INLINE void setInterpolate4(const hkVector4 &v0, const hkVector4 &v1, hkReal t)
	{
		const hkReal s = 1.0f - t;
		x = s * v0.x + t * v1.x;
		y = s * v0.y + t * v1.y;
		z = s * v0.z + t * v1.z;
		w = s * v0.w + t * v1.w;
	}
	HK_FORCE_INLINE void setNeg4(const hkVector4 &v) { x = -v.x; y = -v.y; z = -v.z; w = -v.w; }
	// v with the sign of each component flipped where s is negative
	HK_FORCE_INLINE void setFlipSign4(const hkVector4 &v, const hkVector4 &s)
	{
		const int *vi = (const int *)&v.x;
		const int *si = (const int *)&s.x;
		int *d = (int *)&x;
		d[0] = vi[0] ^ (si[0] & 0x80000000);
		d[1] = vi[1] ^ (si[1] & 0x80000000);
		d[2] = vi[2] ^ (si[2] & 0x80000000);
		d[3] = vi[3] ^ (si[3] & 0x80000000);
	}
	HK_FORCE_INLINE void setCross(const hkVector4 &v1, const hkVector4 &v2)
	{
		const hkReal nx = v1(1) * v2(2) - v1(2) * v2(1);
		const hkReal ny = v1(2) * v2(0) - v1(0) * v2(2);
		const hkReal nz = v1(0) * v2(1) - v1(1) * v2(0);
		this->set(nx, ny, nz, 0.0f);
	}
	HK_FORCE_INLINE hkReal lengthInverse3() const
	{
		hkReal l2 = (x * x) + (y * y) + (z * z);
		return l2 ? 1.0f / sqrtf(l2) : 0;
	}
	HK_FORCE_INLINE void normalize3()
	{
		this->mul4(this->lengthInverse3());
	}
	HK_FORCE_INLINE void add4(const hkVector4 &v) { x += v.x; y += v.y; z += v.z; w += v.w; }
	HK_FORCE_INLINE void add3(const hkVector4 &v) { x += v.x; y += v.y; z += v.z; }
	HK_FORCE_INLINE void sub4(const hkVector4 &v) { x -= v.x; y -= v.y; z -= v.z; w -= v.w; }
	HK_FORCE_INLINE void setMul4(hkReal r, const hkVector4 &a) { x = r * a.x; y = r * a.y; z = r * a.z; w = r * a.w; }
	HK_FORCE_INLINE void addMul4(hkReal rs, const hkVector4 &a)
	{
		hkReal r = rs;
		x += r * a.x;
		y += r * a.y;
		z += r * a.z;
		w += r * a.w;
	}
	HK_FORCE_INLINE void setMin4(const hkVector4 &a, const hkVector4 &b)
	{
		x = a.x < b.x ? a.x : b.x;
		y = a.y < b.y ? a.y : b.y;
		z = a.z < b.z ? a.z : b.z;
		w = a.w < b.w ? a.w : b.w;
	}
	HK_FORCE_INLINE void setMax4(const hkVector4 &a, const hkVector4 &b)
	{
		x = a.x > b.x ? a.x : b.x;
		y = a.y > b.y ? a.y : b.y;
		z = a.z > b.z ? a.z : b.z;
		w = a.w > b.w ? a.w : b.w;
	}
	HK_FORCE_INLINE void _setMul3(const hkMatrix3 &r, const hkVector4 &v);
	HK_FORCE_INLINE void _setRotatedDir(const hkMatrix3 &r, const hkVector4 &v);
	void setTransformedPos(const hkTransform &t, const hkVector4 &v);
	HK_FORCE_INLINE void _setTransformedPos(const hkTransform &t, const hkVector4 &v);
	HK_FORCE_INLINE void setSub4(const hkVector4 &v0, const hkVector4 &v1) { x = v0.x - v1.x; y = v0.y - v1.y; z = v0.z - v1.z; w = v0.w - v1.w; }
};

class hkMatrix3
{
public:
	hkVector4 m_col0;
	hkVector4 m_col1;
	hkVector4 m_col2;

	HK_FORCE_INLINE hkReal operator()(int row, int col) const { return (&m_col0.x)[col * 4 + row]; }
	HK_FORCE_INLINE hkReal &operator()(int row, int col) { return (&m_col0.x)[col * 4 + row]; }

	HK_FORCE_INLINE hkVector4 &getColumn(int i) { return (&m_col0)[i]; }
	HK_FORCE_INLINE const hkVector4 &getColumn(int i) const { return (&m_col0)[i]; }
	HK_FORCE_INLINE void setRows(const hkVector4 &r0, const hkVector4 &r1, const hkVector4 &r2)
	{
		getColumn(0).set(r0(0), r1(0), r2(0));
		getColumn(1).set(r0(1), r1(1), r2(1));
		getColumn(2).set(r0(2), r1(2), r2(2));
	}
	HK_FORCE_INLINE void getRow(int row, hkVector4 &r) const
	{
		r.set(getColumn(0)(row), getColumn(1)(row), getColumn(2)(row));
	}
	HK_FORCE_INLINE void setZero()
	{
		getColumn(0).setZero4();
		getColumn(1).setZero4();
		getColumn(2).setZero4();
	}
	HK_FORCE_INLINE void setDiagonal(hkReal m00, hkReal m11, hkReal m22)
	{
		setZero();
		(*this)(0, 0) = m00;
		(*this)(1, 1) = m11;
		(*this)(2, 2) = m22;
	}

	HK_FORCE_INLINE void setIdentity() { setDiagonal(1.0f, 1.0f, 1.0f); }

	void setMul(const hkMatrix3 &a, const hkMatrix3 &b);
	void mul(const hkMatrix3 &a);
};

class hkRotation : public hkMatrix3
{
};

class hkTransform
{
public:
	hkRotation m_rotation;
	hkVector4 m_translation;

	inline const hkVector4 &getTranslation() const { return m_translation; }
	inline const hkRotation &getRotation() const { return m_rotation; }
	inline void setIdentity() { m_rotation.setIdentity(); m_translation.setZero4(); }
	inline hkReal operator()(int row, int col) const { return (&m_rotation.m_col0.x)[col * 4 + row]; }
};

HK_FORCE_INLINE void hkVector4::_setTransformedPos(const hkTransform &t, const hkVector4 &v)
{
	hkReal v0 = v(0);
	hkReal v1 = v(1);
	hkReal v2 = v(2);
	hkVector4 &d = *this;
	d(0) = t(0, 0) * v0 + t(0, 1) * v1 + t(0, 2) * v2 + t(0, 3);
	d(1) = t(1, 0) * v0 + t(1, 1) * v1 + t(1, 2) * v2 + t(1, 3);
	d(2) = t(2, 0) * v0 + t(2, 1) * v1 + t(2, 2) * v2 + t(2, 3);
	d(3) = 0;
}

HK_FORCE_INLINE void hkVector4::_setMul3(const hkMatrix3 &r, const hkVector4 &v)
{
	hkReal v0 = v(0);
	hkReal v1 = v(1);
	hkReal v2 = v(2);
	hkVector4 &t = *this;
	t(0) = r(0, 0) * v0 + (r(0, 1) * v1 + r(0, 2) * v2);
	t(1) = r(1, 0) * v0 + (r(1, 1) * v1 + r(1, 2) * v2);
	t(2) = r(2, 0) * v0 + (r(2, 1) * v1 + r(2, 2) * v2);
	t(3) = 0;
}

HK_FORCE_INLINE void hkVector4::_setRotatedDir(const hkMatrix3 &r, const hkVector4 &v)
{
	_setMul3(r, v);
}

struct hkAabb
{
	hkVector4 m_min;
	hkVector4 m_max;
};

#endif
