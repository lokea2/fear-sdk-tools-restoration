/* HKMEMORY.H: the memory Havok allocates from (src/hkMemory.cpp, src/hkPoolMemory.cpp). */

#ifndef HKMEMORY_H
#define HKMEMORY_H

#include "hkbasedefs.h"
class hkOstream;
/* what calculateStatistics fills in: the bytes of the pages taken from the
   system, the bytes in use, and two more counters of the pool */
struct hkMemoryStatistics
{
	long m_allocated;
	long m_used;
	long m_available;
	long m_totalAvailable;
};

// memory classes the blocks are tagged with (the ones code outside Havok names)
enum hkMemoryClass
{
	HK_MEMORY_CLASS_ARRAY = 0x12,
	HK_MEMORY_CLASS_STREAM = 0x15
};

/* the reference count Havok's objects start with */
struct hkMemoryReferenceCount
{
	hkMemoryReferenceCount()
	{
		m_referenceCount = 1;
	}

	/* FEAR's Havok build: three words ahead of the count */
	long m_unused[3];
	long m_referenceCount;
};

/* Havok's memory interface (vtable 0x453760; its functions are pure) */
class hkMemory : public hkMemoryReferenceCount
{
public:
	/* three zeros, then -1, in one loop: its stores stay in a block of
	   their own ahead of the derived constructors' (0x146b80, 0x22c3e0) */
	hkMemory()
	{
		for (long i = 0; i < STACK_STATE_SIZE; i++)
		{
			m_stack[i] = i == STACK_OVERFLOW_BLOCK ? -1 : 0;
		}
	}

	virtual void *allocate(long size, long memory_class) = 0;
	virtual void deallocate(void *address) = 0;
	virtual void *alignedAllocate(long alignment, long size, long memory_class) = 0;
	virtual void alignedDeallocate(void *address) = 0;
	virtual void *allocateChunk(long size, long memory_class) = 0;
	virtual void deallocateChunk(void *address, long size, long memory_class) = 0;
	virtual void printStatistics(hkOstream *os) = 0;
	virtual void calculateStatistics(hkMemoryStatistics &stats) = 0;
	virtual ~hkMemory() {}
	/* library functions (0x2d7020, 0x2d7090) */
	virtual void *onStackOverflow(long size);
	virtual void onStackUnderflow(void *block, long size);

	/* drops one reference; the last one deletes the allocator (0x2d6fe0) */
	void removeReference()
	{
		if (--m_referenceCount == 0)
			delete this;
	}

	/* the memory Havok allocates from (globals.h) */
	static hkMemory *getInstance();

	/* the stack hkLocalArray takes its storage from */
	HK_FORCE_INLINE void *allocateStack(int nbytes)
	{
		int stackFree = m_stack[STACK_FREE];
		if (nbytes > stackFree)
		{
			return onStackOverflow(nbytes);
		}
		char *p = (char *)m_stack[STACK_CURRENT];
		m_stack[STACK_CURRENT] = (long)(p + nbytes);
		m_stack[STACK_FREE] = stackFree - nbytes;
		return p;
	}
	HK_FORCE_INLINE void deallocateStack(void *p, int nbytes)
	{
		if (nbytes && (p == (void *)m_stack[STACK_OVERFLOW_BLOCK] || !m_stack[STACK_OVERFLOW_BLOCK]))
		{
			onStackUnderflow(p, nbytes);
		}
		else
		{
			m_stack[STACK_CURRENT] -= nbytes;
			m_stack[STACK_FREE] += nbytes;
		}
	}

	/* the stack's first area (library code, 0x2d6fc0) */
	void setStackArea(void *buffer, long size);

	long m_unknown14[3];
	/* the state of the stack hkLocalArray takes its storage from: the free
	   part of the current area, the page an overflow took and the block it
	   handed out (-1 while none is in use); an overflow page starts with
	   the state it replaced. One array: the constructor's loop over it keeps
	   its stores ahead of the derived constructors' */
	enum { STACK_CURRENT, STACK_FREE, STACK_PAGE, STACK_OVERFLOW_BLOCK, STACK_STATE_SIZE };
	long m_stack[STACK_STATE_SIZE];
};

/* the pool's count of the blocks of one size in use, zero when built */
struct hkPoolMemoryFreeList
{
	hkPoolMemoryFreeList()
	{
		m_count = 0;
	}

	long m_count;
};

/* Havok's pool memory (vtable 0x457620; constructor 0x22c3e0) */
class hkPoolMemory : public hkMemory
{
public:
	hkPoolMemory();
	virtual ~hkPoolMemory();

	virtual void *allocate(long size, long memory_class);
	virtual void deallocate(void *address);
	virtual void *alignedAllocate(long alignment, long size, long memory_class);
	virtual void alignedDeallocate(void *address);
	virtual void *allocateChunk(long size, long memory_class);
	virtual void deallocateChunk(void *address, long size, long memory_class);
	virtual void printStatistics(hkOstream *os);
	virtual void calculateStatistics(hkMemoryStatistics &stats);

	/* the fraction of the pool's blocks in use (0x22cb90) */
	hkReal getUsedFraction(void);

	long m_allocated_memory_pages;
	long m_current_page_start;
	long m_current_page_end;
	long m_current_page_space;
	long m_free_list[17];
	/* the largest size each size class serves */
	long m_row_to_size_lut[17];
	/* the size class of each size up to 0x200 */
	hkUint8 m_small_size_to_row_lut[0x201];
	hkUint8 unknown2ad[3];
	/* the size class of each multiple of 0x400 up to 0x2000 */
	long m_large_size_to_row_lut[8];
	/* [0]: the pages taken from the system; [2] and [3] are reported as the
	   available and total available bytes */
	long m_page_statistics[4];
	long m_sizeOfPage;
	long m_pageOverhead;
	hkPoolMemoryFreeList m_blocks_in_use[17];
	long unknown32c;
	long unknown330;
	/* FEAR's pool: 0x4000 bytes of pages, aligned to 16 */
	hkUint8 pages[0x4360 - 0x350];
};

/* a fixed buffer: allocations grow up from its start, and the table of
   them (8 bytes each) down from its end (vtable 0x4576a4; its functions
   are at 0x22c0a0..0x22c330) */
class hkFixedMemoryBase : public hkMemory
{
public:
	hkFixedMemoryBase(void *buffer, long size)
	{
		m_buffer = buffer;
		m_size = size & 0x0ffffffc;
		m_count = 0;
	}

	void *m_buffer;
	long m_size;
	long m_count;
	hkUint8 unknown24[0x30 - 0x24];
};

class hkFixedMemory : public hkFixedMemoryBase
{
public:
	hkFixedMemory(void *buffer, long size) :
		hkFixedMemoryBase(buffer, size)
	{
	}


	/* the fixed-buffer side */
	virtual void *allocate(long size, long memory_class);
	virtual void deallocate(void *address);
	virtual void *alignedAllocate(long alignment, long size, long memory_class);
	virtual void alignedDeallocate(void *address);
	virtual void *allocateChunk(long size, long memory_class);
	virtual void deallocateChunk(void *address, long size, long memory_class);
	virtual void printStatistics(hkOstream *) {}
	virtual void calculateStatistics(hkMemoryStatistics &) {}
};

#endif
