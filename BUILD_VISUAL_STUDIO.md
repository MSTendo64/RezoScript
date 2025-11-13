# Building with Visual Studio 2022

## Prerequisites

- **Visual Studio 2022** with C++ development tools
- **CMake** (included with Visual Studio or standalone)

## Building

### Option 1: Using CMake GUI

1. Open CMake GUI
2. Set source directory to the project root
3. Set build directory to `build-vs2022`
4. Click "Configure"
5. Select "Visual Studio 17 2022" as generator
6. Click "Generate"
7. Click "Open Project" to open in Visual Studio

### Option 2: Using Command Line

```bash
# From project root
mkdir build-vs2022
cd build-vs2022
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
```

Or from project root:

```bash
cmake -S . -B build-vs2022 -G "Visual Studio 17 2022"
cmake --build build-vs2022 --config Release
```

### Option 3: Using Visual Studio

1. Open Visual Studio 2022
2. File → Open → Folder
3. Select the project root directory
4. Visual Studio will automatically detect CMakeLists.txt
5. Build the project (F7 or Build menu)

## Output

The executable will be in:
- `build-vs2022/Release/rezo.exe` (Release build)
- `build-vs2022/Debug/rezo.exe` (Debug build)

## Cleaning

To clean the build directory:

```bash
rm -rf build-vs2022
```

Or use Visual Studio: Build → Clean Solution

## Note

If you get a generator mismatch error, make sure you're using a separate build directory for Visual Studio, or remove `CMakeCache.txt` and `CMakeFiles/` from the current directory.

