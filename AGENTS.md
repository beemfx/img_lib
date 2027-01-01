# Instructions for coding agents

## Git

- Do not commit or push unless asked. Several changes often go into one commit, so
  leave finished work in the working tree and say what is waiting.
- Start commit messages with `[img_lib] ` and keep the summary to one sentence.
- Never submit or push anywhere else, including the SourceForge mirror of the old
  project, unless asked.

## Layout

- `img_lib/` holds only the library's source. Other projects copy this folder as it
  is, so keep project files and other tooling out of it.
- `img_lib/LICENSE` is a copy of the root `LICENSE`. Keep the two identical.
- `Demo/` is ImgView, a plain Win32 viewer. Create menus, dialogs and the like in
  code; the resource script holds only the icon. TexView3, the MFC viewer it
  replaced, is kept on the `TexView3` branch.
- `VS/` holds the Visual Studio projects and the shared `img_lib.props`. The
  solution, `img_lib.slnx`, is at the root.
- `3rdParty/` holds submodules. Do not edit files inside them. Generated settings
  headers live in `3rdParty/config/` and need regenerating after a submodule update.

## Code

- The library must compile as both C and C++, and not only with Microsoft's
  compiler. Guard Microsoft-only calls with `_MSC_VER`.
- Detect optional libraries with `__has_include` (see `img_config.h`). Do not make
  users set compiler defines.
- Allocate memory through the library's allocator so `IMG_SetAllocator` keeps
  working.
- Do not change the meaning of existing public names or `IMGFMT_` values without
  saying so: other projects depend on them.

## Releases

- Versions are `2.YYYY.MM`, with `.1` and so on added for later releases in the
  same month. The tag is the version with a `v` in front. The About box in
  `Demo/ImgView.cpp` shows the version.
- Release only an x64 build made with NASM. The About box must say
  `JPEG decoding: SIMD`.
- The zip is `ImgView-<version>-x64.zip`, holding `ImgView.exe`, `README.txt`,
  `LICENSE.txt` and `THIRD_PARTY_NOTICES.txt`.

## Source files in `img_lib/`

- Start every `.c` and `.h` file with `// (c) Beem Media. All rights reserved.`
- Do not add a header comment that gives the file name and describes the file.
  Put explanations in or beside the code they describe.
- Order includes as follows, each group alphabetical: `img_private.h`, then any
  header specific to that `.c` file, then this repository's headers (`"..."`),
  then external headers (`<...>`).
- Where a header has to come first to compile, keep it first and say why in a
  comment, as `img_jpg.c` does with `<stdio.h>`.

## Building and checking

- Build `img_lib.slnx` with Visual Studio 2026 (v145) for x64 and x86, Debug and
  Release. Output goes to `_BUILD/`.
- Code in `img_lib/` and `Demo/` should add no compiler warnings.
- There are no automated tests. After changing a loader, open images of the affected
  formats in the viewer, including a damaged one.
