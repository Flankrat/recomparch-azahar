# Libraries

Each is a submodule at the commit Azahar 47578f8e uses (robin-map: at a release of its own, see its row), unchanged, from the address
given. Two small ones are in this repository.

| Library | Licence | Used for | From |
|---|---|---|---|
| boost | BSL-1.0 | containers, saving a state, sockets | https://github.com/azahar-emu/ext-boost at 6a85c3100499; Azahar's selection of Boost |
| dds-ktx | BSD-2-Clause | reading replacement textures | https://github.com/septag/dds-ktx at c3ca8febc245 |
| enet | MIT | multiplayer | https://github.com/lsalzman/enet at 2662c0de09e3 |
| faad2 | GPL-2.0-or-later | AAC sound | https://github.com/knik0/faad2 at 216f00e8ddba; only plain AAC is built. Its notice, wherever a program shows such notices: "Code from FAAD2 is copyright (c) Nero AG, www.nero.com" |
| fmt | MIT | text | https://github.com/fmtlib/fmt at e424e3f2e607 |
| glslang | BSD-3-Clause, MIT, Apache-2.0, GPL-3.0 with the Bison exception (one generated file) | shaders | https://github.com/KhronosGroup/glslang at fc9889c88956; Vulkan only |
| lodepng | Zlib | pictures | https://github.com/lvandeve/lodepng at 0b1d9ccfc209 |
| microtar | MIT | archives | https://github.com/azahar-emu/microtar at 5c8004c333ee |
| nihstro | BSD-3-Clause | the graphics chip's shader instructions | https://github.com/neobrain/nihstro at f4d8659decbf |
| oaknut | MIT | shader compiler on ARM64 | https://github.com/merryhime/oaknut at 6b1d57ea7ed4 |
| robin-map | MIT | tables | https://github.com/Tessil/robin-map at 188c45569cc2 (v1.3.0), not the commit Azahar uses: there it comes with Dynarmic (a4660158) at 054ec5ad, and Dynarmic isn't here |
| sirit | BSD-3-Clause | shaders | https://github.com/azahar-emu/sirit at 37d49d2aa4c0; Vulkan only |
| soundtouch | LGPL-2.1-or-later | stretching sound | https://github.com/azahar-emu/soundtouch at 9ef8458d8561 |
| spirv-headers | MIT | shaders | https://github.com/KhronosGroup/SPIRV-Headers at aa6cef192b8e; Vulkan only |
| spirv-tools | Apache-2.0 | shaders | https://github.com/KhronosGroup/SPIRV-Tools at a62abcb40200; Vulkan only |
| teakra | MIT | the sound processor, when a program brings its own code for it | https://github.com/azahar-emu/teakra at 91e69b880fd7 |
| vma | MIT | graphics memory | https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator at c788c52156f3; Vulkan only |
| vulkan-headers | Apache-2.0 or MIT | Vulkan | https://github.com/KhronosGroup/Vulkan-Headers at 409c16be502e; Vulkan only |
| xbyak | BSD-3-Clause | shader compiler on x86-64 | https://github.com/herumi/xbyak at 0d67fd153001 |
| xxHash | BSD-2-Clause | checksums | https://github.com/Cyan4973/xxHash at e626a72bc232; only the library file is built |
| zstd | BSD-3-Clause (offered as an alternative to GPL-2.0) | compression | https://github.com/facebook/zstd at f8745da6ff1a |
| json (json.hpp) 3.11.2 | MIT, Copyright (c) 2013-2022 Niels Lohmann; full text: `misc/licenses/mit-json.txt` | settings of texture packs | in Azahar's repository; https://github.com/nlohmann/json |
| microprofile | public domain (Unlicense) | time measurements, switched off | in Azahar's repository |

Not here although Azahar uses them: cryptopp, libressl, cpp-jwt and httplib (encryption and web access are left out), Dynarmic
(compiles code while a program runs), glad and SDL2, Qt, OpenAL, cubeb (window, sound output and OpenGL belong to the program).

## Code of others inside src
Each file keeps its notice. bloc97 (Anime4K, MIT) and BreadFish64 (MIT): texture filters; CityHash (MIT): `common/cityhash.*`; Boost
(BSL-1.0, `misc/licenses/bsl-1.0.txt`): parts of `common/serialization` and `common/static_lru_cache.h`; Pixellizer (MIT): a picture
filter; PPSSPP, Dolphin and yuzu (GPL-2.0-or-later): named in the files that come from them. `common/expected.h` (yuzu) is based on
TartanLlama's expected (CC0, https://github.com/TartanLlama/expected). The first region of each country in `service/cfg/cfg.cpp` is
based on the lists of PKHeX (GPL-3.0, https://github.com/kwsch/PKHeX).
