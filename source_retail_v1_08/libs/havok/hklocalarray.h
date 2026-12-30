/* HKLOCALARRAY.H (WorldPacker Havok, PC build): an array whose storage comes
   from the thread's stack allocator; the 2004 build rounds the block up to 16
   bytes and gives it back when the array goes out of scope. */

#ifndef HKLOCALARRAY_H
#define HKLOCALARRAY_H

#include "hkarray_pc.h"
#include "globals.h"

template <typename T>
class hkLocalArray : public hkArray<T>
{
public:
	inline hkLocalArray(int capacity)
		: hkArray<T>()
	{
		hkMemory *memory = hkMemory::getInstance();
		this->m_data = static_cast<T *>(memory->allocateStack((capacity * sizeof(T) + 15) & ~15));
		this->m_capacityAndFlags = capacity | hkArray<T>::DONT_DEALLOCATE_FLAG;
		m_localMemory = this->m_data;
		m_initialCapacity = capacity;
	}

	HK_FORCE_INLINE ~hkLocalArray()
	{
		hkMemory::getInstance()->deallocateStack(m_localMemory, (m_initialCapacity * sizeof(T) + 15) & ~15);
	}

	T *m_localMemory;
	int m_initialCapacity;
};

#endif
