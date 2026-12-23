# Copyright 2026 RecompArch contributors
# Licensed under GPLv3 or any later version
# Refer to the LICENSE.txt file included.
#
# Builds the parts of Azahar that RecompArch uses as one static library, recomparch_azahar: the console's
# system, sound and graphics, without a window, menus or a program of its own. Written for RecompArch; Azahar's
# own build files aren't used.
#
#   AZAHAR_VULKAN     the Vulkan renderer (needs the submodules glslang, spirv-*, sirit, vma, vulkan-headers)
#   AZAHAR_SOFTWARE   the software renderer
cmake_minimum_required(VERSION 3.25)
project(recomparch_azahar LANGUAGES C CXX)

option(AZAHAR_VULKAN "Build the Vulkan renderer" ON)
option(AZAHAR_SOFTWARE "Build the software renderer" ON)
option(AZAHAR_GDBSTUB "Let a debugger connect to the program that runs" OFF)

if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "The interpreter needs clang (clang-cl on Windows) or GCC")
endif()
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)

if (CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    set(AZAHAR_X64 ON)
elseif (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|ARM64|arm64")
    set(AZAHAR_ARM64 ON)
endif()

add_subdirectory(externals)

# ---- files made at build time
set(GIT_REV "" )
set(GIT_BRANCH "")
set(GIT_DESC "")
set(REPO_NAME "RecompArch 3DS")
set(BUILD_DATE "")
set(BUILD_VERSION "0")
set(BUILD_FULLNAME "RecompArch")
set(BUILD_VARIANT "")
file(GLOB_RECURSE shader_sources CONFIGURE_DEPENDS src/video_core/shader/* src/video_core/pica/regs_* src/video_core/renderer_vulkan/vk_shader* src/video_core/renderer_vulkan/vk_pipeline_cache*)
foreach (f IN LISTS shader_sources)
    file(SHA256 ${f} hash)
    string(APPEND shader_hashes ${hash})
endforeach()
string(MD5 SHADER_CACHE_VERSION "${shader_hashes}")
set(made ${CMAKE_CURRENT_BINARY_DIR}/made)
configure_file(src/common/scm_rev.cpp.in ${made}/common/scm_rev.cpp @ONLY)

add_subdirectory(src ${made}) # writes common/setting_keys.h

set(shader_folder src/video_core/host_shaders)
file(GLOB_RECURSE shaders RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/${shader_folder} CONFIGURE_DEPENDS
    ${shader_folder}/*.frag ${shader_folder}/*.vert ${shader_folder}/*.comp)
foreach (f IN LISTS shaders)
    string(REPLACE "." "_" name ${f})
    set(header ${made}/video_core/host_shaders/${name}.h)
    add_custom_command(OUTPUT ${header}
        COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/${shader_folder}/StringShaderHeader.cmake
                ${PROJECT_SOURCE_DIR}/${shader_folder}/${f} ${header} ${PROJECT_SOURCE_DIR}/${shader_folder}/source_shader.h.in
        DEPENDS ${shader_folder}/${f} ${shader_folder}/source_shader.h.in ${shader_folder}/StringShaderHeader.cmake)
    list(APPEND shader_headers ${header})
endforeach()

# ---- the library
# the interpreter calculates with the program's rounding: the compiler may not work numbers out by itself
if (MSVC)
    set(exact_floats "/clang:-frounding-math;/clang:-ffp-contract=off")
else()
    set(exact_floats "-frounding-math;-ffp-contract=off")
endif()
set_source_files_properties(src/core/arm/fastinterp/fastinterp.cpp src/core/recomparch/vfp.cpp PROPERTIES COMPILE_OPTIONS "${exact_floats}")
file(GLOB_RECURSE sources CONFIGURE_DEPENDS src/common/*.cpp src/core/*.cpp src/audio_core/*.cpp src/network/*.cpp src/video_core/*.cpp)
list(FILTER sources EXCLUDE REGEX "/src/common/(x64|aarch64)/")
if (AZAHAR_X64)
    list(APPEND sources src/common/x64/cpu_detect.cpp)
else()
    list(FILTER sources EXCLUDE REGEX "_x64_compiler")
endif()
if (AZAHAR_ARM64)
    list(APPEND sources src/common/aarch64/cpu_detect.cpp)
else()
    list(FILTER sources EXCLUDE REGEX "_a64_compiler")
endif()
if (NOT AZAHAR_VULKAN)
    list(FILTER sources EXCLUDE REGEX "/renderer_vulkan/|/spv_fs_shader_gen")
endif()
if (NOT AZAHAR_SOFTWARE)
    list(FILTER sources EXCLUDE REGEX "/renderer_software/")
endif()
list(FILTER sources EXCLUDE REGEX "/surface_debug[.]cpp$") # (a viewer for looking at textures)
if (NOT AZAHAR_GDBSTUB)
    list(FILTER sources EXCLUDE REGEX "/gdbstub/")
endif()

add_library(recomparch_azahar STATIC ${sources} ${made}/common/scm_rev.cpp ${shader_headers})
target_include_directories(recomparch_azahar PUBLIC src ${made})
target_compile_definitions(recomparch_azahar PUBLIC
    BOOST_ASIO_DISABLE_CONCEPTS BOOST_NO_CXX98_FUNCTION_BASE HAVE_FASTINTERP
    $<$<BOOL:${AZAHAR_SOFTWARE}>:ENABLE_SOFTWARE_RENDERER>
    $<$<BOOL:${AZAHAR_VULKAN}>:ENABLE_VULKAN>
    $<$<BOOL:${AZAHAR_GDBSTUB}>:ENABLE_GDBSTUB>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
if (WIN32)
    target_compile_definitions(recomparch_azahar PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(recomparch_azahar PUBLIC ws2_32 iphlpapi winmm)
else()
    target_compile_definitions(recomparch_azahar PUBLIC _FILE_OFFSET_BITS=64)
endif()
if (AZAHAR_X64)
    target_compile_options(recomparch_azahar PRIVATE -msse4.1 -msse4.2)
    set_source_files_properties(src/core/memory.cpp PROPERTIES COMPILE_OPTIONS -mcx16) # 16-byte atomic loads and stores
    target_compile_definitions(recomparch_azahar PRIVATE CITRA_HAS_SSE42)
endif()
find_package(Threads REQUIRED)
target_link_libraries(recomparch_azahar
    PUBLIC boost fmt::fmt microprofile dds-ktx xxhash Threads::Threads ${CMAKE_DL_LIBS}
    PRIVATE enet faad2 json-headers lodepng microtar nihstro-headers robin-map SoundTouch teakra zstd_used)
if (AZAHAR_X64)
    target_link_libraries(recomparch_azahar PRIVATE xbyak)
elseif (AZAHAR_ARM64)
    target_link_libraries(recomparch_azahar PRIVATE oaknut)
endif()
if (AZAHAR_VULKAN)
    target_link_libraries(recomparch_azahar PUBLIC vulkan-headers vma PRIVATE sirit SPIRV glslang)
endif()
