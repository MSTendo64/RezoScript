# CMake toolchain file for cross-compiling to Windows from Linux
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

# MinGW-w64 compiler
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)

# Try to find MinGW-w64 root directory (varies by distribution)
find_path(MINGW_ROOT_DIR
    NAMES include/windows.h
    PATHS
        /usr/x86_64-w64-mingw32
        /usr/i686-w64-mingw32
        /usr/local/x86_64-w64-mingw32
        /opt/x86_64-w64-mingw32
    NO_DEFAULT_PATH
)

if(MINGW_ROOT_DIR)
    set(CMAKE_FIND_ROOT_PATH ${MINGW_ROOT_DIR})
    # Adjust the default behavior of the FIND_XXX() commands:
    # search programs in the host environment
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    # search headers and libraries in the target environment
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
endif()

# Set Windows platform flag (CMakeLists.txt will also set this, but this ensures it's set early)
set(PLATFORM_WINDOWS 1)
add_definitions(-DPLATFORM_WINDOWS=1)

