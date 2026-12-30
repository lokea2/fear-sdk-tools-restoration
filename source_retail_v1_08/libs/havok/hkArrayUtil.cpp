// @flags /O2 /GL-
// Havok (third-party physics library): reallocating its growable arrays.
#include "hkArrayUtil.h"
#include "hkString.h"

// @retail 0x2d9160
void __cdecl hkArrayUtil_reserve(void *array, long capacity, long element_size)
{
	hkArrayHeader *self = (hkArrayHeader *)array;
	void *data = hkMemoryInstance->allocateChunk(capacity * element_size, 0x12);
	hkString::memCpy(data, self->data, self->size * element_size);
	if ((self->capacity_and_flags & 0x80000000) == 0)
	{
		hkMemoryInstance->deallocateChunk(self->data, (self->capacity_and_flags & 0x7fffffff) * element_size, 0x12);
	}
	self->data = data;
	self->capacity_and_flags = capacity;
}

// @retail 0x2d91d0
void __cdecl hkArrayUtil_reserveMore(void *array, long element_size)
{
	hkArrayHeader *self = (hkArrayHeader *)array;
	long capacity = self->size * 2;
	if (self->size == 0)
	{
		capacity = 1;
	}
	void *data = hkMemoryInstance->allocateChunk(capacity * element_size, 0x12);
	hkString::memCpy(data, self->data, self->size * element_size);
	if ((self->capacity_and_flags & 0x80000000) == 0)
	{
		hkMemoryInstance->deallocateChunk(self->data, (self->capacity_and_flags & 0x7fffffff) * element_size, 0x12);
	}
	self->data = data;
	self->capacity_and_flags = capacity;
}
