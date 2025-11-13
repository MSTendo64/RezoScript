cmake_minimum_required(VERSION 3.10)
project(RezoScript C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Platform detection (supports both native and cross-compilation)
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
    add_definitions(-DPLATFORM_WINDOWS=1)
    set(PLATFORM_WINDOWS 1)
else()
    add_definitions(-DPLATFORM_WINDOWS=0)
    set(PLATFORM_WINDOWS 0)
endif()

# Source files
set(SOURCES
    src/ast.c
    src/colors.c
    src/gc.c
    src/interpreter.c
    src/lexer.c
    src/main.c
    src/parser.c
    src/platform.c
    src/stdlib.c
    src/stdlib_file.c
    src/stdlib_gc.c
    src/stdlib_lib.c
    src/stdlib_net.c
    src/stdlib_thread.c
    src/token.c
    src/value.c
)

# Include directories
include_directories(include)

# Create executable
add_executable(rezo ${SOURCES})

# Platform-specific libraries and flags
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
    # Windows libraries
    target_link_libraries(rezo
        ws2_32      # Winsock2 for networking
        shlwapi     # Shell API for path operations
    )
else()
    # Linux/Unix libraries
    target_link_libraries(rezo
        m           # Math library
        dl          # Dynamic library loading
        pthread     # POSIX threads
    )
    
    # Try to find and link readline or editline
    find_library(READLINE_LIB readline)
    find_library(EDITLINE_LIB editline)
    find_path(READLINE_INCLUDE readline/readline.h)
    find_path(EDITLINE_INCLUDE editline/readline.h)
    
    if(READLINE_LIB AND READLINE_INCLUDE)
        target_link_libraries(rezo ${READLINE_LIB})
        target_compile_definitions(rezo PRIVATE HAVE_READLINE)
        message(STATUS "Found readline library")
    elseif(EDITLINE_LIB AND EDITLINE_INCLUDE)
        target_link_libraries(rezo ${EDITLINE_LIB})
        target_compile_definitions(rezo PRIVATE HAVE_EDITLINE)
        message(STATUS "Found editline library")
    else()
        message(STATUS "readline/editline not found - REPL will have limited line editing")
    endif()
endif()

# Compiler flags
if(MSVC)
    # MSVC compiler flags
    target_compile_options(rezo PRIVATE
        /W4              # Warning level 4 (all warnings)
        /WX-             # Don't treat warnings as errors
        /Zi              # Debug information
        /Od              # Disable optimizations in debug
    )
    # Disable some MSVC-specific warnings and enable math constants
    target_compile_definitions(rezo PRIVATE
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        _USE_MATH_DEFINES  # Enable M_PI, M_E, etc.
    )
else()
    # GCC/Clang compiler flags
    target_compile_options(rezo PRIVATE
        -Wall
        -Wextra
        -g
    )
endif()

# Installation
install(TARGETS rezo DESTINATION bin)

#=============================================================================
# Cross-compilation targets for Windows (only on Linux/Unix)
if(UNIX AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
    # Find MinGW-w64 compiler
    find_program(MINGW_CC x86_64-w64-mingw32-gcc)
    find_program(MINGW_CXX x86_64-w64-mingw32-g++)
    
    if(MINGW_CC AND MINGW_CXX)
        # Get absolute paths
        get_filename_component(SOURCE_DIR_ABS ${CMAKE_SOURCE_DIR} ABSOLUTE)
        get_filename_component(BINARY_DIR_ABS ${CMAKE_BINARY_DIR} ABSOLUTE)
        set(WINDOWS_BUILD_DIR ${BINARY_DIR_ABS}/build-windows)
        set(TOOLCHAIN_FILE ${SOURCE_DIR_ABS}/cmake/windows-toolchain.cmake)
        
        # Custom target to check MinGW-w64 availability
        add_custom_target(check-mingw
            COMMAND ${CMAKE_COMMAND} -E echo "MinGW-w64 found: ${MINGW_CC}"
            COMMENT "Checking MinGW-w64 availability"
        )
        
        # Custom target to build for Windows
        add_custom_target(windows
            DEPENDS check-mingw
            COMMAND ${CMAKE_COMMAND} -E make_directory ${WINDOWS_BUILD_DIR}
            COMMAND ${CMAKE_COMMAND} 
                -DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}
                -DCMAKE_BUILD_TYPE=Release
                -G "Unix Makefiles"
                -B ${WINDOWS_BUILD_DIR}
                -S ${SOURCE_DIR_ABS}
            COMMAND ${CMAKE_COMMAND} --build ${WINDOWS_BUILD_DIR}
            COMMAND ${CMAKE_COMMAND} -E echo "Windows build complete! Executable: ${WINDOWS_BUILD_DIR}/rezo.exe"
            WORKING_DIRECTORY ${BINARY_DIR_ABS}
            COMMENT "Cross-compiling for Windows..."
        )
        
        # Custom target to clean Windows build directory
        add_custom_target(windows-clean
            COMMAND ${CMAKE_COMMAND} -E remove_directory ${WINDOWS_BUILD_DIR}
            COMMAND ${CMAKE_COMMAND} -E echo "Windows build directory cleaned."
            COMMENT "Cleaning Windows build directory..."
        )
        
        message(STATUS "Windows cross-compilation targets available: windows, windows-clean, check-mingw")
    else()
        # Create dummy targets that show error message
        add_custom_target(check-mingw
            COMMAND ${CMAKE_COMMAND} -E echo "Error: MinGW-w64 not found!"
            COMMAND ${CMAKE_COMMAND} -E echo "Please install MinGW-w64:"
            COMMAND ${CMAKE_COMMAND} -E echo "  Ubuntu/Debian: sudo apt-get install mingw-w64"
            COMMAND ${CMAKE_COMMAND} -E echo "  Fedora: sudo dnf install mingw64-gcc"
            COMMAND ${CMAKE_COMMAND} -E echo "  Arch: sudo pacman -S mingw-w64-gcc"
            COMMENT "Checking MinGW-w64 availability"
        )
        
        add_custom_target(windows
            COMMAND ${CMAKE_COMMAND} -E echo "Error: MinGW-w64 not found! Run 'make check-mingw' for installation instructions."
            COMMENT "Cross-compiling for Windows..."
        )
        
        add_custom_target(windows-clean
            COMMAND ${CMAKE_COMMAND} -E echo "Windows build directory not found or already cleaned."
            COMMENT "Cleaning Windows build directory..."
        )
        
        message(WARNING "MinGW-w64 not found. Windows cross-compilation targets will show installation instructions.")
    endif()
endif()

