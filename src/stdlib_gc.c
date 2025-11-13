#include "../include/gc.h"
#include "../include/interpreter.h"
#include "../include/stdlib_api.h"
#include "../include/value.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// Helper function to get interpreter
// Use global variable (temporary solution)
static Interpreter *global_interpreter = NULL;

void gc_set_interpreter(Interpreter *interpreter) {
  global_interpreter = interpreter;
}

// gc.collect() - force garbage collection
static Value *gc_collect_func(Environment *env, Value **args, int arg_count) {
  (void)env;       // Unused parameter
  (void)args;      // Unused parameter
  (void)arg_count; // Unused parameter

  if (global_interpreter && global_interpreter->gc) {
    gc_collect(global_interpreter->gc, global_interpreter);
    return value_create_number(1); // Success
  }
  return value_create_number(0); // Error
}

// gc.setAutoMode(enabled) - set automatic mode
static Value *gc_set_auto_mode_func(Environment *env, Value **args,
                                    int arg_count) {
  (void)env; // Unused parameter

  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }

  if (global_interpreter && global_interpreter->gc) {
    int enabled = args[0]->number != 0.0;
    gc_set_auto_mode(global_interpreter->gc, enabled);
    return value_create_number(enabled ? 1 : 0);
  }
  return value_create_null();
}

// gc.getAutoMode() - get current mode
static Value *gc_get_auto_mode_func(Environment *env, Value **args,
                                    int arg_count) {
  (void)env;       // Unused parameter
  (void)args;      // Unused parameter
  (void)arg_count; // Unused parameter

  if (global_interpreter && global_interpreter->gc) {
    int mode = gc_get_auto_mode(global_interpreter->gc);
    return value_create_number(mode ? 1 : 0);
  }
  return value_create_number(0);
}

// gc.getObjectCount() - get count of tracked objects
static Value *gc_get_object_count_func(Environment *env, Value **args,
                                       int arg_count) {
  (void)env;       // Unused parameter
  (void)args;      // Unused parameter
  (void)arg_count; // Unused parameter

  if (global_interpreter && global_interpreter->gc) {
    int count = gc_get_object_count(global_interpreter->gc);
    return value_create_number(count);
  }
  return value_create_number(0);
}

// Registration of gc library functions
void stdlib_gc_register(Interpreter *interpreter) {
  gc_set_interpreter(interpreter);

  // Register gc library functions
  environment_define(interpreter->globals, "gc.collect",
                     value_create_native_function(gc_collect_func));
  environment_define(interpreter->globals, "gc.setAutoMode",
                     value_create_native_function(gc_set_auto_mode_func));
  environment_define(interpreter->globals, "gc.getAutoMode",
                     value_create_native_function(gc_get_auto_mode_func));
  environment_define(interpreter->globals, "gc.getObjectCount",
                     value_create_native_function(gc_get_object_count_func));
}
