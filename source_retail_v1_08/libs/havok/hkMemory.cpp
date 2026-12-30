// @flags /O2 /GL-
// Overflow stack pages save the previous stack state ahead of their payload.
#include "hkMemory.h"
#include "globals.h"
#include <string.h>

// @retail 0x10071e40
void hkMemory::setStackArea(void *buffer, long size)
{
	m_stack[STACK_CURRENT] = (long)buffer;
	m_stack[STACK_FREE] = size;
}

// @retail 0x2d7020
void *hkMemory::onStackOverflow(long size)
{
	long capacity = size > 0x1000 ? size : 0x1000;
	char *page = (char *)hkMemoryInstance->allocateChunk(capacity + 16, 0x12);
	memcpy(page, m_stack, sizeof(m_stack));
	char *payload = page + 16;
	m_stack[STACK_OVERFLOW_BLOCK] = (long)payload;
	m_stack[STACK_CURRENT] = (long)(payload + size);
	m_stack[STACK_FREE] = capacity - size;
	m_stack[STACK_PAGE] = (long)page;
	return payload;
}

// @retail 0x2d7090
void hkMemory::onStackUnderflow(void *block, long size)
{
	char *page = (char *)m_stack[STACK_OVERFLOW_BLOCK] - 16;
	long capacity = m_stack[STACK_FREE] + size + 16;
	memcpy(m_stack, page, sizeof(m_stack));
	hkMemoryInstance->deallocateChunk(page, capacity, 0x12);
}
