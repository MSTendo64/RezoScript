# Building RezoScript for Windows

RezoScript is now cross-platform and can be built for Windows 64-bit.

## Prerequisites

- **MinGW-w64** or **MSVC** compiler
- **CMake** (recommended) or **Make** (with MinGW)
- Windows 10/11 (64-bit)

## Building with CMake (Recommended)

**Important**: Always use a separate build directory to avoid generator conflicts.

```bash
mkdir build
cd build
cmake .. -G "MinGW Makefiles"  # or "Visual Studio 17 2022" for MSVC
cmake --build .
```

The executable will be in `build/rezo.exe` (or `build/Debug/rezo.exe` for Visual Studio).

**Note**: If you get a generator mismatch error, remove `CMakeCache.txt` and `CMakeFiles/` directory, or use a fresh build directory.

## Building with Make (MinGW)

If you have MinGW-w64 installed:

```bash
make
```

The Makefile will automatically detect Windows and use appropriate flags.

## Building with Visual Studio

1. Open Visual Studio
2. Open the folder containing `CMakeLists.txt`
3. Visual Studio will automatically configure CMake
4. Build the project (F7 or Build menu)

## Platform-Specific Features

All features work identically on Windows and Linux:

- ✅ Threading (uses Windows threads)
- ✅ Networking (uses Winsock2)
- ✅ File operations (uses Windows API)
- ✅ External libraries (uses LoadLibrary)
- ✅ All standard library functions

## Differences

- **Library extensions**: `.dll` instead of `.so`
- **Path separators**: `\` instead of `/` (automatically handled)
- **Executable**: `rezo.exe` instead of `rezo`

## Testing

Run tests the same way as on Linux:

```bash
./rezo.exe tests/basic/test_hello.rzs
```

## Troubleshooting

### Missing DLLs

If you get "missing DLL" errors, ensure:
- MinGW runtime DLLs are in PATH, or
- Copy required DLLs to the same directory as `rezo.exe`

### Socket Errors

Winsock2 is automatically initialized. If you get socket errors, ensure:
- Windows Firewall allows the application
- No other process is using the same port

