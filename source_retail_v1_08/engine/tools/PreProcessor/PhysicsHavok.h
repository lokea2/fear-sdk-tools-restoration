#ifndef PHYSICS_HAVOK_H
#define PHYSICS_HAVOK_H

// The Havok the physics packer calls: geometry and mass utilities, the MOPP
// compiler over a mesh shape, and the archive the code is written through.
#include "HavokAbstractIO.h"
#include "hkBaseSystem.h"
#include "hkgeomhull.h"
#include "hkinertiatensorcomputer.h"
#include "hkMeshShape.h"
#include "hkmopputility.h"
#include "hkMoppCode.h"
#include "hkMoppCodeStreamer.h"
#include "hkOArchive.h"

// the engine's hooks that bring Havok's base system up and down
extern int (__cdecl *g_pInitializeHavok)();
extern int (__cdecl *g_pShutdownHavok)();

#endif
