# img_lib

A small image loading library written in C. It loads BMP, TGA, PNG, JPG and GIF
images from a file, from memory or through callbacks.

Copyright (c) 2006-2012 Blaine Myers / Beem Software.

This is an archive of old code and is not maintained.

The library is almost ANSI C. The exception is that its functions are explicitly
declared `__cdecl`, which may be specific to Microsoft compilers.

## Download

Get the TexView3 viewer from the
[Releases](https://github.com/beemfx/img_lib/releases) page.

## Layout

| Folder | Contents |
| --- | --- |
| [img_lib](img_lib) | The library. Start with `img_lib.h`. |
| [3rdParty](3rdParty) | libjpeg 6b, libpng 1.2.16, libungif and zlib. |
| [Demo](Demo) | TexView3, a texture viewer built on the library. |

**Warning:** the bundled libraries are very old and have known security holes.
Don't use this code to open files you don't trust.

## Building

Open `img_lib.slnx` in Visual Studio 2026 and build for Win32. The projects use
the v145 toolset, and the demo needs MFC.

Output goes to `_BUILD/` inside the repository. Binaries and PDBs are in
`_BUILD/<Configuration>_<Platform>/`, for example `_BUILD/Release_x86/`, and
object files are under `_BUILD/Int/`.

## History

The code was first published on
[SourceForge](https://sourceforge.net/projects/texview3/) in 2012, and its
history from there is kept here. A 2015 fix for very slow image reading was
added from the Beem.Media repository.

## License

The library and demo are MIT licensed. See [LICENSE](LICENSE). The libraries in
`3rdParty` are not covered by it; they have their own licenses.
