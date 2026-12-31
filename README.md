# img_lib

A small image loading library written in C. It loads BMP, TGA, PNG, JPG and GIF
images from a file, from memory or through callbacks.

Copyright (c) 2006-2012 Blaine Myers / Beem Software.

The library uses Microsoft-specific features, such as `__cdecl` and `_wfopen_s`,
so other compilers may need changes to build it.

## Download

Get the TexView3 viewer from the
[Releases](https://github.com/beemfx/img_lib/releases) page.

To open images from Explorer, turn on **File > Add to Explorer Menus** in the
viewer. It applies to your user account only, and choosing it again removes it.

## Layout

| Folder | Contents |
| --- | --- |
| [img_lib](img_lib) | The library. Start with `img_lib.h`. |
| [3rdParty](3rdParty) | zlib, libpng, giflib and libjpeg-turbo, as submodules. |
| [Demo](Demo) | TexView3, a texture viewer built on the library. |

## Building

Clone with the submodules:

    git clone --recursive https://github.com/beemfx/img_lib

Open `img_lib.slnx` in Visual Studio 2026 and build for x64 (the default) or x86. The projects use
the v145 toolset, and the demo needs MFC. The project files are in `VS/`.

Output goes to `_BUILD/` inside the repository. Binaries and PDBs are in
`_BUILD/<Configuration>_<Platform>/`, for example `_BUILD/Release_x64/`, and
object files are under `_BUILD/Int/`.

## Using it in another project

Add the files in `img_lib/` to your project. BMP and TGA work on their own. PNG,
GIF and JPG are built when `png.h`, `gif_lib.h` or `jpeglib.h` can be found on
your include path, and you link those libraries yourself. No compiler defines
are needed. To turn a format off even though its header is there, define
`IMG_HAS_PNG`, `IMG_HAS_GIF` or `IMG_HAS_JPG` as `0`.

The files in `3rdParty/config` hold the settings headers that libpng and
libjpeg-turbo would otherwise generate. Regenerate them after updating either
submodule.

The sources compile as C or C++, so you can add them to a C++ project as they
are. The public functions have C linkage either way. The third-party libraries
are still built as C.

### Memory

The library uses `malloc` and `free` unless you give it something else. Call
`IMG_SetAllocator` before opening any images:

```c
IMG_SetAllocator(my_malloc, my_free); /* Both must be __cdecl. */
```

This covers the images, the library's own working memory, and libpng and zlib.
giflib and libjpeg have no allocator hooks, so their temporary memory still
comes from `malloc` while an image is loading.

## History

The code was first published on
[SourceForge](https://sourceforge.net/projects/texview3/) in 2012, and its
history from there is kept here. A 2015 fix for very slow image reading was
added from the Beem.Media repository.

## License

The library and demo are MIT licensed. See [LICENSE](LICENSE). The libraries in
`3rdParty` are not covered by it; they have their own licenses.
