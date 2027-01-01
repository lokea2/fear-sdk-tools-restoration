# F.E.A.R. SDK Tools Restoration

An unofficial C++ restoration of the 32-bit Windows tools used with the F.E.A.R. SDK. The project rebuilds editors, asset packers, and command-line utilities from four source trees. Verification ranges from successful builds to byte-for-byte comparisons of tool output.

## Source trees

| Tree | Toolchain | Tools |
| --- | --- | --- |
| [`source_retail_v1_08`](source_retail_v1_08/) | Visual C++ .NET 2003 | WorldEdit, ModelEdit, StringEdit, ArchiveEdit, FXEdit, and GDBEdit. Includes winpacker, WorldPacker, ModelPacker, MaterialLibraryPacker, FxPacker, StringEditPacker, AnimTreePacker, AssertWin32DLL, and two Monolith source-control modules. |
| [`source2`](source2/) | Visual C++ .NET 2003 | AssetBuilder, from an older source branch that uses F.E.A.R. SDK 1.06 headers. |
| [`source_2007`](source_2007/) | Visual C++ .NET 2003 | AssetView, WinLTC, LTC, WaveConv, and WaveEdit from the June 2007 TimeGate toolset. |
| [`source_vc6`](source_vc6/) | Visual C++ 6.0 SP5 | lipcompiler and NormalMapAdder, two older command-line tools shipped with the SDK. |

The trees in this working copy already contain the source dependencies and resources used for the verified builds. The [1.08 dependency manifest](../headers.tsv), [AssetBuilder manifest](../source2.tsv), and [2007 tools manifest](../source2007.tsv) record where the shared and SDK files came from.

## Build with Wine

Run these commands from the workspace root with Bash, Python 3, Wine, and the Microsoft toolchains installed.

```bash
./build-release.sh -j 4
./build-release.sh source2 -j 4
./build-release.sh source2007 -j 4
./build-vc6.sh
```

To build a single project from the 1.08 solution, pass its project name, for example `./build-release.sh AnimTreePacker -j 4`.

The wrappers use the local [dependency directory](../../dependencies/) and refer to installed compiler binaries. For a different installation, use `VC71`, `VC2003LIB`, and `WINEPREFIX_VC` for the Visual C++ .NET 2003 builds. The VC6 wrapper accepts `VC6` and creates a temporary Wine prefix by default. Set `FEAR_VC6_WINEPREFIX` to use an existing prefix.

The native project files are [Packers.sln](source_retail_v1_08/engine/tools/Packers.sln), [AssetBuilder.sln](source2/engine/tools/AssetBuilder/AssetBuilder.sln), [Tools2007.sln](source_2007/Engine/tools/Tools2007.sln), and [ToolsVC6.dsw](source_vc6/Engine/tools/ToolsVC6.dsw).

### Build output

Each tree writes to its own `built/Release/` directory. The [1.08 solution](source_retail_v1_08/built/Release/) produced 16 executables and DLLs plus 14 static libraries. The [AssetBuilder](source2/built/Release/), [2007 tools](source_2007/built/Release/), and [VC6](source_vc6/built/Release/) builds produced eight more 32-bit executables.

The [runtime directory](../../dependencies/runtime/) contains x86 MFC, Visual C++ runtime, and DirectX helper DLLs for systems that need them. Use the runtime DLLs from that directory. The DLLs generated in `built/compat/dll/` and `built/d3dx9/dll/` are used to create import libraries during compilation.

Build logs are available for [1.08](../../build-relink.log), [AssetBuilder](../../build-source2.log), the [2007 tools](../../build-source2007.log), and the [VC6 tools](../../build-source-vc6.log).

## Verification

| Tool | Result |
| --- | --- |
| AnimTreePacker | Packed the local `FEAR_anim` database under Wine. All 17 generated animation trees matched the reference files byte for byte. |
| WorldEdit | The rebuilt resource section matched the previous local build byte for byte. |
| LTC | Compressed a sample LTA file and restored the original bytes. The compressed output also matched the previous local build. |
| WaveConv | Processed a PCM WAV file and preserved its bytes. |
| lipcompiler and NormalMapAdder | Compiled a sample lip-sync file and combined a pair of DDS normal maps. Both outputs matched the previous local builds byte for byte. |

The additional graphical tools were checked for successful builds and embedded resources. The previous local AssetBuilder build used Wine's `wrc`. The current build uses Microsoft's `rc.exe`. Relinking with `wrc` reproduced the previous `.rsrc` section byte for byte. Differences in other sections remain unaccounted for.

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
