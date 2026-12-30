// @flags /O2 /GL-
#include "hkStreambufFactory.h"
#include "hkbasedefs.h"
#include "hkDefaultError.h"
#include "hkBufferedStreamReader.h"
#include "hkStdioStreamWriter.h"
#include "hkMemory.h"
#include "hkBaseSystem.h"

static HK_FORCE_INLINE void initialize_service_array(hkArrayHeader *array)
{
	array->data = 0;
	array->size = 0;
	array->capacity_and_flags = 0x80000000;
}
inline hkDefaultError::hkDefaultError()
{
	initialize_service_array((hkArrayHeader *)&m_silencedLocations);
	initialize_service_array((hkArrayHeader *)&m_disabledIds);
}

// Populated by the singleton registration (hkSingleton.cpp, retail 0x1009f434).
hkBootstrapService *hkBootstrapServiceInstance;
unsigned char hkBaseSystemIsInitialized;
class hkError;
extern hkReferencedObject *hkStreambufFactoryInstance;
class hkConsoleStreams;
extern hkConsoleStreams *hkConsoleStreamsInstance;
extern hkError *hkErrorInstance;
void __cdecl hkMemoryReplaceInstance(hkMemory *);
void __cdecl hkBaseSystemInitSingletons();
void __cdecl hkBaseSystemQuitSingletons();

// The error handler's destructor is the implicit one: the compiler emits it,
// and the deleting form, in this file, which constructs the handler. It
// releases the silenced ids, then the location counts.
// @retail 0x2d84e0 deleting hkDefaultError
// @retail 0x2d8510 destructor hkDefaultError

/* set by the game when Havok should announce itself */
unsigned char hkBaseSystemPrintBanner;

/* FEAR's banner on the first stream once the base system is up */
static void printBanner()
{
	if (hkBaseSystemPrintBanner == 1)
	{
		hkConsoleStreamsInstance->getStdOut()->printf("---------------------------\n");
		hkConsoleStreamsInstance->getStdOut()->printf(" Havok - Build (%d)\n", 20040901);
		hkConsoleStreamsInstance->getStdOut()->printf(" Base system initialized.   \n");
		hkConsoleStreamsInstance->getStdOut()->printf("----------------------------\n");
		hkConsoleStreamsInstance->getStdOut()->flush();
	}
}

/* drops the old service, if any, and installs its replacement */
static HK_FORCE_INLINE void replaceSingleton(hkReferencedObject **slot, hkReferencedObject *replacement)
{
	if (*slot)
		(*slot)->removeReference();
	*slot = replacement;
}

// @retail 0x10073200 (FEAR's hkBaseSystem::init: its own page pool, the
// service setters inlined, and the banner)
int __cdecl hkBaseSystemInit()
{
	if (!hkBaseSystemIsInitialized)
	{
		hkMemoryReplaceInstance(new hkPoolMemory);
		replaceSingleton(&hkStreambufFactoryInstance, new hkDefaultStreambufFactory);
		replaceSingleton((hkReferencedObject **)&hkConsoleStreamsInstance, new hkConsoleStreams);
		replaceSingleton((hkReferencedObject **)&hkErrorInstance, new hkDefaultError);
		hkBaseSystemInitSingletons();
		hkBootstrapServiceInstance->initialize();
		hkBaseSystemIsInitialized = 1;
		printBanner();
	}
	return 0;
}

// @retail 0x10072a20 (hkBaseSystem::quit: the services go, then the allocator)
int __cdecl hkBaseSystemQuit()
{
	if (hkBaseSystemIsInitialized == 1)
	{
		hkBaseSystemQuitSingletons();
		replaceSingleton((hkReferencedObject **)&hkErrorInstance, 0);
		replaceSingleton((hkReferencedObject **)&hkConsoleStreamsInstance, 0);
		replaceSingleton(&hkStreambufFactoryInstance, 0);
		hkMemoryReplaceInstance(0);
		hkBaseSystemIsInitialized = 0;
	}
	return 0;
}
