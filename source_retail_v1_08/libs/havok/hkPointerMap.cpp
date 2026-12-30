// @flags /O2 /GL-
// Havok (third-party physics library): hkPointerMap, an open-addressing table
// of keys followed by their values (an empty key slot holds 0), and the
// object name registry's map, which starts with 16 slots.
#include "hkPointerMap.h"
#include "hkObjectNameRegistry.h"
#include "globals.h"
#include "hkString.h"

// @retail 0x10074f30
int hkPointerMap::getIterator() const
{
	int index;
	for (index = 0; index <= m_hashMod; index++)
	{
		if (m_elem[index] != 0)
		{
			break;
		}
	}
	return index;
}

// @retail 0x10074f50
unsigned long hkPointerMap::getValue(int index) const
{
	return m_elem[m_hashMod + index + 1];
}

// @retail 0x10074f70
void hkPointerMap::setValue(int index, unsigned long value)
{
	m_elem[m_hashMod + index + 1] = value;
}

// @retail 0x10074f90
int hkPointerMap::getNext(int index) const
{
	for (index++; index <= m_hashMod; index++)
	{
		if (m_elem[index] != 0)
		{
			break;
		}
	}
	return index;
}

// @retail 0x10074fc0
hkIndexValid hkPointerMap::isValid(int index) const
{
	return hkIndexValid(index <= m_hashMod);
}

// stores a value under a key, adding the key when it is new; doubles the
// table first when it is half full
// @retail 0x10074fe0
void hkPointerMap::insert(unsigned long key, unsigned long value)
{
	if (m_numElems * 2 > m_hashMod)
	{
		resizeTable(m_hashMod * 2 + 2);
	}
	long index = (key >> 4) * 0x9e3779b1 & m_hashMod;
	for (; m_elem[index] != 0; index = (index + 1) & m_hashMod)
	{
		if (m_elem[index] == key)
		{
			break;
		}
	}
	m_numElems += m_elem[index] != key;
	m_elem[index] = key;
	m_elem[m_hashMod + index + 1] = value;
}

// @retail 0x10075060
unsigned long hkPointerMap::findKey(unsigned long key) const
{
	for (unsigned long index = (key >> 4) * 0x9e3779b1 & m_hashMod; m_elem[index] != 0; index = (index + 1) & m_hashMod)
	{
		if (m_elem[index] == key)
		{
			return index;
		}
	}
	return m_hashMod + 1;
}

// empties a slot (values follow the mask + 1 keys), then moves later keys of
// the same run back into the hole when their home slot allows it
// @retail 0x100750a0
void hkPointerMap::remove(unsigned long hole)
{
	m_numElems--;
	m_elem[hole] = 0;
	unsigned long start = (hole + m_hashMod) & m_hashMod;
	while (m_elem[start] != 0)
	{
		start = (start + m_hashMod) & m_hashMod;
	}
	start = (start + 1) & m_hashMod;
	for (unsigned long index = (hole + 1) & m_hashMod; m_elem[index] != 0; index = (index + 1) & m_hashMod)
	{
		unsigned long const key = m_elem[index];
		unsigned long const home = (key >> 4) * 0x9e3779b1 & m_hashMod;
		if ((index >= start && home > hole) || (index < hole && (home > hole || home <= index)) || (home > hole && home < start))
		{
			continue;
		}
		m_elem[hole] = key;
		m_elem[m_hashMod + 1 + hole] = m_elem[m_hashMod + 1 + index];
		m_elem[index] = 0;
		hole = index;
	}
}

// @retail 0x10075160
hkObjectNameMap::hkObjectNameMap()
{
	m_elem = (unsigned long *)hkMemoryInstance->allocateChunk(0x80, 0x12);
	hkString::memSet(m_elem, 0, 0x80);
	m_numElems = 0;
	m_hashMod = 0xf;
}

// @retail 0x100751a0
hkPointerMap::~hkPointerMap()
{
	hkMemory::getInstance()->deallocateChunk(m_elem, (m_hashMod + 1) * 8, 0x12);
}

// moves the table into new storage of capacity slots (a power of two),
// adding each key again
// @retail 0x100751c0
void hkPointerMap::resizeTable(int capacity)
{
	unsigned long *oldElem = m_elem;
	int old_capacity = m_hashMod + 1;
	m_elem = (unsigned long *)hkMemoryInstance->allocateChunk(capacity * 8, 0x12);
	hkString::memSet(m_elem, 0, capacity * 4);
	m_numElems = 0;
	m_hashMod = capacity - 1;
	for (int i = 0; i < old_capacity; i++)
	{
		if (oldElem[i] != 0)
		{
			insert(oldElem[i], oldElem[old_capacity + i]);
		}
	}
	hkMemoryInstance->deallocateChunk(oldElem, old_capacity * 8, 0x12);
}
