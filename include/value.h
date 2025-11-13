#ifndef VALUE_H
#define VALUE_H

#include "platform.h"

typedef struct GC GC;
typedef struct ASTNode ASTNode;
typedef struct Environment Environment;

typedef enum {
  VALUE_NUMBER,
  VALUE_STRING,
  VALUE_BOOLEAN,
  VALUE_NULL,
  VALUE_FUNCTION,
  VALUE_NATIVE_FUNCTION,
  VALUE_ARRAY,
  VALUE_HASHMAP,
  VALUE_STRUCT,
  VALUE_CLASS,
  VALUE_OBJECT,
  VALUE_EXCEPTION,
  VALUE_LIBRARY,
  VALUE_PROMISE
} ValueType;

typedef struct Value Value;
typedef Value *(*NativeFunction)(Environment *env, Value **args, int arg_count);

struct Value {
  ValueType type;
  union {
    double number;
    char *string;
    int boolean;
    struct {
      char *name;
      ASTNode **params;
      int param_count;
      ASTNode *body;
      Environment *closure;
    } function;
    NativeFunction native_function;
    struct {
      Value **elements;
      int count;
      int capacity;
    } array;
    struct {
      char **keys;    // Hashmap keys
      Value **values; // Hashmap values
      int count;      // Number of elements
      int capacity;   // Hashmap capacity
    } hashmap;
    struct {
      char *name;
      Environment *fields;
    } struct_value;
    struct {
      char *name;
      Environment *methods; // Class methods
      ASTNode *constructor; // Constructor
      char **field_names;   // Field names
      int field_count;
    } class_value;
    struct {
      char *class_name;    // Class name
      Environment *fields; // Object fields
      Value *class_def; // Reference to class definition
    } object_value;
    struct {
      char *message;
      char *type;
    } exception;
    struct {
      char *name;       // Library name
      dll_handle_t handle;     // DLL handle
      Environment *env; // Environment with library functions
    } library;
    struct {
      int thread_id;    // Thread ID for Promise
      Value *result;    // Execution result
      int is_resolved;  // Whether execution is completed
    } promise;
  };
  int marked; // For garbage collector
};

Value *value_create_number(double number);
Value *value_create_string(const char *string);
Value *value_create_boolean(int boolean);
Value *value_create_null(void);
Value *value_create_function(char *name, ASTNode **params, int param_count,
                             ASTNode *body, Environment *closure);
Value *value_create_native_function(NativeFunction func);
Value *value_create_array(void);
Value *value_create_hashmap(void);
Value *value_create_struct(const char *name);
Value *value_create_class(const char *name);
Value *value_create_object(const char *class_name, Value *class_def);
Value *value_create_exception(const char *type, const char *message);
Value *value_create_library(const char *name, dll_handle_t handle);
Value *value_create_promise(int thread_id);
Value *value_copy(Value *value);
void value_destroy(Value *value);
char *value_to_string(Value *value);
void value_set_gc(GC *gc); // Set GC for object registration

#endif
