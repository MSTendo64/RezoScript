#include "../include/interpreter.h"
#include "../include/lexer.h"
#include "../include/parser.h"
#include "../include/stdlib_api.h"
#include "../include/platform.h"
#include "../include/colors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if PLATFORM_WINDOWS
#include <windows.h>
#include <io.h>
#else
#include <limits.h>
#include <termios.h>
#include <unistd.h>
#endif

// Try to use readline/editline if available
#if !PLATFORM_WINDOWS
  #ifdef HAVE_READLINE
    #include <readline/readline.h>
    #include <readline/history.h>
    #define USE_READLINE 1
  #elif defined(HAVE_EDITLINE)
    #include <editline/readline.h>
    #define USE_READLINE 1
  #else
    #define USE_READLINE 0
  #endif
#else
  #define USE_READLINE 0
#endif

// Forward declaration
void stdlib_lib_register(Interpreter *interpreter);
void stdlib_file_register(Interpreter *interpreter);
void stdlib_net_register(Interpreter *interpreter);
void stdlib_thread_register(Interpreter *interpreter);

// Declaration of gc library registration function
extern void stdlib_gc_register(Interpreter *interpreter);

// REPL function
static void run_repl(void) {
  printf("RezoScript REPL v1.0\n");
  printf("Type 'exit' or 'quit' to exit, or Ctrl+D (Ctrl+Z on Windows)\n");
  
  // Create interpreter
  Interpreter *interpreter = interpreter_create();
  stdlib_register(interpreter);
  stdlib_gc_register(interpreter);
  stdlib_lib_register(interpreter);
  stdlib_file_register(interpreter);
  stdlib_net_register(interpreter);
  stdlib_thread_register(interpreter);
  
  // Get current directory for module loading
  char cwd[PATH_MAX];
  #if PLATFORM_WINDOWS
  if (!GetCurrentDirectoryA(sizeof(cwd), cwd)) {
    strcpy(cwd, ".");
  }
  #else
  if (!getcwd(cwd, sizeof(cwd))) {
    strcpy(cwd, ".");
  }
  #endif
  
  char *interpreter_path = (char *)malloc(PATH_MAX);
  if (get_executable_path(interpreter_path, PATH_MAX) != 0) {
    strcpy(interpreter_path, ".");
  }
  normalize_path_separators(interpreter_path);
  char *interpreter_dir = platform_dirname(interpreter_path);
  char *interpreter_dir_copy = (char *)malloc(strlen(interpreter_dir) + 1);
  strcpy(interpreter_dir_copy, interpreter_dir);
  free(interpreter_path);
  
  char *cwd_copy = (char *)malloc(strlen(cwd) + 1);
  strcpy(cwd_copy, cwd);
  
  char *line = NULL;
  #if !USE_READLINE && !PLATFORM_WINDOWS
  size_t line_size = 0;
  #endif
  char *input_buffer = NULL;
  size_t input_size = 0;
  
  while (1) {
    // Read line
    #if USE_READLINE
    // Use readline/editline for proper line editing and history
    const char *prompt = (input_size == 0) ? "> " : "... ";
    line = readline(prompt);
    if (!line) {
      // EOF (Ctrl+D)
      printf("\n");
      break;
    }
    // Add to history if not empty and not a continuation line
    if (input_size == 0 && line[0] != '\0') {
      add_history(line);
    }
    size_t read = strlen(line);
    #elif PLATFORM_WINDOWS
    // On Windows, use simpler approach
    if (input_size == 0) {
      printf("> ");
    } else {
      printf("... ");
    }
    fflush(stdout);
    char buffer[4096];
    if (!fgets(buffer, sizeof(buffer), stdin)) {
      printf("\n");
      break;
    }
    size_t read = strlen(buffer);
    if (read > 0 && buffer[read - 1] == '\n') {
      buffer[read - 1] = '\0';
      read--;
    }
    if (read > 0 && buffer[read - 1] == '\r') {
      buffer[read - 1] = '\0';
      read--;
    }
    
    // Filter out escape sequences (arrow keys, etc.) on Windows too
    // Escape sequences typically start with \x1b or \033 followed by [
    // Also filter out any non-printable characters that might be control codes
    if (read > 0) {
      char *filtered = (char *)malloc(read + 1);
      size_t filtered_len = 0;
      for (size_t i = 0; i < read; i++) {
        unsigned char c = (unsigned char)buffer[i];
        
        // Skip escape sequences
        if (c == '\033' || c == '\x1b' || c == 27) {
          // Skip escape sequence: \033[ followed by optional digits and a letter
          i++; // Skip ESC
          if (i < read) {
            unsigned char next = (unsigned char)buffer[i];
            if (next == '[') {
              i++; // Skip [
              // Skip digits, semicolons, and question marks (for some terminal sequences)
              while (i < read && ((buffer[i] >= '0' && buffer[i] <= '9') || 
                                 buffer[i] == ';' || buffer[i] == '?')) {
                i++;
              }
              // Skip final letter (A, B, C, D, etc.) or ~
              if (i < read && ((buffer[i] >= 'A' && buffer[i] <= 'Z') || 
                              buffer[i] >= 'a' && buffer[i] <= 'z' || 
                              buffer[i] == '~')) {
                i++;
              }
              i--; // Adjust for loop increment
              continue;
            } else if (next == 'O') {
              // Handle ESC O sequences (function keys)
              i++;
              if (i < read && buffer[i] >= 'P' && buffer[i] <= 'S') {
                i++;
              }
              i--; // Adjust for loop increment
              continue;
            }
            // If it's not a recognized escape sequence, skip the character after ESC too
            i--; // Go back to ESC position, will skip it in next iteration
            continue;
          }
        }
        
        // Keep printable ASCII characters (32-126), tabs/newlines, and UTF-8 bytes
        // UTF-8 encoding:
        // - 0x00-0x7F: ASCII (single byte)
        // - 0xC2-0xDF: 2-byte sequence start
        // - 0xE0-0xEF: 3-byte sequence start  
        // - 0xF0-0xF4: 4-byte sequence start
        // - 0x80-0xBF: continuation bytes
        if ((c >= 32 && c <= 126) || c == '\t' || c == '\n' || c == '\r') {
          // Printable ASCII
          filtered[filtered_len++] = buffer[i];
        } else if (c >= 0xC2 && c <= 0xF4) {
          // UTF-8 start byte (2-4 byte sequences)
          filtered[filtered_len++] = buffer[i];
        } else if (c >= 0x80 && c <= 0xBF) {
          // UTF-8 continuation byte - keep it if we're in a UTF-8 sequence
          if (filtered_len > 0) {
            unsigned char prev = (unsigned char)filtered[filtered_len - 1];
            // Check if previous byte is a UTF-8 start byte
            if ((prev >= 0xC2 && prev <= 0xDF) || 
                (prev >= 0xE0 && prev <= 0xEF) || 
                (prev >= 0xF0 && prev <= 0xF4) ||
                (prev >= 0x80 && prev <= 0xBF)) {
              // Previous byte is UTF-8 start or continuation, keep this continuation byte
              filtered[filtered_len++] = buffer[i];
            }
            // Otherwise skip it (orphaned continuation byte)
          }
        }
        // Skip control characters (0-31 except tab, newline, carriage return) and other invalid bytes
      }
      filtered[filtered_len] = '\0';
      line = filtered;
      read = filtered_len;
    } else {
      line = (char *)malloc(read + 1);
      strcpy(line, buffer);
    }
    #else
    // On Unix without readline, use getline with escape sequence filtering
    if (input_size == 0) {
      printf("> ");
    } else {
      printf("... ");
    }
    fflush(stdout);
    
    ssize_t read_result = getline(&line, &line_size, stdin);
    if (read_result == -1) {
      printf("\n");
      break;
    }
    size_t read = (size_t)read_result;
    if (read > 0 && line[read - 1] == '\n') {
      line[read - 1] = '\0';
      read--;
    }
    
    // Filter out escape sequences (arrow keys, etc.)
    // Escape sequences typically start with \x1b or \033 followed by [
    // Also filter out any non-printable characters that might be control codes
    if (read > 0) {
      char *filtered = (char *)malloc(read + 1);
      size_t filtered_len = 0;
      for (size_t i = 0; i < read; i++) {
        unsigned char c = (unsigned char)line[i];
        
        // Skip escape sequences
        if (c == '\033' || c == '\x1b' || c == 27) {
          // Skip escape sequence: \033[ followed by optional digits and a letter
          i++; // Skip ESC
          if (i < read) {
            unsigned char next = (unsigned char)line[i];
            if (next == '[') {
              i++; // Skip [
              // Skip digits, semicolons, and question marks (for some terminal sequences)
              while (i < read && ((line[i] >= '0' && line[i] <= '9') || 
                                 line[i] == ';' || line[i] == '?')) {
                i++;
              }
              // Skip final letter (A, B, C, D, etc.) or ~
              if (i < read && ((line[i] >= 'A' && line[i] <= 'Z') || 
                              (line[i] >= 'a' && line[i] <= 'z') || 
                              line[i] == '~')) {
                i++;
              }
              i--; // Adjust for loop increment
              continue;
            } else if (next == 'O') {
              // Handle ESC O sequences (function keys)
              i++;
              if (i < read && line[i] >= 'P' && line[i] <= 'S') {
                i++;
              }
              i--; // Adjust for loop increment
              continue;
            }
            // If it's not a recognized escape sequence, skip the character after ESC too
            i--; // Go back to ESC position, will skip it in next iteration
            continue;
          }
        }
        
        // Keep printable ASCII characters (32-126), tabs/newlines, and UTF-8 bytes
        // UTF-8 encoding:
        // - 0x00-0x7F: ASCII (single byte)
        // - 0xC2-0xDF: 2-byte sequence start
        // - 0xE0-0xEF: 3-byte sequence start  
        // - 0xF0-0xF4: 4-byte sequence start
        // - 0x80-0xBF: continuation bytes
        if ((c >= 32 && c <= 126) || c == '\t' || c == '\n' || c == '\r') {
          // Printable ASCII
          filtered[filtered_len++] = line[i];
        } else if (c >= 0xC2 && c <= 0xF4) {
          // UTF-8 start byte (2-4 byte sequences)
          filtered[filtered_len++] = line[i];
        } else if (c >= 0x80 && c <= 0xBF) {
          // UTF-8 continuation byte - keep it if we're in a UTF-8 sequence
          if (filtered_len > 0) {
            unsigned char prev = (unsigned char)filtered[filtered_len - 1];
            // Check if previous byte is a UTF-8 start byte
            if ((prev >= 0xC2 && prev <= 0xDF) || 
                (prev >= 0xE0 && prev <= 0xEF) || 
                (prev >= 0xF0 && prev <= 0xF4) ||
                (prev >= 0x80 && prev <= 0xBF)) {
              // Previous byte is UTF-8 start or continuation, keep this continuation byte
              filtered[filtered_len++] = line[i];
            }
            // Otherwise skip it (orphaned continuation byte)
          }
        }
        // Skip control characters (0-31 except tab, newline, carriage return) and other invalid bytes
      }
      filtered[filtered_len] = '\0';
      free(line);
      line = filtered;
      read = filtered_len;
    }
    #endif
    
    // Check for exit commands
    if (strcmp(line, "exit") == 0 || strcmp(line, "quit") == 0) {
      if (input_size == 0) {
        #if !USE_READLINE
        free(line);
        #else
        // readline returns allocated memory, we need to free it
        free(line);
        #endif
        break;
      }
    }
    
    // Skip empty lines
    if (read == 0 && input_size == 0) {
      #if USE_READLINE
      // readline returns allocated memory, free it
      free(line);
      #else
      free(line);
      #endif
      line = NULL;
      continue;
    }
    
    // Append to input buffer
    if (input_size == 0) {
      input_buffer = (char *)malloc(read + 1);
      strcpy(input_buffer, line);
      input_size = read;
    } else {
      input_buffer = (char *)realloc(input_buffer, input_size + read + 2);
      strcat(input_buffer, "\n");
      strcat(input_buffer, line);
      input_size += read + 1;
    }
    
    free(line);
    line = NULL;
    
    // Check if input is complete
    // Simple heuristic: check brackets/braces/parens balance and semicolon
    int open_parens = 0, open_braces = 0, open_brackets = 0;
    int has_semicolon = 0;
    for (size_t i = 0; i < input_size; i++) {
      if (input_buffer[i] == '(') open_parens++;
      else if (input_buffer[i] == ')') open_parens--;
      else if (input_buffer[i] == '{') open_braces++;
      else if (input_buffer[i] == '}') open_braces--;
      else if (input_buffer[i] == '[') open_brackets++;
      else if (input_buffer[i] == ']') open_brackets--;
      else if (input_buffer[i] == ';') has_semicolon = 1;
    }
    
    // If brackets are balanced, it's complete
    // Also complete if has semicolon (even if brackets not balanced, semicolon ends statement)
    int is_complete = (open_parens == 0 && open_braces == 0 && open_brackets == 0) || has_semicolon;
    
    if (!is_complete) {
      continue; // Continue reading
    }
    
    // Try to parse and execute
    Lexer *lexer = lexer_create(input_buffer);
    Parser *parser = parser_create_with_paths(lexer, cwd_copy, interpreter_dir_copy);
    ASTNode *program = parser_parse(parser);
    
    if (program && program->type == AST_PROGRAM) {
      if (program->program.statement_count == 1) {
        ASTNode *stmt = program->program.statements[0];
        
        // Execute the statement
        // For now, don't print results to avoid double free issues
        // TODO: Fix double free and enable result printing
        interpreter_execute(interpreter, stmt);
        
        // Try to print result for expressions (but this causes double free, so disabled)
        /*
        if (stmt->type == AST_VAR_DECL && stmt->var_decl.value) {
          // Variable declaration with value - show result
          Value *var_value = environment_get(interpreter->current, stmt->var_decl.name);
          if (!var_value) {
            var_value = environment_get(interpreter->globals, stmt->var_decl.name);
          }
          if (var_value) {
            Value *result = value_copy(var_value);
            char *result_str = value_to_string(result);
            printf("%s\n", result_str);
            free(result_str);
            value_destroy(result);
          }
        } else if (stmt->type == AST_ASSIGN && stmt->assign.value) {
          // Assignment - show assigned value
          Value *var_value = environment_get(interpreter->current, stmt->assign.name);
          if (!var_value) {
            var_value = environment_get(interpreter->globals, stmt->assign.name);
          }
          if (var_value) {
            Value *result = value_copy(var_value);
            char *result_str = value_to_string(result);
            printf("%s\n", result_str);
            free(result_str);
            value_destroy(result);
          }
        } else {
          // Try to evaluate as expression if possible
          // Check if it's an expression-like statement (not a control flow statement)
          int is_expr = (stmt->type == AST_IDENTIFIER || 
                        stmt->type == AST_CALL ||
                        stmt->type == AST_BINARY_OP ||
                        stmt->type == AST_UNARY_OP ||
                        stmt->type == AST_NUMBER ||
                        stmt->type == AST_STRING ||
                        stmt->type == AST_ARRAY_LITERAL ||
                        stmt->type == AST_HASHMAP_LITERAL ||
                        stmt->type == AST_MEMBER_ACCESS ||
                        stmt->type == AST_ARRAY_ACCESS);
          
          int is_control_flow = (stmt->type == AST_IF ||
                                stmt->type == AST_WHILE ||
                                stmt->type == AST_FOR ||
                                stmt->type == AST_RETURN ||
                                stmt->type == AST_BLOCK ||
                                stmt->type == AST_TRY ||
                                stmt->type == AST_FUNCTION_DECL ||
                                stmt->type == AST_CLASS_DECL ||
                                stmt->type == AST_STRUCT_DECL);
          
          // For expressions, just execute (printing causes double free)
          interpreter_execute(interpreter, stmt);
        }
        */
      } else {
        // Multiple statements - execute all
        for (int i = 0; i < program->program.statement_count; i++) {
          interpreter_execute(interpreter, program->program.statements[i]);
        }
      }
    }
    
    // Reset input buffer first
    free(input_buffer);
    input_buffer = NULL;
    input_size = 0;
    
    // Destroy parser and lexer first, then AST
    parser_destroy(parser);
    lexer_destroy(lexer);
    
    if (program) {
      ast_node_destroy(program);
    }
  }
  
  // Cleanup
  if (line) {
    free(line);
  }
  if (input_buffer) {
    free(input_buffer);
  }
  free(cwd_copy);
  free(interpreter_dir_copy);
  interpreter_destroy(interpreter);
}

static char *read_file(const char *filename) {
  FILE *file = fopen(filename, "r");
  if (!file) {
    print_error("Cannot open file '%s'", filename);
    return NULL;
  }

  fseek(file, 0, SEEK_END);
  long length = ftell(file);
  fseek(file, 0, SEEK_SET);

  char *buffer = (char *)malloc(length + 1);
  fread(buffer, 1, length, file);
  buffer[length] = '\0';

  fclose(file);
  return buffer;
}

int main(int argc, char **argv) {
  #if PLATFORM_WINDOWS
  // Set UTF-8 code page for proper Russian character display
  SetConsoleOutputCP(65001); // UTF-8
  SetConsoleCP(65001); // UTF-8
  
  // Enable virtual terminal processing for colors (Windows 10+)
  HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
  HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
  if (hOut != INVALID_HANDLE_VALUE) {
    DWORD mode = 0;
    if (GetConsoleMode(hOut, &mode)) {
      mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
      SetConsoleMode(hOut, mode);
    }
  }
  if (hErr != INVALID_HANDLE_VALUE) {
    DWORD mode = 0;
    if (GetConsoleMode(hErr, &mode)) {
      mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
      SetConsoleMode(hErr, mode);
    }
  }
  #endif
  
  // Initialize platform-specific subsystems
  if (platform_init() != 0) {
    fprintf(stderr, "Failed to initialize platform\n");
    return 1;
  }

  if (argc < 2) {
    // Start REPL mode
    run_repl();
    platform_cleanup();
    return 0;
  }

  char *source = read_file(argv[1]);
  if (!source) {
    return 1;
  }

  // Get script directory
  char *script_path = (char *)malloc(strlen(argv[1]) + 1);
  strcpy(script_path, argv[1]);
  normalize_path_separators(script_path);
  char *script_dir = platform_dirname(script_path);
  char *script_dir_copy = (char *)malloc(strlen(script_dir) + 1);
  strcpy(script_dir_copy, script_dir);

  // Get interpreter directory
  char interpreter_path[PATH_MAX];
  if (get_executable_path(interpreter_path, sizeof(interpreter_path)) != 0) {
    // Fallback: use argv[0]
    strncpy(interpreter_path, argv[0], sizeof(interpreter_path) - 1);
    interpreter_path[sizeof(interpreter_path) - 1] = '\0';
  }
  normalize_path_separators(interpreter_path);
  char *interpreter_dir = platform_dirname(interpreter_path);
  char *interpreter_dir_copy = (char *)malloc(strlen(interpreter_dir) + 1);
  strcpy(interpreter_dir_copy, interpreter_dir);

  Lexer *lexer = lexer_create(source);
  Parser *parser =
      parser_create_with_paths(lexer, script_dir_copy, interpreter_dir_copy);
  ASTNode *program = parser_parse(parser);

  if (program) {
    Interpreter *interpreter = interpreter_create();

    // Save information about main file for error output
    interpreter->current_file_path = (char *)malloc(strlen(argv[1]) + 1);
    strcpy(interpreter->current_file_path, argv[1]);
    interpreter->current_file_source = source; // Save source code

    stdlib_register(interpreter);
    stdlib_gc_register(interpreter); // Register gc library
    stdlib_lib_register(interpreter); // Register lib library
    stdlib_file_register(interpreter); // Register file library
    stdlib_net_register(interpreter); // Register net library
    stdlib_thread_register(interpreter); // Register thread library

    // Use statements already processed in parser, simply execute program
    interpreter_execute(interpreter, program);

    interpreter_destroy(interpreter);
    ast_node_destroy(program);
  }

  parser_destroy(parser);
  lexer_destroy(lexer);
  free(script_path);
  free(script_dir_copy);
  free(interpreter_dir_copy);

  // Free source only if program was not created
  // Else source is freed in interpreter_destroy
  if (!program) {
    free(source);
  }

  platform_cleanup();
  return 0;
}
