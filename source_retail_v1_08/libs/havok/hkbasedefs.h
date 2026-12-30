/* HKBASEDEFS.H (WorldPacker Havok port): the Havok SDK base macros the restored code uses,
   spelled as in the SDK (hkBaseDefs). */
#ifndef HKBASEDEFS_H
#define HKBASEDEFS_H

#define HK_FORCE_INLINE __forceinline
#define HK_ALIGN16(DECL) __declspec(align(16)) DECL
#define HK_BREAKPOINT() __asm { int 3 }

typedef float hkReal;
typedef signed char hkInt8;
typedef unsigned char hkUint8;
typedef short hkInt16;
typedef unsigned short hkUint16;
typedef int hkInt32;
typedef unsigned int hkUint32;

// a boolean stored in one byte
class hkBool
{
public:
	inline hkBool() {}
	inline hkBool(bool b) { m_bool = static_cast<char>(b); }
	inline operator bool() const { return m_bool != 0; }
	inline hkBool &operator=(bool e) { m_bool = static_cast<char>(e); return *this; }

private:
	char m_bool;
};

#endif
