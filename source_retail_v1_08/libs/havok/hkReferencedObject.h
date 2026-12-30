#ifndef HKREFERENCEDOBJECT_H
#define HKREFERENCEDOBJECT_H
// Havok (third-party physics library): the reference-counted object base (retail
// vtable 0x1008e3cc, deleting destructor 0x1003a6d0): a vtable, the size of the
// object's block and a reference count; its own blocks carry memory class 0x10.
// The class allocator macros give a class blocks of its own memory class.
#include "globals.h"

class hkReferencedObject
{
public:
	unsigned short m_memSizeAndFlags;
	unsigned short m_referenceCount;
	hkReferencedObject() { m_referenceCount = 1; }
	// built leaving the count as it is (retail stores none: the MOPP classes,
	// hkOstream, hkOArchive)
	enum CountUntouched { COUNT_UNTOUCHED };
	explicit hkReferencedObject(CountUntouched) {}
	virtual ~hkReferencedObject() {}
	/* drops one reference; the last one deletes the object */
	void removeReference()
	{
		if (--m_referenceCount == 0)
			delete this;
	}
	static void __cdecl operator delete(void *object)
	{
		hkMemoryInstance->deallocateChunk(object,
			((hkReferencedObject *)object)->m_memSizeAndFlags, 0x10);
	}
};
// a class's own operator new: a block from the allocator with the class's tag,
// its size recorded in the object
#define HK_CLASS_ALLOCATION_BODY(tag) \
	{ \
		hkReferencedObject *object = (hkReferencedObject *)hkMemoryInstance->allocateChunk(size, tag); \
		object->m_memSizeAndFlags = (unsigned short)size; \
		return object; \
	}

#define HK_CLASS_SIZED_DELETE(tag) \
	static void operator delete(void *object) \
	{ \
		hkMemoryInstance->deallocateChunk(object, ((hkReferencedObject *)object)->m_memSizeAndFlags, tag); \
	}

#define HK_DECLARE_CLASS_ALLOCATOR(tag) \
	static void *operator new(unsigned int size) HK_CLASS_ALLOCATION_BODY(tag) \
	HK_CLASS_SIZED_DELETE(tag)

// A constructor failure hands the allocation to its tag's shared release
// function. An ordinary delete releases the block sized by the object.
#define HK_DECLARE_CLASS_ALLOCATOR_WITH_RELEASE(tag, block_type, release_function) \
	enum allocation_category { block_category = tag }; \
	static void *operator new(unsigned int size, allocation_category category = block_category) \
		HK_CLASS_ALLOCATION_BODY(category) \
	static void __cdecl operator delete(void *block, allocation_category) \
	{ \
		release_function((block_type *)block); \
	} \
	HK_CLASS_SIZED_DELETE(tag)

#endif
