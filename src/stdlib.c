#include "../include/stdlib_api.h"
#include "../include/value.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Define math constants for MSVC (if not already defined via _USE_MATH_DEFINES)
#ifndef M_PI
  #define M_PI 3.14159265358979323846
#endif
#ifndef M_E
  #define M_E 2.71828182845904523536
#endif

static Value *std_print(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  for (int i = 0; i < arg_count; i++) {
    char *str = value_to_string(args[i]);
    printf("%s", str);
    free(str);
    if (i < arg_count - 1) {
      printf(" ");
    }
  }
  printf("\n");
  return value_create_null();
}

static Value *std_println(Environment *env, Value **args, int arg_count) {
  return std_print(env, args, arg_count);
}

static Value *std_input(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count > 0) {
    char *prompt = value_to_string(args[0]);
    printf("%s", prompt);
    free(prompt);
  }

  char *buffer = (char *)malloc(1024);
  if (fgets(buffer, 1024, stdin)) {
    // Remove newline
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
      buffer[len - 1] = '\0';
    }
    Value *result = value_create_string(buffer);
    free(buffer);
    return result;
  }

  free(buffer);
  return value_create_string("");
}

static Value *std_sin(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(sin(args[0]->number));
}

static Value *std_cos(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(cos(args[0]->number));
}

static Value *std_tan(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(tan(args[0]->number));
}

static Value *std_sqrt(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  if (args[0]->number < 0) {
    return value_create_null();
  }
  return value_create_number(sqrt(args[0]->number));
}

static Value *std_pow(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 2 || args[0]->type != VALUE_NUMBER ||
      args[1]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(pow(args[0]->number, args[1]->number));
}

static Value *std_abs(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(fabs(args[0]->number));
}

static Value *std_floor(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(floor(args[0]->number));
}

static Value *std_ceil(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(ceil(args[0]->number));
}

static Value *std_round(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  return value_create_number(round(args[0]->number));
}

static Value *std_log(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  if (args[0]->number <= 0) {
    return value_create_null();
  }
  return value_create_number(log(args[0]->number));
}

static Value *std_log10(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }
  if (args[0]->number <= 0) {
    return value_create_null();
  }
  return value_create_number(log10(args[0]->number));
}

static Value *std_max(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count < 1) {
    return value_create_null();
  }
  double max_val = -INFINITY;
  for (int i = 0; i < arg_count; i++) {
    if (args[i]->type != VALUE_NUMBER) {
      return value_create_null();
    }
    if (args[i]->number > max_val) {
      max_val = args[i]->number;
    }
  }
  return value_create_number(max_val);
}

static Value *std_min(Environment *env, Value **args, int arg_count) {
  (void)env; // Unused parameter
  if (arg_count < 1) {
    return value_create_null();
  }
  double min_val = INFINITY;
  for (int i = 0; i < arg_count; i++) {
    if (args[i]->type != VALUE_NUMBER) {
      return value_create_null();
    }
    if (args[i]->number < min_val) {
      min_val = args[i]->number;
    }
  }
  return value_create_number(min_val);
}

static Value *std_pi(Environment *env, Value **args, int arg_count) {
  (void)env;       // Unused parameter
  (void)args;      // Unused parameter
  (void)arg_count; // Unused parameter
  return value_create_number(M_PI);
}

static Value *std_e(Environment *env, Value **args, int arg_count) {
  (void)env;       // Unused parameter
  (void)args;      // Unused parameter
  (void)arg_count; // Unused parameter
  return value_create_number(M_E);
}

void stdlib_register(Interpreter *interpreter) {
  // I/O functions
  environment_define(interpreter->globals, "std.print",
                     value_create_native_function(std_print));
  environment_define(interpreter->globals, "std.println",
                     value_create_native_function(std_println));
  environment_define(interpreter->globals, "std.input",
                     value_create_native_function(std_input));

  // Math functions
  environment_define(interpreter->globals, "std.sin",
                     value_create_native_function(std_sin));
  environment_define(interpreter->globals, "std.cos",
                     value_create_native_function(std_cos));
  environment_define(interpreter->globals, "std.tan",
                     value_create_native_function(std_tan));
  environment_define(interpreter->globals, "std.sqrt",
                     value_create_native_function(std_sqrt));
  environment_define(interpreter->globals, "std.pow",
                     value_create_native_function(std_pow));
  environment_define(interpreter->globals, "std.abs",
                     value_create_native_function(std_abs));
  environment_define(interpreter->globals, "std.floor",
                     value_create_native_function(std_floor));
  environment_define(interpreter->globals, "std.ceil",
                     value_create_native_function(std_ceil));
  environment_define(interpreter->globals, "std.round",
                     value_create_native_function(std_round));
  environment_define(interpreter->globals, "std.log",
                     value_create_native_function(std_log));
  environment_define(interpreter->globals, "std.log10",
                     value_create_native_function(std_log10));
  environment_define(interpreter->globals, "std.max",
                     value_create_native_function(std_max));
  environment_define(interpreter->globals, "std.min",
                     value_create_native_function(std_min));
  environment_define(interpreter->globals, "std.pi",
                     value_create_native_function(std_pi));
  environment_define(interpreter->globals, "std.e",
                     value_create_native_function(std_e));
}
