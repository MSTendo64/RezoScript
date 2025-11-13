#ifndef COLORS_H
#define COLORS_H

// ANSI color codes for terminal
#define COLOR_RESET "\033[0m"
#define COLOR_RED "\033[31m"
#define COLOR_GREEN "\033[32m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_BLUE "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN "\033[36m"
#define COLOR_WHITE "\033[37m"
#define COLOR_BOLD "\033[1m"

// Check if terminal supports colors
int colors_enabled(void);

// Functions for colored output
void print_error(const char *format, ...);
void print_warning(const char *format, ...);
void print_info(const char *format, ...);
void print_success(const char *format, ...);

// Functions for error output with information about module and line
void print_error_with_location(const char *module_path, int line,
                               const char *source_line, const char *format,
                               ...);
void print_warning_with_location(const char *module_path, int line,
                                 const char *source_line, const char *format,
                                 ...);

#endif
