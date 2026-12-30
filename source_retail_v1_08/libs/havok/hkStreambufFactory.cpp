// @flags /O2 /GL-
// Havok (third-party physics library): a deleting destructor.
#include "hkReferencedObject.h"

#include "hkStreambufFactory.h"
#include "hkSingleton.h"

// @retail 0x2da270 deleting hkStreambufFactory


// @retail 0x2d7f40
hkBootstrapService *__cdecl hkCreateBootstrapService()
{
	return new hkBootstrapService;
}

extern hkBootstrapService *hkBootstrapServiceInstance;

// the service's record (retail 0x1009c310, linked by the initialiser at 0x10086b70)
static hkSingletonInitNode hkBootstrapServiceRegistration = { (hkSingletonCreateFunc)hkCreateBootstrapService, 0, (hkReferencedObject **)&hkBootstrapServiceInstance };
static hkSingletonRegistrar hkBootstrapServiceRegistrar(&hkBootstrapServiceRegistration);
