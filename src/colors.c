#include "../include/colors.h"
#include "../include/platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if PLATFORM_WINDOWS
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

// Check if terminal supports colors
int colors_enabled(void) {
  #if PLATFORM_WINDOWS
  // On Windows, check if console supports virtual terminal processing (Windows 10+)
  HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
  if (hOut == INVALID_HANDLE_VALUE) {
    return 0;
  }
  
  // Check if it's a console (not redirected)
  DWORD mode = 0;
  if (!GetConsoleMode(hOut, &mode)) {
    return 0; // Not a console
  }
  
  // Enable virtual terminal processing for colors
  mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
  SetConsoleMode(hOut, mode);
  
  // Also check stderr for error messages
  HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
  if (hErr != INVALID_HANDLE_VALUE) {
    DWORD err_mode = 0;
    if (GetConsoleMode(hErr, &err_mode)) {
      err_mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
      SetConsoleMode(hErr, err_mode);
    }
  }
  
  return 1;
  #else
  // Check TERM environment variable and if stdout is a terminal
  const char *term = getenv("TERM");
  if (!term) {
    return 0;
  }
  // Check that stdout is a terminal
  if (!isatty(fileno(stdout))) {
    return 0;
  }
  // Check that TERM is not "dumb"
  if (strcmp(term, "dumb") == 0) {
    return 0;
  }
  return 1;
  #endif
}

void print_error(const char *format, ...) {
  va_list args;
  va_start(args, format);

  if (colors_enabled()) {
    fprintf(stderr, "%s%s[ERROR]%s ", COLOR_BOLD, COLOR_RED, COLOR_RESET);
  } else {
    fprintf(stderr, "[ERROR] ");
  }

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  va_end(args);
}

void print_warning(const char *format, ...) {
  va_list args;
  va_start(args, format);

  if (colors_enabled()) {
    fprintf(stderr, "%s%s[WARNING]%s ", COLOR_BOLD, COLOR_YELLOW, COLOR_RESET);
  } else {
    fprintf(stderr, "[WARNING] ");
  }

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  va_end(args);
}

void print_info(const char *format, ...) {
  va_list args;
  va_start(args, format);

  if (colors_enabled()) {
    fprintf(stdout, "%s%s[INFO]%s ", COLOR_BOLD, COLOR_BLUE, COLOR_RESET);
  } else {
    fprintf(stdout, "[INFO] ");
  }

  vfprintf(stdout, format, args);
  fprintf(stdout, "\n");

  va_end(args);
}

void print_success(const char *format, ...) {
  va_list args;
  va_start(args, format);

  if (colors_enabled()) {
    fprintf(stdout, "%s%s[SUCCESS]%s ", COLOR_BOLD, COLOR_GREEN, COLOR_RESET);
  } else {
    fprintf(stdout, "[SUCCESS] ");
  }

  vfprintf(stdout, format, args);
  fprintf(stdout, "\n");

  va_end(args);
}

void print_error_with_location(const char *module_path, int line,
                               const char *source_line, const char *format,
                               ...) {
  va_list args;
  va_start(args, format);

  // Output information about module and line
  if (module_path) {
    if (colors_enabled()) {
      fprintf(stderr, "%s%s[ERROR]%s %s%s%s:%s%d%s: ", COLOR_BOLD, COLOR_RED,
              COLOR_RESET, COLOR_CYAN, module_path, COLOR_RESET, COLOR_YELLOW,
              line, COLOR_RESET);
    } else {
      fprintf(stderr, "[ERROR] %s:%d: ", module_path, line);
    }
  } else {
    if (colors_enabled()) {
      fprintf(stderr, "%s%s[ERROR]%s %s%d%s: ", COLOR_BOLD, COLOR_RED,
              COLOR_RESET, COLOR_YELLOW, line, COLOR_RESET);
    } else {
      fprintf(stderr, "[ERROR] %d: ", line);
    }
  }

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  // Output line with error, if provided
  if (source_line) {
    if (colors_enabled()) {
      fprintf(stderr, "  %s%s%d%s | %s%s%s\n", COLOR_YELLOW, COLOR_BOLD, line,
              COLOR_RESET, COLOR_WHITE, source_line, COLOR_RESET);
    } else {
      fprintf(stderr, "  %d | %s\n", line, source_line);
    }
  }

  va_end(args);
}

void print_warning_with_location(const char *module_path, int line,
                                 const char *source_line, const char *format,
                                 ...) {
  va_list args;
  va_start(args, format);

  // Output information about module and line
  if (module_path) {
    if (colors_enabled()) {
      fprintf(stderr, "%s%s[WARNING]%s %s%s%s:%s%d%s: ", COLOR_BOLD,
              COLOR_YELLOW, COLOR_RESET, COLOR_CYAN, module_path, COLOR_RESET,
              COLOR_YELLOW, line, COLOR_RESET);
    } else {
      fprintf(stderr, "[WARNING] %s:%d: ", module_path, line);
    }
  } else {
    if (colors_enabled()) {
      fprintf(stderr, "%s%s[WARNING]%s %s%d%s: ", COLOR_BOLD, COLOR_YELLOW,
              COLOR_RESET, COLOR_YELLOW, line, COLOR_RESET);
    } else {
      fprintf(stderr, "[WARNING] %d: ", line);
    }
  }

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  // Output line with warning, if provided
  if (source_line) {
    if (colors_enabled()) {
      fprintf(stderr, "  %s%s%d%s | %s%s%s\n", COLOR_YELLOW, COLOR_BOLD, line,
              COLOR_RESET, COLOR_WHITE, source_line, COLOR_RESET);
    } else {
      fprintf(stderr, "  %d | %s\n", line, source_line);
    }
  }

  va_end(args);
}
