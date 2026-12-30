// @flags /O2 /GL-
// Havok's service instances (memory, error handler, console streams, stream
// factory) and the memory's replacement: the previous one released first.
#include "hkMemory.h"
#include "hkReferencedObject.h"

class hkError;
hkError *hkErrorInstance;
class hkConsoleStreams;
hkConsoleStreams *hkConsoleStreamsInstance;
hkReferencedObject *hkStreambufFactoryInstance;
hkMemory *hkMemoryInstance;

// Older score 22: retail keeps a separate counter address and a test before its
// store. The compiler folds those operations into the object's field access.
// Prefix decrement scores 26; explicit-count and pointer-helper forms 22.
// coldspear (11-18) walk against retail, fast build on r858: MATCH. Retail tests the global once (0x2d6fe5), keeps
// the counter's address apart from the object (add eax,4 at 0x2d6fee, store at 0x2d6ff4) and calls the deleting
// destructor with no null test (0x2d6ffc). That is a reference release written as a member that ends in
// `delete this`, called through the global it tests: hkMemory::removeReference() in
// hkMemory.h. The same member called through a local copy of the global scores 26, the member's body written
// out here 22, and a header pointer tested in place of the object 8.
// @retail 0x2d6fe0
void __cdecl hkMemoryReplaceInstance(hkMemory *replacement)
{
	if (hkMemoryInstance)
		hkMemoryInstance->removeReference();
	hkMemoryInstance = replacement;
}

