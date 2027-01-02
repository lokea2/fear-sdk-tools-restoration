# F.E.A.R. SDK Tools Restoration

Source code for the tools behind F.E.A.R., restored from the released programs.

Monolith Productions shipped the F.E.A.R. SDK with its level editor, model editor, database editor, and asset packers as compiled programs only. This project recovers their C++ source function by function, with one strict goal: **the restored code, built with the original compiler, should produce the same machine code as the original program.**

- **24 programs** restored: graphical editors, asset packers, command-line utilities, and support DLLs.
- **About 4 MB of machine code** compared with the originals instruction by instruction, including calls, strings, tables, and resources.
- **3 functions** are known to differ still, by 4, 8, and 10 bytes of instruction order or registers. Their text is believed to be right: the order depends on header files of the authors that are not known. In StringEdit one function of Microsoft's own library (an insert into `vector<bool>`) differs in the same way.
- **Real output compared**, not only code: packed worlds, animation trees, game databases, and saved records.
- **Original file layout**: the paths come from the names that the programs themselves contain.

The authors' mistakes are kept on purpose. This is a record of the tools as they were; fixes and improvements belong in forks.

## What you can do with it

- **Learn** how a commercial game engine of 2005 turned editor data into game files: BSP and sector visibility, navigation meshes, physics shapes, vertex compression, resource streaming, and animation decision trees.
- **Understand the file formats** from the code that writes them, instead of guessing from hex dumps.
- **Build on the tools**: fix old bugs, lift limits, or port a packer in your own fork.
- **Study matching decompilation** of Visual C++ 7.1 and MFC programs on a large example.

## Restored tools

"Exact" means that every function written by the tool's authors compiles to the original instructions. Otherwise the table names the functions that still differ.

### F.E.A.R. SDK 1.08, Visual C++ .NET 2003

Sources: [`source_retail_v1_08`](source_retail_v1_08/)

| Tool | What it does | Known differences |
| --- | --- | --- |
| **WorldEdit** | Level editor (DEdit) | `CMoArray::Remove` |
| **ModelEdit** | Model and animation editor | Exact |
| **GDBEdit** | Game database editor and packer | `SaveDependenciesThread` |
| **FXEdit** | Visual effects editor | Exact |
| **StringEdit** | Editor for localized strings | Exact |
| **ArchiveEdit** | Editor for game archives | Exact |
| **winpacker** | Packing application that runs the packer DLLs | Exact |
| **WorldPacker** | Compiles levels: rendering, physics (Havok), navigation, streaming | Exact |
| **ModelPacker** | Compiles models | Exact |
| **MaterialLibraryPacker** | Packs material libraries | Exact |
| **FxPacker** | Packs visual effects | Exact |
| **StringEditPacker** | Packs string databases | Exact |
| **AnimTreePacker** | Builds animation trees from the animation database | Exact |
| **AssertWin32DLL** | Assert and crash dialogs, crash logs, and mail reports | `getHeader` in the mail library |
| **Monolith.SourceControlManager** | Selects the source control module for the editors | Exact |
| **Monolith.NoneEmulation** | Stand-in module for work without a source control server | Exact |

### AssetBuilder, Visual C++ .NET 2003

Sources: [`source2`](source2/). This program was built from an older branch with the headers of SDK 1.06.

| Tool | What it does | Known differences |
| --- | --- | --- |
| **AssetBuilder** | Finds outdated assets and runs the packers for them | Exact |

### June 2007 toolset (TimeGate Studios), Visual C++ .NET 2003

Sources: [`source_2007`](source_2007/)

| Tool | What it does | Known differences |
| --- | --- | --- |
| **AssetView** | Asset browser | Exact |
| **WinLTC**, **LTC** | Compress and expand LTA files, with a window and from the command line | Exact |
| **WaveEdit** | WAV file editor | Exact |
| **WaveConv** | Compresses and decompresses WAV files from the command line | Exact |

### Older command-line tools, Visual C++ 6.0 SP5

Sources: [`source_vc6`](source_vc6/)

| Tool | What it does | Known differences |
| --- | --- | --- |
| **lipcompiler** | Compiles lip-sync files | Exact code; linked with a DLL version of the stream library |
| **NormalMapAdder** | Combines two DDS normal maps | Exact code; the linker placed a few parts in another order |

## How it was verified

**Code.** A comparison starts at the entry point of each program and follows every call, pointer, string, and table through the original and the rebuilt file side by side. It therefore finds wrong call targets and wrong strings, not only different instructions. Imports, exports, and resources are compared as well.

A final whole-program review of all tools is in progress. It still turns up small corrections, for example a wrong menu handler or a missing file in a project, and these are published here as they are verified.

**Output.** The restored programs were run beside the originals:

| Tool | Result |
| --- | --- |
| WorldPacker | 220 of 222 test worlds were byte-identical. One of the other two also changes between runs of the original packer. |
| GDBEdit | The packed F.E.A.R. database and the validation log were byte-identical. Windows, dialogs, value editors, and saved records matched. |
| AnimTreePacker | All 17 animation trees of the F.E.A.R. database were byte-identical. |
| WinLTC, LTC | Same files, output, and exit codes in 10 and 17 test runs. The buttons of the WinLTC window were not tried. |
| NormalMapAdder, lipcompiler | Same files, messages, and exit codes in 63 and 17 test runs. |
| Source control modules | A test program got the same answers, file attributes, and dialog states from both versions. |

**Sources.** Several tools have predecessors in the LithTech Jupiter engine, and the SDK contains some headers and sources. Where the original program matched them, they were the starting point. Everything else was recovered from the programs.

**Names.** File, class, and function names come from assert messages, runtime class records, and related builds where these exist. Many other names, above all local variables and some members, are ours. Comments mark part of them.

## Building

Only the original compilers reproduce the original code. Newer versions of Visual Studio do not accept these sources without changes.

| Solution | Compiler |
| --- | --- |
| [Packers.sln](source_retail_v1_08/engine/tools/Packers.sln): all 1.08 tools and their libraries | Visual C++ .NET 2003 (13.10.3077) |
| [AssetBuilder.sln](source2/engine/tools/AssetBuilder/AssetBuilder.sln) | Visual C++ .NET 2003 |
| [Tools2007.sln](source_2007/Engine/tools/Tools2007.sln) | Visual C++ .NET 2003 |
| [ToolsVC6.dsw](source_vc6/Engine/tools/ToolsVC6.dsw) | Visual C++ 6.0 SP5 |

1. Install the compiler. The 1.08 tools also need `d3dx9.lib` from the DirectX SDK of August 2005, and AssertWin32DLL needs `imagehlp.lib` and `dbghelp.lib` from the Platform SDK. Scintilla, FXEdit, GDBEdit, ModelEdit, and StringEdit are built with the Platform SDK that came with Visual Studio .NET 2003, the one the authors had. The other 1.08 tools were measured with newer Windows headers (WDK 7600): with the older ones a few functions change the order of their instructions, because our `#include` lists are not complete.
2. Open the solution and build the **Release** configuration, the only one there is.
3. Find the results in `built/Release/` of the same source tree.

Our own builds run on Linux under Wine with the same compilers and project files. Those scripts are not part of this repository yet.

## Contributing

Reports about wrong behavior compared with the original tools are especially useful, as are better names with evidence and ideas for the functions that still differ. Please do not submit code from leaked sources or debug symbols.

## Purpose

This is an unofficial, non-commercial project for research, education, and the preservation of game development history. It is not affiliated with or endorsed by Monolith Productions, TimeGate Studios, Havok, or any other rights holder. All trademarks and original works belong to their owners.

## Third-party materials

The repository contains material that we did not write and do not own. The license of this project (see [License](#license)) covers only our own contributions. It does not grant any rights to the third-party parts, and stating our purpose does not replace a permission from their owners. Check the terms of each part before you reuse or redistribute it.

| Component | Origin | Notice |
| --- | --- | --- |
| [`s3tc.lib`](source_retail_v1_08/libs/dtxmgr/s3tc.lib) and the `s3tc.h` headers | S3 texture compression library, Copyright (c) 1997-8 S3 Inc., all rights reserved | **Proprietary binary.** We have no license to redistribute it. It is here only because the original tools were linked with it. |
| [`PJNSMTP.cpp`](source_retail_v1_08/engine/tools/shared/AssertWin32DLL/PJNSMTP.cpp) and [`PJNSMTP.h`](source_retail_v1_08/engine/tools/shared/AssertWin32DLL/PJNSMTP.h) | CPJNSMTPConnection, Copyright (c) 1998 - 2005 PJ Naughter, [naughter.com](http://www.naughter.com) | **This is not an official release.** It is our reconstruction of version 2.47 as used in `AssertWin32DLL.dll`. The author's terms allow source distribution only of versions released by the author. Do not redistribute this copy; get the library from the author's site. |
| [`libs/havok`](source_retail_v1_08/libs/havok/) | Reconstructed Havok code based on [halo2-decompiled](https://github.com/kirklandsig/halo2-decompiled) | GPL-3.0, see [LICENSE-halo2-decompiled](source_retail_v1_08/libs/havok/_notes/LICENSE-halo2-decompiled) and the [provenance notes](source_retail_v1_08/libs/havok/_notes/PROVENANCE.md). The original Havok SDK belongs to its owner. |
| [`libs/scintilla`](source_retail_v1_08/libs/scintilla/) | Scintilla | See its [license](source_retail_v1_08/libs/scintilla/License.txt). |
| F.E.A.R. SDK and LithTech headers, sources, and resources | Monolith Productions and its licensors | Included or reconstructed for study and preservation. |

This list may be incomplete. If you notice a missing attribution, please tell us.

## Rights holders

If you own the rights to anything in this repository and object to its presence or to the way it is credited, please [open an issue](https://github.com/lokea2/fear-sdk-tools-restoration/issues). We will correct the notice or remove the material.

## License

Copyright (C) 2026 lokea2 and contributors.

Our own contributions are licensed under the [GNU General Public License v3.0](LICENSE), the license of the reconstructed Havok code that WorldPacker is built with. Versions of this repository published before this change were offered under the MIT License.

The GPL does not apply to the proprietary and separately licensed parts listed under [Third-party materials](#third-party-materials). Those stay under the terms of their owners.
