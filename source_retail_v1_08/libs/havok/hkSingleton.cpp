// @flags /O2 /GL-
#include "hkArrayUtil.h"
#include "hkReferencedObject.h"
#include "hkSingleton.h"
#include "globals.h"

// Pointer array used by the library singleton registration passes.
struct hkSingletonInitNodeArray
{
	hkSingletonInitNode **data;
	long size;
	long capacity_and_flags;
	hkSingletonInitNodeArray() : data(0), size(0), capacity_and_flags(0x80000000) {}
	~hkSingletonInitNodeArray();
	void append(hkSingletonInitNode *entry)
	{
		if (size == (capacity_and_flags & 0x7fffffff))
			hkArrayUtil_reserveMore(this, sizeof(*data));
		data[size++] = entry;
	}
};

// @retail 0x2d7540
hkSingletonInitNodeArray::~hkSingletonInitNodeArray()
{
	if ((capacity_and_flags & 0x80000000) == 0)
	{
		hkMemory::getInstance()->deallocateChunk(data,
			(capacity_and_flags & 0x7fffffff) * 4, 0x12);
	}
}

hkSingletonInitNode *hkSingletonInitList;

// Create services whose dependencies are ready, postponing failed factories
// until a later pass. Successful retries rejoin the registration list.
// @retail 0x2d7ca0
void __cdecl hkBaseSystemInitSingletons()
{
	hkSingletonInitNode **link = &hkSingletonInitList;
	hkSingletonInitNode *entry = *link;
	hkSingletonInitNodeArray pending;
	while (entry)
	{
		if (!*entry->m_value)
		{
			hkReferencedObject *object = entry->m_createFunc();
			if (object)
			{
				*entry->m_value = object;
			}
			else
			{
				pending.append(entry);
				hkSingletonInitNode *next = entry->m_next;
				(*link)->m_next = 0;
				*link = next;
				entry = next;
				continue;
			}
		}
		link = &entry->m_next;
		entry = *link;
	}
	while (pending.size)
	{
		for (long i = pending.size - 1; i >= 0; --i)
		{
			entry = pending.data[i];
			hkReferencedObject *object = entry->m_createFunc();
			if (object)
			{
				*entry->m_value = object;
				*link = entry;
				link = &entry->m_next;
				--pending.size;
				pending.data[i] = pending.data[pending.size];
			}
		}
	}
}

// @retail 0x2d7dd0
void __cdecl hkBaseSystemQuitSingletons()
{
	hkSingletonInitNodeArray entries;
	hkArrayUtil_reserve(&entries, 16, sizeof(*entries.data));
	for (hkSingletonInitNode *entry = hkSingletonInitList; entry; entry = entry->m_next)
		entries.append(entry);
	for (long i = entries.size - 1; i >= 0; --i)
	{
		hkReferencedObject *object = *entries.data[i]->m_value;
		// FEAR's build has no release callback: the last reference deletes
		object->m_referenceCount--;
		if (!object->m_referenceCount)
			delete object;
		*entries.data[i]->m_value = 0;
	}
}
