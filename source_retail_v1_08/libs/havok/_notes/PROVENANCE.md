# Havok (build 20040901) in WorldPacker.dll — restored sources

WorldPacker.dll 1.08 statically links Havok, build 20040901 (`push 0x131CCC5` at 0x1007221A next to
" Havok - Build (%d)\n"). The same Havok build is reconstructed in the Halo 2 (Xbox) decompilation
https://github.com/kirklandsig/halo2-decompiled (GPL-3.0, see LICENSE-halo2-decompiled), commit cfe0fe2,
also built with cl 13.10.3077.

This directory holds only the Havok part of that work:
- `src/`: the 64 `third:havok` sources (config/functions.csv) whose functions are byte-identical to
  WorldPacker.dll's Havok code (139 rows of the 384-row Havok block, fmatch, 2026-12-11).
- `include/`: the Havok headers they need. No Halo game code: `globals.h` is our 30-line stand-in
  (now only the global hkMemoryInstance, typed hkMemory*).
- `flags.tsv`: per-file cl flags (from each source's `@flags`).

Changes against the reference, each rebuilt and re-matched with no exact function lost:
- Havok SDK spellings through `hkbasedefs.h`: `HK_FORCE_INLINE`, `HK_ALIGN16(...)`, `HK_BREAKPOINT()`.
- `__declspec(noinline)` removed (2 places), `#pragma once` replaced with include guards.
- Kept as in the reference: class `__declspec(align(16))`, `__assume(0)` after the breakpoints, the rdtsc
  `__asm` block in `hkMonitorStreamTimers.h`.

PC-build differences restored from WorldPacker (not in the Xbox reference):
- error handler (hkDefaultError): `show` is virtual (slot 12, before function_2d7fb0), takes no level, writes
  through function_2d7fb0 and dumps the stack with hkStackTracer when asked; the two fatal reports write to
  address zero after showing (ICF folds them into one body); hkStackTracer derives from c_b (8 bytes).

Names (2026-12-15): the reference's anonymous names were replaced by real Havok 2.x names (hkClass,
hkString, hkOstream, hkDefaultError, hkMemory/hkPoolMemory, hkBaseSystem, hkMonitorStream, the shape
Cinfo chain ...) from the DLL's own strings, its hkClass reflection and the packer's calls; small TUs were
merged in retail address order.

Halo-only code removed (2026-12-15): fmatch gives a retail function to whatever object code is identical,
so Halo classes with the same bytes stood in for ten real WorldPacker functions (shape Cinfo constructors,
hkShape's deleting destructor, ~hkErrorIdValues, hkClass::getCinfo, the mesh/sphere cinfo functions,
getCollisionSpheresInfo, hkMoppCode::removeReference). Those were written on the real classes (byte-identical),
after which the constraint, motion, list/query shape-view and agent-table sources (11 TUs, 26 headers) matched
nothing in WorldPacker and were deleted (WorldPacker has no constraint or rigid-body code). The rest of WorldPacker's Havok (mostly the 0x10063000-0x10071e00
physics block, 25/203 matched) has no counterpart here and must be restored separately.

Distribution note: this directory is derived from GPL-3.0 code.

PC math (2026-12-12): WorldPacker's Havok is built with SIMD disabled - the Havok block has 4854 x87 and no SSE
instructions - so hkVector4 is four aligned floats with the FPU inline bodies of the Havok SDK
(include/hkmath_fpu.h). The Halo 2 reference only matches code without vector math; vector code is written
fresh in the FPU form (src/hkSphereShape.cpp). Names here are the real Havok 2.x ones where the packer's own
calls or the hkClass reflection strings in the DLL give them.
