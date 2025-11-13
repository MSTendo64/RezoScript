#include "../include/interpreter.h"
#include "../include/stdlib_api.h"
#include "../include/value.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Global pointer to interpreter for access from native functions
// In real implementation this must be passed through Environment
static Interpreter *g_interpreter = NULL;

// lib.getFunction(lib_path, func_name, script_name) - registers function from
// library
static Value *lib_getFunction(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (!g_interpreter) {
    return value_create_null();
  }

  if (arg_count != 3) {
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING || args[1]->type != VALUE_STRING ||
      args[2]->type != VALUE_STRING) {
    return value_create_null();
  }

  const char *lib_path = args[0]->string;
  const char *func_name = args[1]->string;
  const char *script_name = args[2]->string;

  // Register function from library
  Value *result = interpreter_register_lib_function(g_interpreter, lib_path,
                                                    func_name, script_name);

  if (result) {
    return value_create_boolean(1);
  } else {
    return value_create_boolean(0);
  }
}

// lib.getConstant(lib_path, const_name, script_name, type) - registers
// constant from library type can be: "int", "float", "double", "string",
// "char*", "pointer", "void*"
static Value *lib_getConstant(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (!g_interpreter) {
    return value_create_null();
  }

  if (arg_count != 4) {
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING || args[1]->type != VALUE_STRING ||
      args[2]->type != VALUE_STRING || args[3]->type != VALUE_STRING) {
    return value_create_null();
  }

  const char *lib_path = args[0]->string;
  const char *const_name = args[1]->string;
  const char *script_name = args[2]->string;
  const char *type = args[3]->string;

  // Register constant from library
  Value *result = interpreter_register_lib_constant(
      g_interpreter, lib_path, const_name, script_name, type);

  if (result) {
    return value_create_boolean(1);
  } else {
    return value_create_boolean(0);
  }
}

// lib.getStruct(lib_path, struct_name, script_name) - registers structure from
// library as pointer
static Value *lib_getStruct(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (!g_interpreter) {
    return value_create_null();
  }

  if (arg_count != 3) {
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING || args[1]->type != VALUE_STRING ||
      args[2]->type != VALUE_STRING) {
    return value_create_null();
  }

  const char *lib_path = args[0]->string;
  const char *struct_name = args[1]->string;
  const char *script_name = args[2]->string;

  // For structures get pointer and register as pointer
  Value *result = interpreter_register_lib_constant(
      g_interpreter, lib_path, struct_name, script_name, "pointer");

  if (result) {
    return value_create_boolean(1);
  } else {
    return value_create_boolean(0);
  }
}

// lib.callFunction(lib_path, func_name, ...args) - calls function directly
// (without registration)
static Value *lib_callFunction(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (!g_interpreter) {
    return value_create_null();
  }

  if (arg_count < 2) {
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING || args[1]->type != VALUE_STRING) {
    return value_create_null();
  }

  const char *lib_path = args[0]->string;
  const char *func_name = args[1]->string;

  // Get pointer to function
  void *func_ptr = interpreter_get_function(g_interpreter, lib_path, func_name);
  if (!func_ptr) {
    return value_create_null();
  }

  // Call function depending on name (simplified version)
  // In real implementation need more complex type system
  int remaining_args = arg_count - 2;

  // Example calls for raylib (similar to lib_function_wrapper)
  if (strcmp(func_name, "InitWindow") == 0 && remaining_args == 3) {
    typedef void (*InitWindowFunc)(int, int, const char *);
    InitWindowFunc func = (InitWindowFunc)func_ptr;
    if (args[2]->type == VALUE_NUMBER && args[3]->type == VALUE_NUMBER &&
        args[4]->type == VALUE_STRING) {
      func((int)args[2]->number, (int)args[3]->number, args[4]->string);
      return value_create_boolean(1);
    }
  } else if (strcmp(func_name, "WindowShouldClose") == 0 &&
             remaining_args == 0) {
    typedef int (*WindowShouldCloseFunc)(void);
    WindowShouldCloseFunc func = (WindowShouldCloseFunc)func_ptr;
    return value_create_boolean(func());
  } else if (strcmp(func_name, "BeginDrawing") == 0 && remaining_args == 0) {
    typedef void (*BeginDrawingFunc)(void);
    BeginDrawingFunc func = (BeginDrawingFunc)func_ptr;
    func();
    return value_create_null();
  } else if (strcmp(func_name, "EndDrawing") == 0 && remaining_args == 0) {
    typedef void (*EndDrawingFunc)(void);
    EndDrawingFunc func = (EndDrawingFunc)func_ptr;
    func();
    return value_create_null();
  } else if (strcmp(func_name, "CloseWindow") == 0 && remaining_args == 0) {
    typedef void (*CloseWindowFunc)(void);
    CloseWindowFunc func = (CloseWindowFunc)func_ptr;
    func();
    return value_create_null();
  }

  return value_create_null();
}

void stdlib_lib_register(Interpreter *interpreter) {
  // Save pointer to interpreter for access from native functions
  g_interpreter = interpreter;

  // Register lib library functions with prefix lib.
  Value *getFunction = value_create_native_function(lib_getFunction);
  environment_define(interpreter->globals, "lib.getFunction", getFunction);

  Value *getConstant = value_create_native_function(lib_getConstant);
  environment_define(interpreter->globals, "lib.getConstant", getConstant);

  Value *getStruct = value_create_native_function(lib_getStruct);
  environment_define(interpreter->globals, "lib.getStruct", getStruct);

  Value *callFunction = value_create_native_function(lib_callFunction);
  environment_define(interpreter->globals, "lib.callFunction", callFunction);
}
