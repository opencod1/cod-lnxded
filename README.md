# Cod-lnxded

An open-source **Call of Duty (2003) 1.1 Linux dedicated server**: an open
replacement for the retail `cod_lnxded` and `game.mp.i386.so`.

## Building

Everything is 32-bit x86. Pointers are 4 bytes throughout the engine, the game
module ABI and the script VM.

### On Linux

```sh
# Debian/Ubuntu
sudo apt install build-essential cmake gcc-multilib g++-multilib
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### Cross-compiling (Windows, macOS or Linux) with Zig

```sh
pip install ziglang
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-zig-i386-linux.cmake
cmake --build build
```

On Windows, the CMake and Ninja bundled with Visual Studio work. The binaries
target glibc 2.17 by default; pass `-DZIG_GLIBC=2.xx` to change that.

Output:

| File | Install to |
| --- | --- |
| `build/cod_lnxded` | the game folder (next to `main/`) |
| `build/main/game.mp.i386.so` | `main/` |

## Byte-identical to retail

Compiled with retail's own compiler (GCC 2.95.2) and linked the way retail was,
both binaries are byte-for-byte identical to the retail 1.1 files:

| File | Size |
| --- | --- |
| `cod_lnxded` | 724,648 bytes |
| `game.mp.i386.so` | 581,180 bytes |

```sh
python tools/gcc295/link_lnxded.py   # cod_lnxded
python tools/gcc295/link.py          # game.mp.i386.so
```

Each links its binary into `build-gcc295/` and compares it section by section
with retail's. They need the GCC 2.95.2 cross compiler and glibc 2.1 headers
under `toolchain/` (`tools/gcc295/build.py`, `tools/gcc295/glibc_headers.py`),
and the retail files in `../CoD1symbols/1.1/Linux` or `$COD1_RETAIL_DIR`.

## Running

```sh
./cod_lnxded +set dedicated 2 +set net_port 28960 +exec server.cfg +map_rotate
```

As with retail, the game module is loaded from `fs_homepath/<fs_game>`
(`~/.callofduty/main`) first, then from `fs_basepath/<fs_game>`.

## Layout

| Path | What |
| --- | --- |
| `src/qcommon`, `server_mp`, `universal`, `script`, `xanim`, `zlib`, `null` | engine, shared with vanilla |
| `src/game_mp` | game module, shared with vanilla |
| `src/unix` | Linux platform layer (replaces vanilla's `win32/`) |
| `src/qcommon/q_platform.h` | maps MSVC keywords and CRT names onto GCC/POSIX |

## License

`src/unix/` derives from id Software's Quake III / RTCW unix code (GPLv3). See
the headers of those files.
