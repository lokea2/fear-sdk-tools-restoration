#ifndef HKOBJECTNAMEREGISTRY_H
#define HKOBJECTNAMEREGISTRY_H

#include "hkSerializable.h"
#include "hkPointerMap.h"
#include "hkReferencedObject.h"

// Distinct registry member table: retail's EH cleanup uses its implicit
// forwarding destructor at 0x2d70f0, rather than the base destructor directly.
struct hkObjectNameMap : hkPointerMap
{
	hkObjectNameMap();
};

// Polymorphic reference header (8 bytes), followed by the name table.
// Retail constructor 0x2d7270 and destructor 0x2d72f0 establish this layout.
class hkObjectNameRegistry : public hkReferencedObject
{
public:
	hkObjectNameRegistry();
	virtual ~hkObjectNameRegistry();

	static void *operator new(unsigned int size)
	{
		hkObjectNameRegistry *object = (hkObjectNameRegistry *)
			hkMemoryInstance->allocateChunk(size, 0x13);
		object->m_memSizeAndFlags = (unsigned short)size;
		return object;
	}
	hkObjectNameMap m_names;

	static void __cdecl operator delete(void *object)
	{
		hkMemoryInstance->deallocateChunk(object,
			((hkObjectNameRegistry *)object)->m_memSizeAndFlags, 0x13);
	}

	unsigned int copyName(hkSerializable const *object, char *buffer, unsigned int size);
	void setName(hkSerializable const *object, char const *name);
};

extern hkObjectNameRegistry *hkObjectNameRegistryInstance;

#endif
