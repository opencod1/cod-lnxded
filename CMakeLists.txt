# =============================================================================
# opencod-lnxded -- open-source Call of Duty (1.1) Linux dedicated server.
#
#   Native Linux (needs a 32-bit toolchain, e.g. Debian/Ubuntu gcc-multilib g++-multilib):
#     cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#     cmake --build build -j
#
#   Cross-compile from Windows/macOS/Linux with Zig (pip install ziglang):
#     cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-zig-i386-linux.cmake
#     cmake --build build
#
#   Output:
#     build/cod_lnxded             the dedicated server
#     build/main/game.mp.i386.so   the game module
#
# Everything is 32-bit x86 (ILP32): structure layouts, the game-module syscall
# ABI and the script VM all assume 4-byte pointers.
# =============================================================================
cmake_minimum_required(VERSION 3.16)

# -m32 must be in effect when the compiler is probed.  A cross toolchain file
# (Zig's targets i386 already) brings its own flags.
if(NOT CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_C_FLAGS_INIT   "-m32")
  set(CMAKE_CXX_FLAGS_INIT "-m32")
  set(CMAKE_EXE_LINKER_FLAGS_INIT    "-m32")
  set(CMAKE_SHARED_LINKER_FLAGS_INIT "-m32")
endif()

project(opencod_lnxded LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR
    "opencod-lnxded must be built for 32-bit x86 (sizeof(void*) == 4), got ${CMAKE_SIZEOF_VOID_P}.\n"
    "Install a multilib toolchain (e.g. gcc-multilib g++-multilib) or use the Zig toolchain file.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(LNXDED_WARNINGS "Compile with warnings (the reconstructed sources produce many)" OFF)

set(SRC ${CMAKE_SOURCE_DIR}/src)

# -----------------------------------------------------------------------------
# Compiler settings shared by both targets.
#
#   -fno-strict-aliasing  the reconstructed code type-puns freely, as MSVC allows
#   -fwrapv               signed overflow wraps, as on x86 under MSVC
#   -fcommon              tentative definitions merge (GCC >= 10 defaults off)
#   -fgnu89-inline        `__inline` functions are also emitted out of line, as
#                         MSVC does; C99 inline semantics would leave callers
#                         in other units unresolved
#   -ffp-contract=off     no fused multiply-add: keep float results stable
# -----------------------------------------------------------------------------
set(LNXDED_C_FLAGS   -std=gnu99 -fgnu89-inline)
set(LNXDED_CXX_FLAGS -std=gnu++14)
set(LNXDED_COMMON_FLAGS -fno-strict-aliasing -fwrapv -fcommon -ffp-contract=off)

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  # GCC is stricter than MSVC about some of the C++ the reconstruction contains
  list(APPEND LNXDED_CXX_FLAGS -fpermissive)
endif()

if(LNXDED_WARNINGS)
  list(APPEND LNXDED_COMMON_FLAGS -Wall)
else()
  list(APPEND LNXDED_COMMON_FLAGS -w)
endif()

function(lnxded_target_flags tgt)
  target_include_directories(${tgt} PRIVATE ${SRC}/qcommon)
  # retail's linker kept unreferenced code (e.g. the whole botlib precompiler);
  # some toolchains (zig) garbage-collect sections by default
  target_link_options(${tgt} PRIVATE -Wl,--no-gc-sections)
  target_compile_options(${tgt} PRIVATE
    ${LNXDED_COMMON_FLAGS}
    $<$<COMPILE_LANGUAGE:C>:${LNXDED_C_FLAGS}>
    $<$<COMPILE_LANGUAGE:CXX>:${LNXDED_CXX_FLAGS}>)
endfunction()

# Most of the tree's .cpp files are C (vanilla builds every unit /TC except
# these, which hold real C++: classes, templates, try/catch, extern "C").
set(LNXDED_REAL_CXX
  universal/memorytree.cpp
  script/scr_vm.cpp
  stringed/stringed_hooks.cpp
  stringed/stringed_ingame.cpp
  stringed/stringed_interface.cpp
  stringed/stringed_unassigned.cpp
)

function(lnxded_cpp_as_c files)
  foreach(f ${files})
    file(RELATIVE_PATH rel ${SRC} ${f})
    if(f MATCHES "\\.cpp$" AND NOT rel IN_LIST LNXDED_REAL_CXX)
      # the driver picks the language from the extension unless told
      set_source_files_properties(${f} PROPERTIES LANGUAGE C COMPILE_OPTIONS "-xc")
    endif()
  endforeach()
endfunction()

# =============================================================================
# cod_lnxded -- the dedicated server
# =============================================================================
file(GLOB SERVER_SOURCES CONFIGURE_DEPENDS
  ${SRC}/qcommon/*.c
  ${SRC}/server_mp/*.c
  ${SRC}/universal/*.c   ${SRC}/universal/*.cpp
  ${SRC}/script/*.c      ${SRC}/script/*.cpp
  ${SRC}/xanim/*.cpp
  ${SRC}/stringed/*.c    ${SRC}/stringed/*.cpp
  ${SRC}/zlib/*.c
  ${SRC}/null/*.c
  ${SRC}/unix/*.c
  # retail cod_lnxded links botlib's log, memory, libvar, precompiler and script
  # units (0x08072BF8-0x0807A2B3) although nothing in the server calls them
  ${SRC}/botlib/*.c
)
# retail cod_lnxded has no statmon (com_statmon is only ever Cvar_Set)
list(FILTER SERVER_SOURCES EXCLUDE REGEX "/qcommon/statmonitor\.c$")
lnxded_cpp_as_c("${SERVER_SOURCES}")

add_executable(cod_lnxded ${SERVER_SOURCES})
lnxded_target_flags(cod_lnxded)
target_compile_definitions(cod_lnxded PRIVATE DEDICATED)
target_link_libraries(cod_lnxded PRIVATE dl m)
set_target_properties(cod_lnxded PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# =============================================================================
# game.mp.i386.so -- the game module, loaded with dlopen() from fs_game/main
#
# Every global is exported, as in retail (its .dynsym names all 1157 functions);
# the engine itself only looks up dllEntry and vmMain.  Retail was linked
# without -fPIC (it carries .rel.text); this build keeps CMake's default PIC so
# the module also loads where text relocations are refused.
# =============================================================================
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${SRC}/game_mp/*.c)
list(APPEND GAME_SOURCES
  # the universal/ units statically linked into the module (vanilla premake5.lua)
  ${SRC}/universal/com_math.c
  ${SRC}/universal/q_shared.c
  ${SRC}/universal/q_parse.c
  ${SRC}/unix/unix_crt.c
)

add_library(game_mp SHARED ${GAME_SOURCES})
lnxded_target_flags(game_mp)
target_compile_definitions(game_mp PRIVATE GAMEDLL)
target_link_libraries(game_mp PRIVATE m)
target_link_options(game_mp PRIVATE -Wl,--no-undefined)
set_target_properties(game_mp PROPERTIES
  PREFIX ""
  OUTPUT_NAME "game.mp.i386"
  SUFFIX ".so"
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/main)
