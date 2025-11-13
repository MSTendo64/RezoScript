#include "../include/platform.h"
#include <string.h>
#include <stdlib.h>

#if PLATFORM_WINDOWS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shlwapi.h>

char* platform_dirname(char* path) {
    static char result[MAX_PATH];
    char drive[_MAX_DRIVE];
    char dir[_MAX_DIR];
    _splitpath_s(path, drive, _MAX_DRIVE, dir, _MAX_DIR, NULL, 0, NULL, 0);
    _makepath_s(result, MAX_PATH, drive, dir, NULL, NULL);
    // Remove trailing separator
    size_t len = strlen(result);
    if (len > 0 && (result[len-1] == '\\' || result[len-1] == '/')) {
        result[len-1] = '\0';
    }
    if (len == 0) {
        strcpy(result, ".");
    }
    return result;
}

char* platform_basename(char* path) {
    static char result[MAX_PATH];
    char fname[_MAX_FNAME];
    char ext[_MAX_EXT];
    _splitpath_s(path, NULL, 0, NULL, 0, fname, _MAX_FNAME, ext, _MAX_EXT);
    snprintf(result, MAX_PATH, "%s%s", fname, ext);
    if (strlen(result) == 0) {
        strcpy(result, path);
    }
    return result;
}
#else
char* platform_dirname(char* path) {
    return dirname(path);
}

char* platform_basename(char* path) {
    return basename(path);
}
#endif

#if PLATFORM_WINDOWS
const char* dll_error(void) {
    static char error_msg[256];
    DWORD error = GetLastError();
    if (error == 0) {
        return "No error";
    }
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                  NULL, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                  error_msg, sizeof(error_msg), NULL);
    return error_msg;
}
#endif

