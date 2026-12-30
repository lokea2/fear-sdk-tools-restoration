// @flags /O2 /GL-
// Havok (third-party physics library): hkMoppCode's reference release; the
// compiled code lives in one block from hkMemory::allocate.
#include "globals.h"
#include "mopp_compiler_parts.h"

// @retail 0x1006b650
void hkMoppCode::removeReference()
{
	if (--m_referenceCount == 0)
	{
		hkMemory *memory = hkMemoryInstance;
		memory->deallocate(this);
	}
}
