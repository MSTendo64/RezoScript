#ifndef PLATFORM_H
#define PLATFORM_H

// Platform detection
#if defined(_WIN32) || defined(_WIN64)
    #define PLATFORM_WINDOWS 1
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    // Windows headers - no TokenType conflict since we use RzTokenType everywhere
    #include <windows.h>
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <io.h>
    #include <direct.h>
    #include <process.h>
    // PATH_MAX may already be defined by MinGW-w64 limits.h
    #ifndef PATH_MAX
    #define PATH_MAX MAX_PATH
    #endif
    #define PATH_SEPARATOR '\\'
    #define PATH_SEPARATOR_STR "\\"
#else
    #define PLATFORM_WINDOWS 0
    #ifndef _GNU_SOURCE
        #define _GNU_SOURCE
    #endif
    #ifndef _POSIX_C_SOURCE
        #define _POSIX_C_SOURCE 200809L
    #endif
    #include <unistd.h>
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <dlfcn.h>
    #include <libgen.h>
    #include <limits.h>
    #ifdef __linux__
        #include <linux/limits.h>
    #endif
    #define PATH_SEPARATOR '/'
    #define PATH_SEPARATOR_STR "/"
#endif

// Threading
#if PLATFORM_WINDOWS
    #include <process.h>
    typedef HANDLE thread_t;
    typedef CRITICAL_SECTION mutex_t;
    #define thread_create(thread, attr, func, arg) \
        ((*(thread) = (HANDLE)_beginthreadex(NULL, 0, func, arg, 0, NULL)) != NULL ? 0 : -1)
    #define thread_join(thread, retval) \
        (WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0 ? 0 : -1)
    #define thread_detach(thread) CloseHandle(thread)
    #define mutex_init(mutex) InitializeCriticalSection(mutex)
    #define mutex_destroy(mutex) DeleteCriticalSection(mutex)
    #define mutex_lock(mutex) EnterCriticalSection(mutex)
    #define mutex_unlock(mutex) LeaveCriticalSection(mutex)
#else
    #include <pthread.h>
    typedef pthread_t thread_t;
    typedef pthread_mutex_t mutex_t;
    #define thread_create(thread, attr, func, arg) \
        pthread_create(thread, attr, func, arg)
    #define thread_join(thread, retval) \
        pthread_join(thread, retval)
    #define thread_detach(thread) pthread_detach(thread)
    #define mutex_init(mutex) pthread_mutex_init(mutex, NULL)
    #define mutex_destroy(mutex) pthread_mutex_destroy(mutex)
    #define mutex_lock(mutex) pthread_mutex_lock(mutex)
    #define mutex_unlock(mutex) pthread_mutex_unlock(mutex)
#endif

// Dynamic library loading
#if PLATFORM_WINDOWS
    typedef HMODULE dll_handle_t;
    #define dll_open(path) LoadLibraryA(path)
    #define dll_close(handle) FreeLibrary(handle)
    #define dll_symbol(handle, name) GetProcAddress(handle, name)
    const char* dll_error(void);
#else
    typedef void* dll_handle_t;
    #define dll_open(path) dlopen(path, RTLD_LAZY)
    #define dll_close(handle) dlclose(handle)
    #define dll_symbol(handle, name) dlsym(handle, name)
    #define dll_error() dlerror()
#endif

// Sleep function
#if PLATFORM_WINDOWS
    #define sleep_ms(ms) Sleep(ms)
    #define sleep_us(us) Sleep((us) / 1000)
#else
    #define sleep_ms(ms) usleep((ms) * 1000)
    #define sleep_us(us) usleep(us)
#endif

// Socket types
#if PLATFORM_WINDOWS
    typedef SOCKET socket_t;
    // ssize_t is already defined by MinGW-w64 in corecrt.h
    // Don't redefine it to avoid conflicts
    #define INVALID_SOCKET_VALUE INVALID_SOCKET
    #define socket_close(sock) closesocket(sock)
    #define socket_error() WSAGetLastError()
#else
    typedef int socket_t;
    #define INVALID_SOCKET_VALUE -1
    #define socket_close(sock) close(sock)
    #define socket_error() errno
#endif

// Path operations - use functions instead of inline to avoid static variable issues
#if PLATFORM_WINDOWS
    char* platform_dirname(char* path);
    char* platform_basename(char* path);
#else
    char* platform_dirname(char* path);
    char* platform_basename(char* path);
#endif

// Get executable path
#if PLATFORM_WINDOWS
    static inline int get_executable_path(char* buffer, size_t size) {
        return GetModuleFileNameA(NULL, buffer, (DWORD)size) > 0 ? 0 : -1;
    }
#else
    static inline int get_executable_path(char* buffer, size_t size) {
        ssize_t len = readlink("/proc/self/exe", buffer, size - 1);
        if (len != -1) {
            buffer[len] = '\0';
            return 0;
        }
        return -1;
    }
#endif

// Directory separator normalization
static inline void normalize_path_separators(char* path) {
    #if PLATFORM_WINDOWS
        // Convert forward slashes to backslashes
        for (char* p = path; *p; p++) {
            if (*p == '/') *p = '\\';
        }
    #else
        // Convert backslashes to forward slashes
        for (char* p = path; *p; p++) {
            if (*p == '\\') *p = '/';
        }
    #endif
}

// Initialize platform-specific subsystems
static inline int platform_init(void) {
    #if PLATFORM_WINDOWS
        WSADATA wsaData;
        return WSAStartup(MAKEWORD(2, 2), &wsaData) == 0 ? 0 : -1;
    #else
        return 0;
    #endif
}

// Cleanup platform-specific subsystems
static inline void platform_cleanup(void) {
    #if PLATFORM_WINDOWS
        WSACleanup();
    #endif
}

#endif // PLATFORM_H

