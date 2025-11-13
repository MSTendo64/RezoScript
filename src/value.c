#include "../include/value.h"
#include "../include/gc.h"
#include "../include/interpreter.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Global pointer to GC for object registration
// Will be set by interpreter
static GC *global_gc = NULL;

void value_set_gc(GC *gc) { global_gc = gc; }

Value *value_create_number(double number) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_NUMBER;
  value->number = number;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_string(const char *string) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_STRING;
  value->string = (char *)malloc(strlen(string) + 1);
  strcpy(value->string, string);
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_boolean(int boolean) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_BOOLEAN;
  value->boolean = boolean;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_null(void) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_NULL;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_function(char *name, ASTNode **params, int param_count,
                             ASTNode *body, Environment *closure) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_FUNCTION;
  value->function.name = name;
  value->function.params = params;
  value->function.param_count = param_count;
  value->function.body = body;
  value->function.closure = closure;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_native_function(NativeFunction func) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_NATIVE_FUNCTION;
  value->native_function = func;
  // Native functions not registered in GC, as they are static
  return value;
}

Value *value_create_array(void) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_ARRAY;
  value->array.elements = NULL;
  value->array.count = 0;
  value->array.capacity = 0;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_hashmap(void) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_HASHMAP;
  value->hashmap.keys = NULL;
  value->hashmap.values = NULL;
  value->hashmap.count = 0;
  value->hashmap.capacity = 0;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_struct(const char *name) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_STRUCT;
  value->struct_value.name = name ? (char *)malloc(strlen(name) + 1) : NULL;
  if (name && value->struct_value.name) {
    strcpy(value->struct_value.name, name);
  }
  value->struct_value.fields = environment_create(NULL);
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_class(const char *name) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_CLASS;
  value->class_value.name = name ? (char *)malloc(strlen(name) + 1) : NULL;
  if (name && value->class_value.name) {
    strcpy(value->class_value.name, name);
  }
  value->class_value.methods = environment_create(NULL);
  value->class_value.constructor = NULL;
  value->class_value.field_names = NULL;
  value->class_value.field_count = 0;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_object(const char *class_name, Value *class_def) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_OBJECT;
  value->object_value.class_name =
      class_name ? (char *)malloc(strlen(class_name) + 1) : NULL;
  if (class_name && value->object_value.class_name) {
    strcpy(value->object_value.class_name, class_name);
  }
  value->object_value.fields = environment_create(NULL);
  value->object_value.class_def = class_def; // Reference to class definition
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_exception(const char *type, const char *message) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_EXCEPTION;
  value->exception.type = type ? (char *)malloc(strlen(type) + 1) : NULL;
  if (type && value->exception.type) {
    strcpy(value->exception.type, type);
  }
  value->exception.message =
      message ? (char *)malloc(strlen(message) + 1) : NULL;
  if (message && value->exception.message) {
    strcpy(value->exception.message, message);
  }
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_library(const char *name, dll_handle_t handle) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_LIBRARY;
  value->library.name = name ? (char *)malloc(strlen(name) + 1) : NULL;
  if (name && value->library.name) {
    strcpy(value->library.name, name);
  }
  value->library.handle = handle;
  value->library.env = environment_create(NULL);
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

Value *value_create_promise(int thread_id) {
  Value *value = (Value *)calloc(1, sizeof(Value));
  value->type = VALUE_PROMISE;
  value->promise.thread_id = thread_id;
  value->promise.result = NULL;
  value->promise.is_resolved = 0;
  if (global_gc) {
    gc_register_object(global_gc, value);
  }
  return value;
}

// Internal function with GC
static void value_destroy_internal(GC *gc, Value *value) {
  if (!value)
    return;

  // Unregister from GC
  if (gc) {
    gc_unregister_object(gc, value);
  }

  switch (value->type) {
  case VALUE_STRING:
    if (value->string)
      free(value->string);
    break;
  case VALUE_FUNCTION:
    if (value->function.name)
      free(value->function.name);
    // Don't destroy params/body as they're part of AST
    break;
  case VALUE_ARRAY:
    // Array elements managed by GC
    if (value->array.elements) {
      free(value->array.elements);
    }
    break;
  case VALUE_HASHMAP:
    // Free hashmap keys and values
    if (value->hashmap.keys) {
      for (int i = 0; i < value->hashmap.count; i++) {
        if (value->hashmap.keys[i]) {
          free(value->hashmap.keys[i]);
        }
      }
      free(value->hashmap.keys);
    }
    if (value->hashmap.values) {
      // Values managed by GC, but we must destroy them here
      for (int i = 0; i < value->hashmap.count; i++) {
        if (value->hashmap.values[i]) {
          value_destroy_internal(gc, value->hashmap.values[i]);
        }
      }
      free(value->hashmap.values);
    }
    break;
  case VALUE_STRUCT:
    if (value->struct_value.name)
      free(value->struct_value.name);
    if (value->struct_value.fields)
      environment_destroy(value->struct_value.fields);
    break;
  case VALUE_CLASS:
    if (value->class_value.name)
      free(value->class_value.name);
    if (value->class_value.methods)
      environment_destroy(value->class_value.methods);
    // constructor and field_names are pointers to AST, not freed here
    if (value->class_value.field_names) {
      for (int i = 0; i < value->class_value.field_count; i++) {
        if (value->class_value.field_names[i])
          free(value->class_value.field_names[i]);
      }
      free(value->class_value.field_names);
    }
    break;
  case VALUE_OBJECT:
    if (value->object_value.class_name)
      free(value->object_value.class_name);
    if (value->object_value.fields)
      environment_destroy(value->object_value.fields);
    // class_def managed by GC, not freed here
    break;
  case VALUE_EXCEPTION:
    if (value->exception.type)
      free(value->exception.type);
    if (value->exception.message)
      free(value->exception.message);
    break;
  case VALUE_LIBRARY:
    if (value->library.name)
      free(value->library.name);
    if (value->library.env)
      environment_destroy(value->library.env);
    // handle closed in stdlib_lib.c
    break;
  case VALUE_PROMISE:
    if (value->promise.result)
      value_destroy_internal(gc, value->promise.result);
    break;
  default:
    break;
  }

  free(value);
}

// Public function (uses global GC)
void value_destroy(Value *value) { value_destroy_internal(global_gc, value); }

Value *value_copy(Value *value) {
  if (!value)
    return NULL;

  switch (value->type) {
  case VALUE_NUMBER:
    return value_create_number(value->number);
  case VALUE_STRING:
    return value_create_string(value->string);
  case VALUE_BOOLEAN:
    return value_create_boolean(value->boolean);
  case VALUE_NULL:
    return value_create_null();
  case VALUE_FUNCTION: {
    char *name_copy = NULL;
    if (value->function.name) {
      name_copy = (char *)malloc(strlen(value->function.name) + 1);
      strcpy(name_copy, value->function.name);
    }
    return value_create_function(name_copy, value->function.params,
                                 value->function.param_count,
                                 value->function.body, value->function.closure);
  }
  case VALUE_NATIVE_FUNCTION:
    return value_create_native_function(value->native_function);
  case VALUE_ARRAY: {
    Value *new_array = value_create_array();
    new_array->array.capacity = value->array.capacity;
    new_array->array.count = value->array.count;
    if (value->array.count > 0) {
      new_array->array.elements =
          (Value **)malloc(sizeof(Value *) * value->array.capacity);
      for (int i = 0; i < value->array.count; i++) {
        new_array->array.elements[i] = value_copy(value->array.elements[i]);
      }
    }
    return new_array;
  }
  case VALUE_HASHMAP: {
    Value *new_hashmap = value_create_hashmap();
    new_hashmap->hashmap.capacity = value->hashmap.capacity;
    new_hashmap->hashmap.count = value->hashmap.count;
    if (value->hashmap.count > 0) {
      new_hashmap->hashmap.keys =
          (char **)malloc(sizeof(char *) * value->hashmap.capacity);
      new_hashmap->hashmap.values =
          (Value **)malloc(sizeof(Value *) * value->hashmap.capacity);
      for (int i = 0; i < value->hashmap.count; i++) {
        if (value->hashmap.keys[i]) {
          new_hashmap->hashmap.keys[i] =
              (char *)malloc(strlen(value->hashmap.keys[i]) + 1);
          strcpy(new_hashmap->hashmap.keys[i], value->hashmap.keys[i]);
        } else {
          new_hashmap->hashmap.keys[i] = NULL;
        }
        new_hashmap->hashmap.values[i] = value_copy(value->hashmap.values[i]);
      }
    }
    return new_hashmap;
  }
  case VALUE_STRUCT: {
    Value *new_struct = value_create_struct(value->struct_value.name);
    // Copy all fields
    Environment *old_fields = value->struct_value.fields;
    for (int i = 0; i < old_fields->count; i++) {
      Value *field_value = value_copy(old_fields->values[i]);
      environment_define(new_struct->struct_value.fields, old_fields->keys[i],
                         field_value);
    }
    return new_struct;
  }
  case VALUE_CLASS: {
    // Classes not copied, return reference to same class
    return value;
  }
  case VALUE_OBJECT: {
    Value *new_object = value_create_object(value->object_value.class_name,
                                            value->object_value.class_def);
    // Copy all fields
    Environment *old_fields = value->object_value.fields;
    for (int i = 0; i < old_fields->count; i++) {
      Value *field_value = value_copy(old_fields->values[i]);
      environment_define(new_object->object_value.fields, old_fields->keys[i],
                         field_value);
    }
    return new_object;
  }
  case VALUE_EXCEPTION:
    return value_create_exception(value->exception.type,
                                  value->exception.message);
  case VALUE_LIBRARY: {
    Value *new_lib = value_create_library(value->library.name, value->library.handle);
    // Copy library environment
    if (value->library.env) {
      for (int i = 0; i < value->library.env->count; i++) {
        environment_define(new_lib->library.env, value->library.env->keys[i],
                          value_copy(value->library.env->values[i]));
      }
    }
    return new_lib;
  }
  case VALUE_PROMISE: {
    Value *new_promise = value_create_promise(value->promise.thread_id);
    new_promise->promise.is_resolved = value->promise.is_resolved;
    if (value->promise.result) {
      new_promise->promise.result = value_copy(value->promise.result);
    }
    return new_promise;
  }
  default:
    return value_create_null();
  }
}

char *value_to_string(Value *value) {
  if (!value) {
    char *str = (char *)malloc(5);
    strcpy(str, "null");
    return str;
  }

  char *buffer = (char *)malloc(256);

  switch (value->type) {
  case VALUE_NUMBER:
    sprintf(buffer, "%g", value->number);
    break;
  case VALUE_STRING:
    buffer = (char *)realloc(buffer, strlen(value->string) + 1);
    strcpy(buffer, value->string);
    break;
  case VALUE_BOOLEAN:
    strcpy(buffer, value->boolean ? "true" : "false");
    break;
  case VALUE_NULL:
    strcpy(buffer, "null");
    break;
  case VALUE_FUNCTION:
    sprintf(buffer, "<function %s>",
            value->function.name ? value->function.name : "anonymous");
    break;
  case VALUE_NATIVE_FUNCTION:
    strcpy(buffer, "<native function>");
    break;
  case VALUE_ARRAY: {
    char *result = (char *)malloc(256);
    strcpy(result, "[");
    for (int i = 0; i < value->array.count; i++) {
      if (i > 0) {
        char *temp = (char *)realloc(result, strlen(result) + 3);
        result = temp;
        strcat(result, ", ");
      }
      char *elem_str = value_to_string(value->array.elements[i]);
      int new_len = strlen(result) + strlen(elem_str) + 1;
      char *temp = (char *)realloc(result, new_len);
      result = temp;
      strcat(result, elem_str);
      free(elem_str);
    }
    char *temp = (char *)realloc(result, strlen(result) + 2);
    result = temp;
    strcat(result, "]");
    free(buffer);
    return result;
  }
  case VALUE_HASHMAP: {
    char *result = (char *)malloc(256);
    strcpy(result, "{");
    for (int i = 0; i < value->hashmap.count; i++) {
      if (i > 0) {
        char *temp = (char *)realloc(result, strlen(result) + 3);
        result = temp;
        strcat(result, ", ");
      }
      // Add key
      char *key_str = value->hashmap.keys[i] ? value->hashmap.keys[i] : "null";
      int key_len = strlen(key_str);
      char *temp = (char *)realloc(result, strlen(result) + key_len + 3);
      result = temp;
      strcat(result, key_str);
      strcat(result, ": ");
      // Add value
      char *val_str = value_to_string(value->hashmap.values[i]);
      int new_len = strlen(result) + strlen(val_str) + 1;
      temp = (char *)realloc(result, new_len);
      result = temp;
      strcat(result, val_str);
      free(val_str);
    }
    char *temp = (char *)realloc(result, strlen(result) + 2);
    result = temp;
    strcat(result, "}");
    free(buffer);
    return result;
  }
  case VALUE_STRUCT: {
    char *result = (char *)malloc(256);
    sprintf(result, "<struct %s>",
            value->struct_value.name ? value->struct_value.name : "anonymous");
    free(buffer);
    return result;
  }
  case VALUE_CLASS: {
    char *result = (char *)malloc(256);
    sprintf(result, "<class %s>",
            value->class_value.name ? value->class_value.name : "anonymous");
    free(buffer);
    return result;
  }
  case VALUE_OBJECT: {
    char *result = (char *)malloc(256);
    sprintf(result, "<object %s>",
            value->object_value.class_name ? value->object_value.class_name
                                           : "anonymous");
    free(buffer);
    return result;
  }
  case VALUE_EXCEPTION: {
    char *result = (char *)malloc(512);
    sprintf(result, "Exception[%s]: %s",
            value->exception.type ? value->exception.type : "Error",
            value->exception.message ? value->exception.message
                                     : "Unknown error");
    free(buffer);
    return result;
  }
  case VALUE_LIBRARY: {
    char *result = (char *)malloc(256);
    sprintf(result, "<library %s>",
            value->library.name ? value->library.name : "anonymous");
    free(buffer);
    return result;
  }
  case VALUE_PROMISE: {
    char *result = (char *)malloc(256);
    sprintf(result, "<promise %s>",
            value->promise.is_resolved ? "resolved" : "pending");
    free(buffer);
    return result;
  }
  default:
    strcpy(buffer, "unknown");
    break;
  }

  return buffer;
}
