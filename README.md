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

## Third-party materials

This working copy includes third-party SDK headers, sources, libraries, and resources. Review their provenance and redistribution terms before publishing the tree. The original project notes flag `PJNSMTP.cpp` and `PJNSMTP.h` for exclusion from publication. `AssertWin32DLL` currently references both files. See the [Havok provenance notes](source_retail_v1_08/libs/havok/_notes/PROVENANCE.md) and the [Scintilla license](source_retail_v1_08/libs/scintilla/License.txt) for component-specific details.
