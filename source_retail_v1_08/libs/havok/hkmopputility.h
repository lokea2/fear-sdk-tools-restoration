#ifndef HKMOPPUTILITY_H
#define HKMOPPUTILITY_H
// Havok (PC build): hkMoppUtility, the entry point that compiles a shape
// collection into MOPP code.
#include "mopp_compiler_parts.h"
#include "hkmoppshapemediator.h"

namespace hkMoppUtility
{
	hkMoppCode *__cdecl buildCode(const hkShapeCollection *shapeCollection, const hkMoppCompilerInput &moppInput);
}

#endif
