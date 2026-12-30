#ifndef HKARRAYUTIL_H
#define HKARRAYUTIL_H
// Havok (third-party physics library): its growable arrays (data, size, and a
// capacity whose top bit says the array does not own its storage), and the
// helpers that reallocate them.
#include "hkReferencedObject.h"
#include "hkbasedefs.h"

struct hkArrayHeader
{
	void *data;
	long size;
	long capacity_and_flags;
};

// reallocates the array with room for `capacity` elements
void __cdecl hkArrayUtil_reserve(void *array, long capacity, long element_size);
// doubles the array's capacity (to 1 when it was 0)
void __cdecl hkArrayUtil_reserveMore(void *array, long element_size);

// the members of the same array with elements of type `type`, and its inline
// operations (macros, not a template: the build instantiates templates where
// inlining is off)
#define ELEMENTS_2D91D0_MEMBERS(type) \
	type *data; \
	long size; \
	long capacity_and_flags; \
	ELEMENTS_2D91D0_OPERATIONS(type)

#define ELEMENTS_2D91D0_OPERATIONS(type) \
	/* the slot after the last element, the array grown first when full */ \
	HK_FORCE_INLINE type &next_slot() \
	{ \
		if (size == (capacity_and_flags & 0x7fffffff)) \
		{ \
			hkArrayUtil_reserveMore(this, sizeof(type)); \
		} \
		return data[size++]; \
	} \
	/* stores a copy of `value` after the last element, the array grown \
	   first when full */ \
	HK_FORCE_INLINE void append_copy(type const &value) \
	{ \
		if (size == (capacity_and_flags & 0x7fffffff)) \
		{ \
			hkArrayUtil_reserveMore(this, sizeof(type)); \
		} \
		data[size] = value; \
		size++; \
	} \
	/* room for at least `count` elements, at least twice the old room */ \
	HK_FORCE_INLINE void ensure_capacity(long count) \
	{ \
		long capacity = capacity_and_flags & 0x7fffffff; \
		if (capacity < count) \
		{ \
			capacity *= 2; \
			hkArrayUtil_reserve(this, count >= capacity ? count : capacity, sizeof(type)); \
		} \
	} \
	HK_FORCE_INLINE void resize(long count) \
	{ \
		ensure_capacity(count); \
		size = count; \
	} \
	HK_FORCE_INLINE type &operator[](long index) { return data[index]; } \
	HK_FORCE_INLINE type const &operator[](long index) const { return data[index]; } \
	HK_FORCE_INLINE void remove_at(long index) \
	{ \
		size--; \
		(*this)[index] = (*this)[size]; \
	}

// declares `name`, the array of `type`, which can also append an element
// passed by value
#define ELEMENTS_2D91D0(name, type) \
	struct name \
	{ \
		ELEMENTS_2D91D0_MEMBERS(type) \
		/* stores `value` after the last element, the array grown first when full */ \
		HK_FORCE_INLINE void append(type value) \
		{ \
			if (size == (capacity_and_flags & 0x7fffffff)) \
			{ \
				hkArrayUtil_reserveMore(this, sizeof(type)); \
			} \
			data[size] = value; \
			size++; \
		} \
	}

// declares `name`, the array of `type`, for an element type with 16-byte
// alignment, which cannot be passed by value
#define ELEMENTS_2D91D0_ALIGNED(name, type) \
	struct name \
	{ \
		ELEMENTS_2D91D0_MEMBERS(type) \
	}

#endif
