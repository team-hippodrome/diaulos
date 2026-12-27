# Building Diaulos

All platforms need Git, CMake 3.20 or newer, Ninja, Python 3 and Clang (with lld on Linux). GCC and MSVC are not supported.

## Linux

```sh
git submodule update --init --recursive
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build
./build/diaulos
```

Needs Clang, CMake, Ninja, Python 3 and libultraship's dependencies (SDL3, GLEW, libzip, nlohmann-json,
tinyxml2, spdlog, fmt, zlib, bzip2) as development packages from your distro or vcpkg.

Use Clang on every platform (AppleClang on macOS, llvm-mingw on Windows), as Plethron and Stadion do. GCC and the
MSVC compiler are not supported: Ubuntu's GCC turns on `_FORTIFY_SOURCE` and reads the decomp's scalar-declared
globals as one-element objects, so a GCC build can abort or crash where the Clang build runs. A plain `cmake` picks
GCC on most Linux distributions, hence the `-DCMAKE_C_COMPILER=clang` above.

## Windows (llvm-mingw + vcpkg)

The Windows build uses [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (clang, lld and libc++ targeting
UCRT), not MSVC and not a GCC MinGW. You need:

- llvm-mingw (UCRT, x86_64), unpacked anywhere, for example `C:\tools\llvm-mingw-<date>-ucrt-x86_64`
- vcpkg, with `VCPKG_ROOT` pointing at it
- CMake and Ninja on `PATH`

Then, from a PowerShell prompt in the diaulos checkout (paths with spaces are fine):

```powershell
git submodule update --init --recursive
powershell -ExecutionPolicy Bypass -File tools\windows\build-diaulos-windows.ps1 -LlvmMingw "C:\tools\llvm-mingw-<date>-ucrt-x86_64"
.\build-win-llvm\diaulos.exe
```

`-LlvmMingw` can be left out if `LLVM_MINGW` is set or llvm-mingw is at the script's default path. The script is
safe to rerun: vcpkg skips installed packages and CMake reuses `build-win-llvm`. The result is a self-contained
`diaulos.exe` that needs only system DLLs.

### Vulkan

The Vulkan renderer (the launcher's Renderer button) needs glslang at build time and an SDL3 built with Vulkan
support. The script installs `sdl3[vulkan]`: vcpkg's plain `sdl3` leaves Vulkan out, and that build then reports
Vulkan as unavailable on every computer. Builds made before this change pick it up when the script is rerun (vcpkg
rebuilds SDL3 with the feature). Nothing links against a Vulkan loader: `vulkan-1.dll` comes with the graphics driver.

### Why the script uses its own dependency folder and triplet overlay

vcpkg's community `x64-mingw-static` triplet builds packages with the first `x86_64-w64-mingw32-gcc` it finds on
`PATH` (Strawberry Perl, MSYS2, Git for Windows, w64devkit...). spdlog and fmt then come out built against GCC's
libstdc++, while Diaulos is built against llvm-mingw's libc++, and the link fails with undefined
`std::__cxx11::basic_string`, `std::_Rb_tree_increment` or spdlog symbols.

`cmake/vcpkg-triplets/` overlays that triplet so every package is built by llvm-mingw's clang
(`cmake/vcpkg-triplets/mingw-clang.cmake`), and the script installs into a fresh `vcpkg_installed_llvm` folder so
packages built earlier by GCC are never reused. `cmake/toolchain-mingw-clang.cmake` is the chainload toolchain
for the game itself.

If you see that link error, delete `vcpkg_installed_llvm` and `build-win-llvm` and rerun the script with
llvm-mingw's `bin` first on `PATH` (the script does this itself).

### Notes

- `u8path is deprecated` warnings in launcher.cpp are harmless (a C++20 deprecation).
- UCRT has no `aligned_alloc`; Windows code paths use `_aligned_malloc` (see `game/src/libaudio/load.c`).
- The game's `game/include/math.h` would shadow the C library's `<math.h>` for the C++ port sources, so
  `port_os` gets `game/include` through `-iquote` only.
