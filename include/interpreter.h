#ifndef INTERPRETER_H
#define INTERPRETER_H

// Include token.h before value.h
// token.h must be included before platform.h (which includes windows.h)
#include "ast.h"  // This includes token.h
#include "value.h"  // This includes platform.h

typedef struct GC GC;
typedef struct Environment Environment;

struct Environment {
  Environment *parent;
  char **keys;
  Value **values;
  int count;
  int capacity;
};

Environment *environment_create(Environment *parent);
void environment_destroy(Environment *env);
void environment_define(Environment *env, const char *name, Value *value);
Value *environment_get(Environment *env, const char *name);
void environment_assign(Environment *env, const char *name, Value *value);

typedef struct {
  Environment *globals;
  Environment *current;
  int had_error;
  GC *gc;                   // Garbage collector
  Value *current_exception; // Current exception for propagation

  // Information about current file for error output
  char *current_file_path; // Path to current file
  char *current_file_source; // Source code of current file

  // Loaded libraries
  void **loaded_libs; // Array of pointers to loaded libraries (dlopen
                      // handles)
  char **lib_paths;   // Paths to libraries
  int lib_count; // Number of loaded libraries

  // Registered functions from libraries
  struct {
    char **script_names; // Function names in script
    char **lib_paths;    // Paths to libraries
    char **func_names;   // Function names in library
    void **func_ptrs;    // Pointers to functions
    int count; // Number of registered functions
  } lib_functions;
} Interpreter;

Interpreter *interpreter_create(void);
void interpreter_destroy(Interpreter *interpreter);
Value *interpreter_evaluate(Interpreter *interpreter, ASTNode *node);
void interpreter_execute(Interpreter *interpreter, ASTNode *node);
void interpreter_load_module(Interpreter *interpreter, const char *module_path);

// Functions for working with external libraries
void *interpreter_get_lib_handle(Interpreter *interpreter,
                                 const char *lib_path);
void *interpreter_get_function(Interpreter *interpreter, const char *lib_path,
                               const char *func_name);
Value *interpreter_register_lib_function(Interpreter *interpreter,
                                         const char *lib_path,
                                         const char *func_name,
                                         const char *script_name);
void *interpreter_get_constant(Interpreter *interpreter, const char *lib_path,
                               const char *const_name);
Value *interpreter_register_lib_constant(Interpreter *interpreter,
                                         const char *lib_path,
                                         const char *const_name,
                                         const char *script_name,
                                         const char *type);

#endif
