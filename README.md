# Parts of Azahar for RecompArch

This is a **changed copy** of parts of [Azahar](https://github.com/azahar-emu/azahar), commit
`47578f8e8a46557774abd4d3b50d8b60d27ba694` (December 21, 2026), made for
[RecompArch](https://github.com/Flankrat/RecompArch). It is a library without a window or menus. It isn't Azahar, isn't made or
supported by its authors, and problems with it are RecompArch's: please don't report them to Azahar.

Thanks to the authors of Azahar, Citra, and of Dolphin and yuzu, whose work parts of it are. Each file names them.

## What is left out
- Encryption isn't part of this copy. Programs must already be readable.
- Everything taken from a console: tables of its sound software, calibration values, fonts and shared archives. The program that uses
  this library may supply some of them; without them plain replacements are used, or the function says "not supported".
- Installing titles, downloading, web access, encrypted connections, Download Play, figures.
- The window, the OpenGL renderer, the compilers for processor code at run time, the plugin loader, remote control.

Changed files say so at the top ("Changed for RecompArch"). Files by RecompArch: `CMakeLists.txt`, `src/CMakeLists.txt`,
`externals/CMakeLists.txt`, `src/core/recomparch/`, and those whose first line names the RecompArch contributors.

## Building
CMake 3.25, clang (clang-cl on Windows) or GCC, C++20: `git submodule update --init`, then
`cmake -S . -B build -G Ninja && cmake --build build`. `-DAZAHAR_VULKAN=OFF` needs fewer submodules.

## Licence
GPL-3.0-or-later as a whole (`LICENSE.txt`). Files that Azahar has under GPL-2.0-or-later stay under it
(`misc/licenses/gplv2.txt`). Libraries: `externals/EXTERNALS.md`.

Not affiliated with or endorsed by Nintendo.
