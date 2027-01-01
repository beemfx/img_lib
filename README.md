# img_lib

A small image loading library written in C. It loads BMP, TGA, PNG, JPG and GIF
images from a file or from memory.

Copyright (c) 2006-2026 Beem Media.

## Download

Get ImgView, the viewer in [Demo](Demo), from the
[latest release](https://github.com/beemfx/img_lib/releases/latest). It needs
64-bit Windows 10 version 1703 or later. For 32-bit Windows,
[ImgView 2.0](https://github.com/beemfx/img_lib/releases/tag/v2.0) was the last
release with an x86 download.

The latest [Microsoft Visual C++ v14 Redistributable](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)
for x64 must be installed.

ImgView replaces TexView3, the viewer in releases up to v1.01. TexView3's source
is kept for reference on the
[TexView3 branch](https://github.com/beemfx/img_lib/tree/TexView3).

To open images from Explorer, turn on **File > Add to Explorer Menus** in the
viewer. It applies to your user account only, and choosing it again removes it.

## Layout

| Folder | Contents |
| --- | --- |
| [img_lib](img_lib) | The library. Start with `img_lib.h`. |
| [3rdParty](3rdParty) | zlib, libpng, giflib and libjpeg-turbo, as submodules. |
| [Demo](Demo) | ImgView, a basic image viewer built on the library. |

## Building

Clone with the submodules:

    git clone --recursive https://github.com/beemfx/img_lib

Open `img_lib.slnx` in Visual Studio 2026 and build for x64 (the default) or x86. The projects use
the v145 toolset. The project files are in `VS/`.

[NASM](https://www.nasm.us) is optional and builds libjpeg-turbo's SIMD code,
which makes JPGs load faster. Install it with `winget install NASM.NASM`, then
rebuild. The build looks for it on the `PATH` and where its installer puts it; set
`NasmDir` to use one somewhere else. Without it the build warns and still works,
so check for that warning before releasing binaries.

Output goes to `_BUILD/` inside the repository. Binaries and PDBs are in
`_BUILD/<Configuration>_<Platform>/`, for example `_BUILD/Release_x64/`, and
object files are under `_BUILD/Int/`.

The files in `3rdParty/config` hold the settings headers that libpng and
libjpeg-turbo would otherwise generate. Regenerate them after updating either
submodule.

## Using it in another project

Copy the `img_lib/` folder. Its [README](img_lib/README.md) explains how to add it
to a project, what PNG, JPG and GIF need, and how to call it.

## History

The code was first published on
[SourceForge](https://sourceforge.net/projects/texview3/) in 2012, and its
history from there is kept here. A 2015 fix for very slow image reading was
added from the Beem.Media repository.

## License

The library and demo are MIT licensed. See [LICENSE](LICENSE). There is a copy in
`img_lib/`, so it goes with the source when you copy that folder. The libraries in
`3rdParty` are not covered by it; they have their own licenses. Their notices are
in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt), which has to go with any
binary you distribute. The build copies it next to the viewer.
