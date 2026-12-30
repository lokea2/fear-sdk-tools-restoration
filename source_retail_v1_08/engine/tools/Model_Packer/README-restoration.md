# ModelPacker.dll 1.08 (FEAR SDK): matching decompilation, work in progress

Status at this snapshot: 1052 of 1060 functions byte-identical to the retail DLL (fmatch, relocations masked).
Sources: this folder (ModelPacker-only files) and ../shared/model (the model library shared with ModelEdit).
Build: VC++ 2003 (13.10.3077) under wine, flags in build-cc.sh.txt (/O2 /GX /MD /Op- /GS ...).
ltaModel.cpp, manifold.cpp and lta2ltb_d3d.cpp were built with a precompiled header in retail
(inline std::string members such as c_str() become msvcp71 import calls); the other files were not.
Retail differences from Jupiter found so far: ModelAnim has no virtual functions (first member AnimNode **m_AnimNodes),
ChildInfo/ChildNodeMap layout, CModelPhysics at Model+0x44, CLTATranslStatus enum without SUCCEED,
ModelNode::m_ScratchData is a uint8 "used by a piece LOD" flag. Assert line numbers are reproduced with #line.
CModelMesh::GetNumMaterials/GetIndexDataSize receive their argument in a register in retail (whole-program
optimization, /LTCG); they can only match in a /LTCG link, calling-convention keywords are not used to force it.
Not yet in a build copy under monolith-research/vc71 (MANIFEST build column "-"); the working build is outside the repo.

Build notes (2026-12-22): model_save.cpp is built without the precompiled header (retail inlines c_str there);
ModelPacker also links PreProcessor/Packer_PC/NvTriStrip (NvTriStrip.cpp, NvTriStripObjects.cpp) and
libs/ltamgr ltaconverter.cpp / ltautil.cpp from this tree.

Snapshot notes (2026-12-22, 1044/1060; 2 of the remaining 16 are MFC CString::GetLength copies):
physicsshapeutil.cpp is its own object file in retail. ReadNodePhysics moved from Physics_Packer.cpp to
ltaModel.cpp (inlined into ReadModelPhysics there). Some authors' leftovers are reproduced as they are in the
binary: ModelAllocations::InitFromModel fetches each piece twice (`pPiece = pModel->GetPiece(iPiece);` is
unused, as in the Jupiter version's loop), and cmd_ApplyAddChildModels logs the full path, not the relative
name, when a child model fails to load.

Retail has two object files for the model physics, placed apart by the linker (PackerOutput, PackerProperty and
PackerPropList sit between them): modelphysics.cpp reads and writes the physics LTA data (shape and constraint
classes, CModelPhysics) and Physics_Packer.cpp packs it. The shape and constraint classes live in physicsshapes.h,
not in modelphysics.h: when model.h pulls them in, ltaModel's ParseTreeToModel picks another register. The names
modelphysics.cpp and physicsshapes.h are not known (no asserts in that code).
