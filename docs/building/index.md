# Building

openpack uses CMake and builds on Linux and Windows. Run all commands from the project root.

## Cloning the repo
 
```sh
git clone https://github.com/trifofotri/openpack.git
git submodule update --init --recursive
```

## Building on Linux

You need CMake 3.25 or newer and a C++17 compiler.

### Install dependencies

Here's how i install them on arch linux, if you're using another distro idk figure it out

```sh
sudo pacman -S --needed base-devel cmake sdl2-compat libinput systemd-libs gtk3
```

### Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The executable is at `build/openpack`.

## Building on Windows

You need:

- Visual Studio 2022 with the **Desktop development with C++** workload
- CMake 3.25 or newer
- Git

### Install SDL2

Install SDL2 with [vcpkg](https://github.com/microsoft/vcpkg):

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
C:\vcpkg\vcpkg install sdl2:x64-windows
```

### Build

```powershell
cmake -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release --parallel
```

The executable is at `build\Release\openpack.exe`.