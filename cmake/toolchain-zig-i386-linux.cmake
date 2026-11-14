# Cross-compile for 32-bit x86 Linux with Zig's bundled clang + glibc stubs.
#
#   pip install ziglang       (or put zig on PATH)
#   cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-zig-i386-linux.cmake
#   cmake --build build
#
# ZIG_GLIBC picks the oldest glibc the binaries may run on (default 2.17).

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR i686)

if(NOT ZIG_GLIBC)
  set(ZIG_GLIBC 2.17)
endif()
set(ZIG_TARGET "x86-linux-gnu.${ZIG_GLIBC}")

# zig given (-DZIG_EXE=...), on PATH, or the copy `pip install ziglang` puts beside a Python: the one CMake finds,
# else the python on PATH (CMake's pick may be another install without ziglang)
find_program(ZIG_EXE zig)
if(NOT ZIG_EXE)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  find_program(_zig_path_python NAMES python python3)
  foreach(_py IN ITEMS ${Python3_EXECUTABLE} ${_zig_path_python})
    if(NOT ZIG_EXE AND _py)
      execute_process(
        COMMAND ${_py} -c "import ziglang,os;print(os.path.dirname(ziglang.__file__))"
        OUTPUT_VARIABLE _zigdir OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
      if(_zigdir)
        find_program(ZIG_EXE zig HINTS ${_zigdir} NO_DEFAULT_PATH)
      endif()
    endif()
  endforeach()
endif()
if(NOT ZIG_EXE)
  message(FATAL_ERROR "zig not found: pip install ziglang, or put zig on PATH, or pass -DZIG_EXE=")
endif()
# CMake reads this file again for its compiler checks; hand them what was found here
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ZIG_EXE ZIG_GLIBC)

set(CMAKE_C_COMPILER   ${ZIG_EXE} cc)
set(CMAKE_CXX_COMPILER ${ZIG_EXE} c++)
set(CMAKE_ASM_COMPILER ${ZIG_EXE} cc)
set(CMAKE_AR     ${ZIG_EXE} CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB ${ZIG_EXE} CACHE FILEPATH "" FORCE)
set(CMAKE_C_ARCHIVE_CREATE   "<CMAKE_AR> ar qc <TARGET> <LINK_FLAGS> <OBJECTS>")
set(CMAKE_CXX_ARCHIVE_CREATE "<CMAKE_AR> ar qc <TARGET> <LINK_FLAGS> <OBJECTS>")
set(CMAKE_C_ARCHIVE_FINISH   "<CMAKE_RANLIB> ranlib <TARGET>")
set(CMAKE_CXX_ARCHIVE_FINISH "<CMAKE_RANLIB> ranlib <TARGET>")

# Zig turns on UBSan traps in unoptimised builds; reconstructed code trips them.
# Newer clang makes pointer type mismatches errors; id's code has some (qboolean flipped passed as int *).
set(CMAKE_C_FLAGS_INIT   "-target ${ZIG_TARGET} -fno-sanitize=all -Wno-error=incompatible-pointer-types")
set(CMAKE_CXX_FLAGS_INIT "-target ${ZIG_TARGET} -fno-sanitize=all")
set(CMAKE_ASM_FLAGS_INIT "-target ${ZIG_TARGET}")
set(CMAKE_EXE_LINKER_FLAGS_INIT    "-target ${ZIG_TARGET}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-target ${ZIG_TARGET}")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
