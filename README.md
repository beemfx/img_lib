# img_lib

A small image loading library written in C. It loads BMP, TGA, PNG, JPG and GIF
images from a file or from memory.

Copyright (c) 2006-2012 Blaine Myers / Beem Software.

## Download

Get the viewer from the
[Releases](https://github.com/beemfx/img_lib/releases) page. The current release has
TexView3, the older viewer, whose source is on the
[TexView3](https://github.com/beemfx/img_lib/tree/TexView3) branch.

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
