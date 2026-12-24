# Parts of Azahar for RecompArch

This is a **changed copy** of parts of [Azahar](https://github.com/azahar-emu/azahar), commit
`47578f8e8a46557774abd4d3b50d8b60d27ba694` (December 21, 2026), made for
[RecompArch](https://github.com/Flankrat/RecompArch). It is a library without a window or menus. It isn't Azahar, isn't made or
supported by its authors, and problems with it are RecompArch's: please don't report them to Azahar.

Thanks to the authors of Azahar, Citra, and of Dolphin and yuzu, whose work parts of it are. Each file names them.

## What is left out
- Encryption isn't part of this copy. Programs must already be readable.
- Files and tables taken from a console: tables of its sound software, fonts and shared archives. The program that uses this library may
  supply some of them; without them plain replacements are used, or the function says "not supported". Single numbers are still in: see
  "Numbers known from consoles".
- Installing titles, downloading, web access, encrypted connections, Download Play, figures.
- The window, the OpenGL renderer, the compilers for processor code at run time, the plugin loader, remote control.

## What is switched off
- The network. A program sees a console without a connection, and nothing here opens a socket for it. The program that uses this library
  can allow it (`src/core/recomparch/network_access.h`).

## What is added
- A program's saves are written beside the old ones and take their place when they are whole, so that none is lost when the program that
  uses this library ends at a bad moment. It switches that on (`src/core/recomparch/saving.h`).

## What is still in, but can't be used
- "Artic": a client that reads a program from a real console over the network. Nothing here starts it.

## Numbers known from consoles
An emulator has to answer as the console does, so some single numbers were read or measured there by the authors of Azahar and Citra or by the
people behind 3dbrew. They are facts, publicly documented, and unchanged from Azahar:

| Where (`src/core/hle/service/` unless said) | What | Public source |
|---|---|---|
| `cfg/cfg_defaults.cpp`, stereo display settings | eight sizes and distances of the 3D picture, the same in every console | 3dbrew, "Config Savegame", block 0x00050005 |
| `nwm/uds_beacon.cpp`, `nwm/uds_connection.cpp` | one 16-bit value (what a wireless network can do) and three bytes of a marker, seen in the radio traffic of a console | Azahar, the same files |
| `hid/hid.cpp` | the scales of the motion sensor (512 and 14.375) and its approximate calibration (6700) | Azahar, the same file |
| `hid/hid.h`, `nwm/nwm_uds.cpp` | how often buttons and sensors are read, how long a search for networks takes | Azahar, the same files |
| `cfg/cfg.cpp` | a value that is the same in every console | 3dbrew, as the file says |
| `src/core/hle/kernel/svc.cpp`, `server_session.cpp` | how long system calls take, on average | Azahar, the same files |
| `src/core/file_sys/` (delays) | how long the memory card and game files take to answer | Azahar, the same files |
| `src/video_core/gpu.h`, `gpu.cpp`; `src/audio_core/hle/hle.cpp`, `lle/lle.cpp` | how long a picture, a copy or a block of sound takes | Azahar, the same files |

Changed files say so at the top ("Changed for RecompArch"). Files by RecompArch: `CMakeLists.txt`, `src/CMakeLists.txt`,
`externals/CMakeLists.txt`, `src/core/recomparch/`, and those whose first line names the RecompArch contributors.

## Building
CMake 3.25, clang (clang-cl on Windows) or GCC, C++20: `git submodule update --init`, then
`cmake -S . -B build -G Ninja && cmake --build build`. `-DAZAHAR_VULKAN=OFF` needs fewer submodules.

## Licence
GPL-3.0-or-later as a whole (`LICENSE.txt`). Files that Azahar has under GPL-2.0-or-later stay under it
(`misc/licenses/gplv2.txt`). Libraries: `externals/EXTERNALS.md`.

Not affiliated with or endorsed by Nintendo.
