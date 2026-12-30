// @flags /O2 /GL-
/* UNKNOWN_22C720.CPP: Havok's pool memory (hkPoolMemory,
   vtable 0x457620; hkMemory.h). Blocks up to 0x2000 bytes come from
   per-size-class free lists, refilled from 0x2000-byte pages; each block
   handed out by allocate or alignedAllocate carries a 16-byte header */

#include <malloc.h>
#include "hkbasedefs.h"
#include "hkMemory.h"
#include "hkOstream.h"

/* FEAR's build takes pool pages and large blocks from the system, aligned, and
   gives them back the same way (retail 0x10071e20 / 0x10071e30, through the
   pointers at 0x1009c300 / 0x1009c304) */
static void *__cdecl system_aligned_malloc(long size, long alignment)
{
	return _aligned_malloc(size, alignment);
}
static void __cdecl system_aligned_free(void *address)
{
	_aligned_free(address);
}
void *(__cdecl *hkSystemAlignedMalloc)(long size, long alignment) = system_aligned_malloc;
void (__cdecl *hkSystemAlignedFree)(void *address) = system_aligned_free;

/* the size class serving a size: sixteen classes from 8 to 0x2000 bytes */
static HK_FORCE_INLINE long size_class_of(long size)
{
	if (size <= 8) return 1;
	if (size <= 0x10) return 2;
	if (size <= 0x20) return 3;
	if (size <= 0x30) return 4;
	if (size <= 0x40) return 5;
	if (size <= 0x60) return 6;
	if (size <= 0x80) return 7;
	if (size <= 0xa0) return 8;
	if (size <= 0xc0) return 9;
	if (size <= 0x100) return 10;
	if (size <= 0x140) return 11;
	if (size <= 0x200) return 12;
	if (size <= 0x400) return 13;
	if (size <= 0x800) return 14;
	if (size <= 0x1000) return 15;
	if (size <= 0x2000) return 16;
	// too large for the pool (the PC build writes to address zero)
	*(int *)0 = 0;
	return -1;
}

/* gives the pool's pages back to the system */
hkPoolMemory::~hkPoolMemory()
{
	while (m_allocated_memory_pages)
	{
		long *page = (long *)m_allocated_memory_pages;
		m_allocated_memory_pages = *(long *)m_allocated_memory_pages;
		hkSystemAlignedFree(page);
	}
}

// @retail 0x10074bd0
hkPoolMemory::hkPoolMemory()
{
	m_current_page_start = 0;
	m_current_page_end = 0;
	m_current_page_space = 0;
	m_allocated_memory_pages = 0;
	for (long i = 16; i >= 0; i--)
	{
		m_free_list[i] = 0;
	}

	long size;
	for (size = 0; size <= 0x200; size++)
	{
		long size_class = size_class_of(size);
		m_small_size_to_row_lut[size] = (hkUint8)size_class;
		m_row_to_size_lut[size_class] = size;
	}
	long *large;
	for (size = 0x400, large = m_large_size_to_row_lut; size < 0x2400; size += 0x400)
	{
		long size_class = size_class_of(size);
		*large++ = size_class;
		m_row_to_size_lut[size_class] = size;
	}

	m_page_statistics[0] = 0;
	m_page_statistics[1] = 0;
	m_page_statistics[2] = 0;
	m_page_statistics[3] = 0;
	m_sizeOfPage = 0x2000;
	m_pageOverhead = 0x40;
	setStackArea((void *)(((unsigned long)pages + 0xf) & ~0xf), 0x4000);
}

/* the pool keeps no statistics: says so on the stream */
// @retail 0x22c720
void hkPoolMemory::printStatistics(hkOstream *os)
{
	os->printf(
		"Statistics are disabled, please enable them in hkbase/config/hkConfigMemoryStats.h\n");
}

/* a block with a header: its size, its memory class and a marker */
// @retail 0x22c740
void *hkPoolMemory::allocate(long size, long memory_class)
{
	long *block = (long *)allocateChunk(size + 16, memory_class);
	block[1] = size;
	block[2] = memory_class;
	block[0] = 0x2345656;
	return block + 4;
}

// @retail 0x22c780
void hkPoolMemory::deallocate(void *address)
{
	if (address)
	{
		long *header = (long *)address - 4;
		header[0] = 0xdeadbeef;
		deallocateChunk(header, header[1] + 16, header[2]);
	}
}

/* as allocate, aligned; the header's last word is the block's offset */
// @retail 0x22c7b0
void *hkPoolMemory::alignedAllocate(long alignment, long size, long memory_class)
{
	long total = alignment + size;
	char *block = (char *)allocateChunk(total + 16, memory_class);
	long *aligned = (long *)((unsigned long)(block + alignment + 15) & ~(alignment - 1));
	aligned[-3] = total;
	aligned[-2] = memory_class;
	aligned[-4] = 0x2345656;
	aligned[-1] = (char *)aligned - block;
	return aligned;
}

// @retail 0x22c800
void hkPoolMemory::alignedDeallocate(void *address)
{
	if (address)
	{
		long *header = (long *)address;
		header[-4] = 0xdeadbeef;
		deallocateChunk((char *)address - header[-1], header[-3] + 16, header[-2]);
	}
}

/* takes a block from its size class's free list; an empty list gets the
   rest of the current page (up to 0x100 bytes of blocks) or, for a large
   class, a whole new page */
// a block of a size class whose free list is empty: cut from the current
// page (the rest of a small class's share going to its free list) or from a
// fresh page; none when the pages are used up
// a block of a size class whose free list is empty: cut from the current
// page (the rest of a small class's share going to its free list) or from a
// fresh page taken from the system
static HK_FORCE_INLINE void *refill_small(hkPoolMemory *pool, long size_class)
{
	long class_size = pool->m_row_to_size_lut[size_class];
	long offset = class_size;
	if ((unsigned long)(pool->m_current_page_space + class_size) > (unsigned long)pool->m_current_page_end)
	{
		long *page = (long *)hkSystemAlignedMalloc(0x2000 + 0x40, 0x40);
		page[0] = pool->m_allocated_memory_pages;
		pool->m_allocated_memory_pages = (long)page;
		long first = (long)page + 0x40;
		pool->m_current_page_start = first;
		pool->m_current_page_space = first;
		pool->m_current_page_end = first + 0x2000;
		pool->m_page_statistics[0]++;
	}
	char *result = (char *)pool->m_current_page_space;
	pool->m_current_page_space = pool->m_current_page_space + class_size;
	long in_use = pool->m_blocks_in_use[size_class].m_count;
	for (; offset < 0x100; offset += class_size)
	{
		char *block = (char *)pool->m_current_page_space;
		if ((unsigned long)((long)block + class_size) >= (unsigned long)pool->m_current_page_end)
		{
			break;
		}
		pool->m_blocks_in_use[size_class].m_count--;
		*(long *)block = pool->m_free_list[size_class];
		pool->m_free_list[size_class] = (long)block;
		pool->m_current_page_space += class_size;
	}
	pool->m_blocks_in_use[size_class].m_count = in_use;
	return result;
}

static HK_FORCE_INLINE void *refill_large(hkPoolMemory *pool, long size_class)
{
	long class_size = pool->m_row_to_size_lut[size_class];
	long *page = (long *)hkSystemAlignedMalloc(0x2000 + 0x40, 0x40);
	if (pool->m_allocated_memory_pages)
	{
		page[0] = *(long *)pool->m_allocated_memory_pages;
		*(long *)pool->m_allocated_memory_pages = (long)page;
	}
	else
	{
		page[0] = 0;
		pool->m_allocated_memory_pages = (long)page;
	}
	pool->m_page_statistics[0]++;
	long in_use = pool->m_blocks_in_use[size_class].m_count;
	char *result = (char *)page + 0x40;
	char *block = result + class_size;
	for (long offset = class_size; offset < 0x2000; offset += class_size, block += class_size)
	{
		pool->m_blocks_in_use[size_class].m_count--;
		*(long *)block = pool->m_free_list[size_class];
		pool->m_free_list[size_class] = (long)block;
	}
	pool->m_blocks_in_use[size_class].m_count = in_use;
	return result;
}

// @retail 0x22c830
void *hkPoolMemory::allocateChunk(long size, long memory_class)
{
	if (size <= 0x2000)
	{
		long size_class;
		if (size <= 0x200)
		{
			size_class = (signed char)m_small_size_to_row_lut[size];
		}
		else
		{
			size_class = m_large_size_to_row_lut[(size - 1) >> 10];
		}
		long *free_block = (long *)m_free_list[size_class];
		m_blocks_in_use[size_class].m_count++;
		if (free_block)
		{
			m_free_list[size_class] = *free_block;
			return free_block;
		}
		return size <= 0x200 ? refill_small(this, size_class) : refill_large(this, size_class);
	}
	return hkSystemAlignedMalloc(size, 0x40);
}

/* returns a block to its size class's free list */
// @retail 0x22ca00
void hkPoolMemory::deallocateChunk(void *address, long size, long memory_class)
{
	if (address)
	{
		if (size <= 0x2000)
		{
			long size_class;
			if (size <= 0x200)
			{
				size_class = (signed char)m_small_size_to_row_lut[size];
			}
			else
			{
				size_class = m_large_size_to_row_lut[(size - 1) >> 10];
			}
			m_blocks_in_use[size_class].m_count--;
			*(long *)address = m_free_list[size_class];
			m_free_list[size_class] = (long)address;
		}
		else
		{
			hkSystemAlignedFree(address);
		}
	}
}

/* the pages' size, the bytes in use, and two counters */
// @retail 0x22ca70
void hkPoolMemory::calculateStatistics(hkMemoryStatistics &stats)
{
	stats.m_available = m_page_statistics[2];
	stats.m_totalAvailable = m_page_statistics[3];
	long used = 0;
	for (long i = 1; i < 17; i++)
	{
		used += m_blocks_in_use[i].m_count * m_row_to_size_lut[i];
	}
	stats.m_allocated = (m_sizeOfPage + m_pageOverhead) * m_page_statistics[0];
	stats.m_used = used;
}
