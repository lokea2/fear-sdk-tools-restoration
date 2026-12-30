// @flags /O2 /GL-
// Reference-object names are owned by the registry, keyed by object address.
#include "hkObjectNameRegistry.h"
#include "hkSingleton.h"
#include "hkClass.h"
#include "hkString.h"
#include "hkMemory.h"

hkObjectNameRegistry *hkObjectNameRegistryInstance;

// @retail 0x2d7270
hkObjectNameRegistry::hkObjectNameRegistry()
{
}

// @retail 0x2d73a0
hkObjectNameRegistry *__cdecl hkCreateObjectNameRegistry()
{
	return new hkObjectNameRegistry;
}

// @retail 0x2d7100
void __cdecl hkDeallocateSizedObject(void *object)
{
	hkMemoryInstance->deallocateChunk(object,
		((hkObjectNameRegistry *)object)->m_memSizeAndFlags, 0x13);
}

// @retail 0x2d70f0 destructor hkObjectNameMap

// @retail 0x2d72c0 deleting hkObjectNameRegistry

// @retail 0x2d72f0
hkObjectNameRegistry::~hkObjectNameRegistry()
{
	int index = m_names.getIterator();
	for (;;)
	{
		hkIndexValid valid = m_names.isValid(index);
		if (!valid.value)
		{
			break;
		}
		void *name = (void *)m_names.getValue(index);
		((hkMemory *)hkMemoryInstance)->deallocate(name);
		index = m_names.getNext(index);
	}
}

// @retail 0x2d7120
unsigned int hkObjectNameRegistry::copyName(hkSerializable const *object, char *buffer, unsigned int size)
{
	unsigned long index = m_names.findKey((unsigned long)object);
	hkIndexValid valid = m_names.isValid(index);
	if (valid.value)
	{
		char const *name = (char const *)m_names.getValue(index);
		hkString::strNcpy(buffer, name, size);
		return hkString::strLen(name);
	}
	return 0;
}

// @retail 0x2d7180
void hkObjectNameRegistry::setName(hkSerializable const *object, char const *name)
{
	unsigned long index = m_names.findKey((unsigned long)object);
	hkIndexValid valid = m_names.isValid(index);
	if (valid.value)
	{
		void *old_name = (void *)m_names.getValue(index);
		((hkMemory *)hkMemoryInstance)->deallocate(old_name);
		if (name)
		{
			m_names.setValue(index, (unsigned long)hkString::strDup(name));
		}
		else
		{
			m_names.remove(index);
		}
	}
	else if (name)
	{
		m_names.insert((unsigned long)object, (unsigned long)hkString::strDup(name));
	}
}

// @retail 0x2d7210
unsigned int hkSerializable::getName(char *buffer, unsigned int size)
{
	if (m_memSizeAndFlags & 0x8000)
	{
		return hkObjectNameRegistryInstance->copyName(this, buffer, size);
	}
	return 0;
}

// @retail 0x2d7240
void hkSerializable::setName(char const *name)
{
	hkObjectNameRegistryInstance->setName(this, name);
	if (name)
	{
		m_memSizeAndFlags |= 0x8000;
	}
	else
	{
		m_memSizeAndFlags &= 0x7fff;
	}
}

// the reflection of hkSerializable itself: a name and nothing else
static const char *hkSerializableClassName = "hkSerializable";
hkClass hkSerializableClass(hkSerializableClassName, 0, 0, 0, 0, 0, 0, 0);

// the service's record (retail 0x1009c320, linked by the initialiser at 0x10086bc0)
static hkSingletonInitNode hkObjectNameRegistryRegistration = { (hkSingletonCreateFunc)hkCreateObjectNameRegistry, 0, (hkReferencedObject **)&hkObjectNameRegistryInstance };
static hkSingletonRegistrar hkObjectNameRegistryRegistrar(&hkObjectNameRegistryRegistration);
