/* HKARRAY_PC.H (WorldPacker Havok, PC build): the growable array. The top bit
   of the capacity says the array does not own its storage (an inplace array
   or borrowed memory); array blocks use memory class 0x12. */

#ifndef HKARRAY_PC_H
#define HKARRAY_PC_H

#include "hkArrayUtil.h"
#include "hkSerializable.h"

template <typename T>
class hkArray
{
public:
	enum
	{
		CAPACITY_MASK = 0x7fffffff,
		DONT_DEALLOCATE_FLAG = 0x80000000
	};

	HK_FORCE_INLINE hkArray() : m_data(0), m_size(0), m_capacityAndFlags(DONT_DEALLOCATE_FLAG) {}
	HK_FORCE_INLINE hkArray(T *buffer, int size, int capacity)
		: m_data(buffer), m_size(size), m_capacityAndFlags(capacity | DONT_DEALLOCATE_FLAG) {}
	HK_FORCE_INLINE ~hkArray() { releaseMemory(); }

	HK_FORCE_INLINE hkArray &operator=(const hkArray &a)
	{
		if (getCapacity() < a.getSize())
		{
			releaseMemory();
			m_data = static_cast<T *>(hkMemoryInstance->allocateChunk(a.getSize() * sizeof(T), 0x12));
			m_capacityAndFlags = a.getSize();
		}
		m_size = a.getSize();
		copy(begin(), a.begin(), a.getSize());
		return *this;
	}

	static HK_FORCE_INLINE void __cdecl copy(T *dst, const T *src, int n)
	{
		for (int i = 0; i < n; ++i)
		{
			dst[i] = src[i];
		}
	}

	HK_FORCE_INLINE int getSize() const { return m_size; }
	HK_FORCE_INLINE int getCapacity() const { return m_capacityAndFlags & CAPACITY_MASK; }
	HK_FORCE_INLINE T &operator[](int i) { return m_data[i]; }
	HK_FORCE_INLINE const T &operator[](int i) const { return m_data[i]; }

	HK_FORCE_INLINE T *begin() { return m_data; }
	HK_FORCE_INLINE const T *begin() const { return m_data; }
	HK_FORCE_INLINE void clear() { m_size = 0; }

	HK_FORCE_INLINE void reserve(int n)
	{
		if (getCapacity() < n)
		{
			hkArrayUtil_reserve(this, n, sizeof(T));
		}
	}

	HK_FORCE_INLINE void setSize(int size)
	{
		int cap = getCapacity();
		if (cap < size)
		{
			const int cap2 = 2 * cap;
			const int newSize = (size < cap2) ? cap2 : size;
			hkArrayUtil_reserve(this, newSize, sizeof(T));
		}
		m_size = size;
	}

	HK_FORCE_INLINE T *expandBy(int n)
	{
		int oldSize = m_size;
		setSize(oldSize + n);
		return m_data + oldSize;
	}

	HK_FORCE_INLINE T *expandByUnchecked(int n)
	{
		int oldSize = m_size;
		m_size = oldSize + n;
		return m_data + oldSize;
	}

	HK_FORCE_INLINE T &expandOne()
	{
		if (m_size == getCapacity())
		{
			hkArrayUtil_reserveMore(this, sizeof(T));
		}
		return m_data[m_size++];
	}

	HK_FORCE_INLINE void pushBack(const T &e)
	{
		if (m_size == getCapacity())
		{
			hkArrayUtil_reserveMore(this, sizeof(T));
		}
		m_data[m_size++] = e;
	}

	HK_FORCE_INLINE T &back() { return m_data[m_size - 1]; }
	HK_FORCE_INLINE void popBack() { m_size--; }

	HK_FORCE_INLINE void releaseMemory()
	{
		if ((m_capacityAndFlags & DONT_DEALLOCATE_FLAG) == 0)
		{
			T *data = m_data;
			hkMemory::getInstance()->deallocateChunk(data, getCapacity() * sizeof(T), 0x12);
		}
	}

	T *m_data;
	int m_size;
	int m_capacityAndFlags;
};

template <typename T, unsigned N>
class hkInplaceArray : public hkArray<T>
{
public:
	HK_FORCE_INLINE hkInplaceArray(int size = 0) : hkArray<T>(m_storage, size, N) {}
	HK_FORCE_INLINE ~hkInplaceArray() {}

	T m_storage[N];
};

#endif
