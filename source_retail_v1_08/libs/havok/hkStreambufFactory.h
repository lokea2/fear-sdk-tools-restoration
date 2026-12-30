#ifndef HKSTREAMBUFFACTORY_H
#define HKSTREAMBUFFACTORY_H
#include "hkReferencedObject.h"
#include "hkOstream.h"

class hkStreambufFactory : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x13)
};
// The base-system service registered first (retail vtable 0x10091b0c: the shared
// deleting destructor, then an empty initialize that hkBaseSystemInit calls last;
// retail home 0x1009f434).
class hkBootstrapService : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x13)
	virtual void initialize() {}
};
class hkConsoleStreamWriter;
class hkStreamWriter;
class hkStreamReader;

// The stateless factory has three operations after its deleting destructor.
class hkDefaultStreambufFactory : public hkStreambufFactory
{
public:
	virtual hkConsoleStreamWriter *openConsole(long stream_id);
	virtual hkStreamReader *openReader(char const *name);
	virtual hkStreamWriter *openWriter(char const *name);
};

// Existing prefix view used by the stream-pair constructor.
class hkStreambufFactoryView : public hkReferencedObject
{
public:
	virtual hkStreamWriter *openConsole(long stream_id) = 0;
};
void __cdecl hkDeallocateSizedObject(void *object);

// Retail table 0x411d20: deleting destructor and the two stream accessors.
class hkConsoleStreams : public hkReferencedObject
{
public:
	static void __cdecl operator delete(void *object)
	{
		hkMemoryInstance->deallocateChunk(object,
			((hkConsoleStreams *)object)->m_memSizeAndFlags, 0x13);
	}
	enum allocation_category { block_category = 0x13 };
	static void *operator new(unsigned int size, allocation_category category = block_category)
		HK_CLASS_ALLOCATION_BODY(category)
	static void __cdecl operator delete(void *block, allocation_category)
	{
		hkDeallocateSizedObject(block);
	}
	hkConsoleStreams();
	virtual hkOstream *getStdOut();
	virtual hkOstream *getStdErr();
	hkOstream m_stdOut;
	hkOstream m_stdErr;
};
#endif
