#include "../include/interpreter.h"
#include "../include/ast.h"
#include "../include/colors.h"
#include "../include/gc.h"
#include "../include/lexer.h"
#include "../include/parser.h"
#include "../include/token.h"
#include "../include/platform.h"
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Forward declarations
static char *get_line_from_source(const char *source, int line_num);
static void print_error_from_node(Interpreter *interpreter, ASTNode *node,
                                  const char *format, ...);

Environment *environment_create(Environment *parent) {
  Environment *env = (Environment *)calloc(1, sizeof(Environment));
  env->parent = parent;
  env->capacity =
      16; // Increase initial capacity for better performance
  env->count = 0;
  env->keys = (char **)calloc(env->capacity, sizeof(char *));
  env->values = (Value **)calloc(env->capacity, sizeof(Value *));
  return env;
}

void environment_destroy(Environment *env) {
  if (!env)
    return;

  for (int i = 0; i < env->count; i++) {
    if (env->keys[i])
      free(env->keys[i]);
    // Values are managed by GC, don't destroy them here
    // if (env->values[i]) value_destroy(env->values[i]);
  }

  free(env->keys);
  free(env->values);
  free(env);
}

void environment_define(Environment *env, const char *name, Value *value) {
  // Check if already exists (optimized search)
  for (int i = 0; i < env->count; i++) {
    if (env->keys[i] && strcmp(env->keys[i], name) == 0) {
      // Old value will be removed by GC if there are no references to it
      env->values[i] = value;
      return;
    }
  }

  // Add new
  if (env->count >= env->capacity) {
    env->capacity *= 2;
    env->keys = (char **)realloc(env->keys, sizeof(char *) * env->capacity);
    env->values =
        (Value **)realloc(env->values, sizeof(Value *) * env->capacity);
  }

  env->keys[env->count] = (char *)malloc(strlen(name) + 1);
  strcpy(env->keys[env->count], name);
  env->values[env->count] = value;
  env->count++;
}

Value *environment_get(Environment *env, const char *name) {
  Environment *current = env;
  while (current) {
    // Optimized search - check only existing keys
    for (int i = 0; i < current->count; i++) {
      if (current->keys[i] && strcmp(current->keys[i], name) == 0) {
        return current->values[i];
      }
    }
    current = current->parent;
  }
  return NULL;
}

void environment_assign(Environment *env, const char *name, Value *value) {
  Environment *current = env;
  while (current) {
    for (int i = 0; i < current->count; i++) {
      if (strcmp(current->keys[i], name) == 0) {
        // Old value will be removed by GC if there are no references to it
        // value_destroy(current->values[i]);
        current->values[i] = value;
        return;
      }
    }
    current = current->parent;
  }
  // If not found, define in current scope
  environment_define(env, name, value);
}

static Value *evaluate_expression(Interpreter *interpreter, ASTNode *node);
static void execute_statement(Interpreter *interpreter, ASTNode *node);

static int is_truthy(Value *value) {
  if (!value || value->type == VALUE_NULL)
    return 0;
  if (value->type == VALUE_BOOLEAN)
    return value->boolean;
  if (value->type == VALUE_NUMBER)
    return value->number != 0.0;
  return 1;
}

static Value *evaluate_binary_op(Interpreter *interpreter, ASTNode *node) {
  Value *left = evaluate_expression(interpreter, node->binary.left);
  Value *right = evaluate_expression(interpreter, node->binary.right);

  if (!left || !right) {
    if (left)
      value_destroy(left);
    if (right)
      value_destroy(right);
    return NULL;
  }

  Value *result = NULL;

  switch (node->binary.op) {
  case TOKEN_PLUS:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_number(left->number + right->number);
    } else if (left->type == VALUE_STRING || right->type == VALUE_STRING) {
      char *left_str = value_to_string(left);
      char *right_str = value_to_string(right);
      char *combined = (char *)malloc(strlen(left_str) + strlen(right_str) + 1);
      strcpy(combined, left_str);
      strcat(combined, right_str);
      result = value_create_string(combined);
      free(left_str);
      free(right_str);
      free(combined);
    }
    break;

  case TOKEN_MINUS:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_number(left->number - right->number);
    }
    break;

  case TOKEN_MULTIPLY:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_number(left->number * right->number);
    }
    break;

  case TOKEN_DIVIDE:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      if (right->number == 0.0) {
        print_error_from_node(interpreter, node, "Division by zero");
      } else {
        result = value_create_number(left->number / right->number);
      }
    }
    break;

  case TOKEN_MODULO:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_number(fmod(left->number, right->number));
    }
    break;

  case TOKEN_EQUAL:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_boolean(left->number == right->number);
    } else if (left->type == VALUE_STRING && right->type == VALUE_STRING) {
      result = value_create_boolean(strcmp(left->string, right->string) == 0);
    } else {
      result = value_create_boolean(0);
    }
    break;

  case TOKEN_NOT_EQUAL:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_boolean(left->number != right->number);
    } else if (left->type == VALUE_STRING && right->type == VALUE_STRING) {
      result = value_create_boolean(strcmp(left->string, right->string) != 0);
    } else {
      result = value_create_boolean(1);
    }
    break;

  case TOKEN_LESS:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_boolean(left->number < right->number);
    }
    break;

  case TOKEN_LESS_EQUAL:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_boolean(left->number <= right->number);
    }
    break;

  case TOKEN_GREATER:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_boolean(left->number > right->number);
    }
    break;

  case TOKEN_GREATER_EQUAL:
    if (left->type == VALUE_NUMBER && right->type == VALUE_NUMBER) {
      result = value_create_boolean(left->number >= right->number);
    }
    break;

  case TOKEN_AND:
    result = value_create_boolean(is_truthy(left) && is_truthy(right));
    break;

  case TOKEN_OR:
    result = value_create_boolean(is_truthy(left) || is_truthy(right));
    break;

  default:
    break;
  }

  value_destroy(left);
  value_destroy(right);

  if (!result) {
    result = value_create_null();
  }

  return result;
}

static Value *evaluate_unary_op(Interpreter *interpreter, ASTNode *node) {
  Value *operand = evaluate_expression(interpreter, node->unary.operand);
  if (!operand)
    return NULL;

  Value *result = NULL;

  switch (node->unary.op) {
  case TOKEN_MINUS:
    if (operand->type == VALUE_NUMBER) {
      result = value_create_number(-operand->number);
    }
    break;

  case TOKEN_NOT:
    result = value_create_boolean(!is_truthy(operand));
    break;

  default:
    break;
  }

  value_destroy(operand);

  if (!result) {
    result = value_create_null();
  }

  return result;
}

static Value *evaluate_call(Interpreter *interpreter, ASTNode *node) {
  // Check if this is a method call through AST_MEMBER_ACCESS (obj.method())
  // If expr in call was AST_MEMBER_ACCESS, need to process it separately
  // But in current implementation call.name already contains "obj.method"

  if (!node->call.name) {
    print_error_from_node(interpreter, node, "Function name is null");
    return value_create_null();
  }

  // Check if this is a method call on an array or object (e.g., arr.add(value)
  // or obj.method() or this.engine.start()) The name will be like "arr.add" or 
  // "obj.method" or "this.engine.start" where we need to resolve the object first
  char *dot_pos = strchr(node->call.name, '.');
  if (dot_pos) {
    // This is a method call - find the last dot to separate object path from method name
    char *last_dot = dot_pos;
    char *next_dot = strchr(dot_pos + 1, '.');
    while (next_dot) {
      last_dot = next_dot;
      next_dot = strchr(next_dot + 1, '.');
    }
    
    // last_dot now points to the last dot before the method name
    int obj_path_len = last_dot - node->call.name;
    char *obj_path = (char *)malloc(obj_path_len + 1);
    strncpy(obj_path, node->call.name, obj_path_len);
    obj_path[obj_path_len] = '\0';
    const char *method_name = last_dot + 1;

    // Resolve object path (e.g., "this.engine" -> evaluate this.engine)
    // For simple cases like "obj", just get from environment
    // For nested cases like "this.engine", we need to evaluate the path
    Value *object = NULL;
    
    // Try simple variable lookup first
    if (strchr(obj_path, '.') == NULL) {
      // Simple variable name
      object = environment_get(interpreter->current, obj_path);
    if (!object) {
        object = environment_get(interpreter->globals, obj_path);
      }
    } else {
      // Nested member access - need to evaluate it
      // Parse the path and evaluate it
      // For now, handle simple cases: find the first identifier and then access members
      char *first_dot = strchr(obj_path, '.');
      if (first_dot) {
        int var_name_len = first_dot - obj_path;
        char *var_name = (char *)malloc(var_name_len + 1);
        strncpy(var_name, obj_path, var_name_len);
        var_name[var_name_len] = '\0';
        
        // Special handling for "this"
        Value *base = NULL;
        if (strcmp(var_name, "this") == 0) {
          base = environment_get(interpreter->current, "this");
        } else {
          base = environment_get(interpreter->current, var_name);
          if (!base) {
            base = environment_get(interpreter->globals, var_name);
          }
        }
        free(var_name);
        
        if (base) {
          // Now access nested members
          const char *remaining_path = first_dot + 1;
          object = base;
          
          // Process remaining path (e.g., "engine" from "this.engine")
          char *path_copy = (char *)malloc(strlen(remaining_path) + 1);
          strcpy(path_copy, remaining_path);
          char *member = strtok(path_copy, ".");
          
          while (member && object) {
            if (object->type == VALUE_OBJECT) {
              Value *field = environment_get(object->object_value.fields, member);
              if (field) {
                object = field;
              } else {
                object = NULL;
                break;
              }
            } else if (object->type == VALUE_STRUCT) {
              Value *field = environment_get(object->struct_value.fields, member);
              if (field) {
                object = field;
              } else {
                object = NULL;
                break;
              }
            } else {
              object = NULL;
              break;
            }
            member = strtok(NULL, ".");
          }
          free(path_copy);
        }
      }
    }
    
    free(obj_path);

    if (object && object->type == VALUE_OBJECT) {
      // Call object method
      if (!object->object_value.class_def) {
        print_error_from_node(interpreter, node,
                              "Object has no class definition");
        return value_create_null();
      }

      Value *method = environment_get(
          object->object_value.class_def->class_value.methods, method_name);
      if (!method || method->type != VALUE_FUNCTION) {
        print_error_from_node(interpreter, node,
                              "Method '%s' not found in class '%s'",
                              method_name, object->object_value.class_name);
        return value_create_null();
      }

      // Create environment for method with this
      // Use the object directly, not a copy, so changes to this are reflected in the object
      Environment *method_env = environment_create(interpreter->current);
      Value *this_value = object; // Use object directly, not a copy
      environment_define(method_env, "this", this_value);

      // Check argument count
      if (node->call.arg_count != method->function.param_count) {
        print_error_from_node(
            interpreter, node, "Expected %d arguments for method '%s', got %d",
            method->function.param_count, method_name, node->call.arg_count);
        environment_destroy(method_env);
        return value_create_null();
      }

      // Pass arguments to method
      for (int i = 0;
           i < node->call.arg_count && i < method->function.param_count; i++) {
        Value *arg_value = evaluate_expression(interpreter, node->call.args[i]);
        if (method->function.params && method->function.params[i] &&
            method->function.params[i]->type == AST_IDENTIFIER) {
          environment_define(
              method_env, method->function.params[i]->literal.identifier_value,
              arg_value);
        } else {
          value_destroy(arg_value);
        }
      }

      Environment *previous = interpreter->current;
      interpreter->current = method_env;

      // Initialize return value
      Value *result = value_create_null();
      Value *return_marker = value_create_boolean(0);
      environment_define(method_env, "__return__", result);
      environment_define(method_env, "__has_return__", return_marker);

      // Execute method
      execute_statement(interpreter, method->function.body);

      // Check if there was a return statement
      Value *has_return = environment_get(method_env, "__has_return__");
      if (has_return && has_return->boolean) {
        Value *return_value = environment_get(method_env, "__return__");
        if (return_value) {
          value_destroy(result);
          result = value_copy(return_value);
        }
      }

      interpreter->current = previous;
      environment_destroy(method_env);

      return result;
    } else if (object && object->type == VALUE_ARRAY) {
      // Array method call
      if (strcmp(method_name, "add") == 0 || strcmp(method_name, "push") == 0) {
        if (node->call.arg_count != 1) {
          print_error_from_node(interpreter, node,
                                "Array.add() expects 1 argument");
          return value_create_null();
        }
        Value *element = evaluate_expression(interpreter, node->call.args[0]);
        // Add element to array
        if (object->array.count >= object->array.capacity) {
          int new_capacity =
              object->array.capacity == 0 ? 4 : object->array.capacity * 2;
          object->array.elements = (Value **)realloc(
              object->array.elements, sizeof(Value *) * new_capacity);
          object->array.capacity = new_capacity;
        }
        object->array.elements[object->array.count++] = element;
        return value_create_null(); // Return null for void methods
      } else if (strcmp(method_name, "get") == 0) {
        if (node->call.arg_count != 1) {
          print_error_from_node(interpreter, node,
                                "Array.get() expects 1 argument");
          return value_create_null();
        }
        Value *index_val = evaluate_expression(interpreter, node->call.args[0]);
        if (index_val->type != VALUE_NUMBER) {
          print_error_from_node(interpreter, node,
                                "Array index must be a number");
          value_destroy(index_val);
          return value_create_null();
        }
        int index = (int)index_val->number;
        value_destroy(index_val);
        if (index < 0 || index >= object->array.count) {
          print_error_from_node(interpreter, node, "Array index out of bounds");
          return value_create_null();
        }
        return value_copy(object->array.elements[index]);
      } else if (strcmp(method_name, "set") == 0) {
        if (node->call.arg_count != 2) {
          print_error_from_node(interpreter, node,
                                "Array.set() expects 2 arguments");
          return value_create_null();
        }
        Value *index_val = evaluate_expression(interpreter, node->call.args[0]);
        if (index_val->type != VALUE_NUMBER) {
          print_error_from_node(interpreter, node,
                                "Array index must be a number");
          value_destroy(index_val);
          return value_create_null();
        }
        int index = (int)index_val->number;
        value_destroy(index_val);
        if (index < 0 || index >= object->array.count) {
          print_error_from_node(interpreter, node, "Array index out of bounds");
          return value_create_null();
        }
        Value *element = evaluate_expression(interpreter, node->call.args[1]);
        if (object->array.elements[index]) {
          value_destroy(object->array.elements[index]);
        }
        object->array.elements[index] = element;
        return value_create_null();
      } else if (strcmp(method_name, "remove") == 0) {
        if (node->call.arg_count != 1) {
          print_error_from_node(interpreter, node,
                                "Array.remove() expects 1 argument");
          return value_create_null();
        }
        Value *index_val = evaluate_expression(interpreter, node->call.args[0]);
        if (index_val->type != VALUE_NUMBER) {
          print_error_from_node(interpreter, node,
                                "Array index must be a number");
          value_destroy(index_val);
          return value_create_null();
        }
        int index = (int)index_val->number;
        value_destroy(index_val);
        if (index < 0 || index >= object->array.count) {
          print_error_from_node(interpreter, node, "Array index out of bounds");
          return value_create_null();
        }
        // Remove element by shifting
        if (object->array.elements[index]) {
          value_destroy(object->array.elements[index]);
        }
        for (int i = index; i < object->array.count - 1; i++) {
          object->array.elements[i] = object->array.elements[i + 1];
        }
        object->array.count--;
        return value_create_null();
      } else {
        print_error_from_node(interpreter, node, "Unknown array method '%s'",
                              method_name);
        return value_create_null();
      }
    } else if (object && object->type == VALUE_HASHMAP) {
      // Hashmap method call
      if (strcmp(method_name, "get") == 0) {
        if (node->call.arg_count != 1) {
          print_error_from_node(interpreter, node,
                                "Hashmap.get() expects 1 argument");
          return value_create_null();
        }
        Value *key_val = evaluate_expression(interpreter, node->call.args[0]);
        char *key_str = value_to_string(key_val);
        value_destroy(key_val);

        // Search key in hashmap
        Value *result = value_create_null();
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.keys[i] &&
              strcmp(object->hashmap.keys[i], key_str) == 0) {
            value_destroy(result);
            result = value_copy(object->hashmap.values[i]);
            break;
          }
        }
        free(key_str);
        return result;
      } else if (strcmp(method_name, "set") == 0) {
        if (node->call.arg_count != 2) {
          print_error_from_node(interpreter, node,
                                "Hashmap.set() expects 2 arguments");
          return value_create_null();
        }
        Value *key_val = evaluate_expression(interpreter, node->call.args[0]);
        Value *value = evaluate_expression(interpreter, node->call.args[1]);
        char *key_str = value_to_string(key_val);
        value_destroy(key_val);

        // Search key in hashmap
        int found = 0;
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.keys[i] &&
              strcmp(object->hashmap.keys[i], key_str) == 0) {
            // Key found, update value
            if (object->hashmap.values[i]) {
              value_destroy(object->hashmap.values[i]);
            }
            object->hashmap.values[i] = value;
            found = 1;
            break;
          }
        }

        if (!found) {
          // Key not found, add new pair
          if (object->hashmap.count >= object->hashmap.capacity) {
            int new_capacity = object->hashmap.capacity == 0
                                   ? 4
                                   : object->hashmap.capacity * 2;
            object->hashmap.keys = (char **)realloc(
                object->hashmap.keys, sizeof(char *) * new_capacity);
            object->hashmap.values = (Value **)realloc(
                object->hashmap.values, sizeof(Value *) * new_capacity);
            object->hashmap.capacity = new_capacity;
          }
          object->hashmap.keys[object->hashmap.count] =
              (char *)malloc(strlen(key_str) + 1);
          strcpy(object->hashmap.keys[object->hashmap.count], key_str);
          object->hashmap.values[object->hashmap.count] = value;
          object->hashmap.count++;
        }

        free(key_str);
        return value_create_null();
      } else if (strcmp(method_name, "remove") == 0) {
        if (node->call.arg_count != 1) {
          print_error_from_node(interpreter, node,
                                "Hashmap.remove() expects 1 argument");
          return value_create_null();
        }
        Value *key_val = evaluate_expression(interpreter, node->call.args[0]);
        char *key_str = value_to_string(key_val);
        value_destroy(key_val);

        // Search and remove key
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.keys[i] &&
              strcmp(object->hashmap.keys[i], key_str) == 0) {
            // Remove key-value pair
            free(object->hashmap.keys[i]);
            if (object->hashmap.values[i]) {
              value_destroy(object->hashmap.values[i]);
            }
            // Shift remaining elements
            for (int j = i; j < object->hashmap.count - 1; j++) {
              object->hashmap.keys[j] = object->hashmap.keys[j + 1];
              object->hashmap.values[j] = object->hashmap.values[j + 1];
            }
            object->hashmap.count--;
            break;
          }
        }
        free(key_str);
        return value_create_null();
      } else if (strcmp(method_name, "has") == 0 ||
                 strcmp(method_name, "contains") == 0) {
        if (node->call.arg_count != 1) {
          print_error_from_node(interpreter, node,
                                "Hashmap.has()/contains() expects 1 argument");
          return value_create_null();
        }
        Value *key_val = evaluate_expression(interpreter, node->call.args[0]);
        char *key_str = value_to_string(key_val);
        value_destroy(key_val);

        // Search key in hashmap
        int found = 0;
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.keys[i] &&
              strcmp(object->hashmap.keys[i], key_str) == 0) {
            found = 1;
            break;
          }
        }
        free(key_str);
        return value_create_boolean(found);
      } else if (strcmp(method_name, "keys") == 0) {
        if (node->call.arg_count != 0) {
          print_error_from_node(interpreter, node,
                                "Hashmap.keys() expects 0 arguments");
          return value_create_null();
        }
        // Return array of keys
        Value *keys_array = value_create_array();
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.keys[i]) {
            Value *key_value = value_create_string(object->hashmap.keys[i]);
            if (keys_array->array.count >= keys_array->array.capacity) {
              int new_capacity = keys_array->array.capacity == 0
                                     ? 4
                                     : keys_array->array.capacity * 2;
              keys_array->array.elements = (Value **)realloc(
                  keys_array->array.elements, sizeof(Value *) * new_capacity);
              keys_array->array.capacity = new_capacity;
            }
            keys_array->array.elements[keys_array->array.count++] = key_value;
          }
        }
        return keys_array;
      } else if (strcmp(method_name, "values") == 0) {
        if (node->call.arg_count != 0) {
          print_error_from_node(interpreter, node,
                                "Hashmap.values() expects 0 arguments");
          return value_create_null();
        }
        // Return array of values
        Value *values_array = value_create_array();
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.values[i]) {
            Value *val_copy = value_copy(object->hashmap.values[i]);
            if (values_array->array.count >= values_array->array.capacity) {
              int new_capacity = values_array->array.capacity == 0
                                     ? 4
                                     : values_array->array.capacity * 2;
              values_array->array.elements = (Value **)realloc(
                  values_array->array.elements, sizeof(Value *) * new_capacity);
              values_array->array.capacity = new_capacity;
            }
            values_array->array.elements[values_array->array.count++] =
                val_copy;
          }
        }
        return values_array;
      } else {
        print_error_from_node(interpreter, node, "Unknown hashmap method '%s'",
                              method_name);
        return value_create_null();
      }
    }
  }

  // Check if this is a class constructor call (name matches class name)
  Value *class_def = environment_get(interpreter->globals, node->call.name);
  if (class_def && class_def->type == VALUE_CLASS) {
    // Create object through constructor
    Value *object = value_create_object(class_def->class_value.name, class_def);

    // Initialize fields with default values
    for (int i = 0; i < class_def->class_value.field_count; i++) {
      environment_define(object->object_value.fields,
                         class_def->class_value.field_names[i],
                         value_create_null());
    }

    // Call constructor if it exists
    if (class_def->class_value.constructor) {
      ASTNode *constructor = class_def->class_value.constructor;

      // Create environment for constructor with this
      // Use the object directly, not a copy, so changes to this are reflected in the object
      Environment *constructor_env = environment_create(interpreter->current);
      Value *this_value = object; // Use object directly, not a copy
      environment_define(constructor_env, "this", this_value);

      // Check argument count
      if (node->call.arg_count != constructor->function.param_count) {
        print_error_from_node(
            interpreter, node, "Expected %d arguments for constructor, got %d",
            constructor->function.param_count, node->call.arg_count);
        value_destroy(object);
        environment_destroy(constructor_env);
        return value_create_null();
      }

      // Pass arguments to constructor
      for (int i = 0;
           i < node->call.arg_count && i < constructor->function.param_count;
           i++) {
        Value *arg_value = evaluate_expression(interpreter, node->call.args[i]);
        if (constructor->function.params && constructor->function.params[i] &&
            constructor->function.params[i]->type == AST_IDENTIFIER) {
          environment_define(
              constructor_env,
              constructor->function.params[i]->literal.identifier_value,
              arg_value);
        } else {
          value_destroy(arg_value);
        }
      }

      Environment *previous = interpreter->current;
      interpreter->current = constructor_env;

      // Execute constructor
      execute_statement(interpreter, constructor->function.body);

      interpreter->current = previous;
      environment_destroy(constructor_env);
    }

    return object;
  }

  // First try to find function directly (for std.*, thread.*, etc.)
  Value *callee = environment_get(interpreter->current, node->call.name);
  if (!callee) {
    callee = environment_get(interpreter->globals, node->call.name);
  }
  
  // If not found, check if this is a library function call (lib.FunctionName)?
  if (!callee) {
    const char *dot = strchr(node->call.name, '.');
    if (dot) {
      // This could be a library function call
      int lib_name_len = dot - node->call.name;
      char *lib_name = (char *)malloc(lib_name_len + 1);
      strncpy(lib_name, node->call.name, lib_name_len);
      lib_name[lib_name_len] = '\0';
      
      const char *func_name = dot + 1;
      
      // Search for library
      Value *lib = environment_get(interpreter->current, lib_name);
      if (!lib) {
        lib = environment_get(interpreter->globals, lib_name);
      }
      
      if (lib && lib->type == VALUE_LIBRARY) {
    
        // Use dll_symbol for finding function
        void *func_ptr = dll_symbol(lib->library.handle, func_name);
        if (!func_ptr) {
          print_error_from_node(interpreter, node, "Function '%s' not found in library '%s'",
                                func_name, lib_name);
          free(lib_name);
          return value_create_null();
        }
        
        free(lib_name);
        
        // Evaluate arguments
        Value **args = (Value **)malloc(sizeof(Value *) * node->call.arg_count);
        for (int i = 0; i < node->call.arg_count; i++) {
          args[i] = evaluate_expression(interpreter, node->call.args[i]);
        }
        
        // TEMPORARY: simple call for functions without parameters
        // TODO: implement proper FFI with type consideration
        if (node->call.arg_count == 0) {
          void (*func)() = func_ptr;
          func();
        } else if (node->call.arg_count == 3) {
          // For InitWindow(int, int, const char*)
          int arg0 = (int)args[0]->number;
          int arg1 = (int)args[1]->number;
          const char *arg2 = args[2]->string;
          void (*func)(int, int, const char*) = func_ptr;
          func(arg0, arg1, arg2);
        }
        
        for (int i = 0; i < node->call.arg_count; i++) {
          value_destroy(args[i]);
        }
        free(args);
        
        return value_create_null();
      }
      
      free(lib_name);
    }
  }

  if (!callee) {
    const char *func_name = node->call.name;
    if (!func_name || strlen(func_name) == 0) {
      func_name = "<unknown>";
    }
    print_error_from_node(interpreter, node, "Function '%s' not found",
                          func_name);
    return value_create_null();
  }

  if (callee->type == VALUE_NATIVE_FUNCTION) {
    Value **args = (Value **)malloc(sizeof(Value *) * node->call.arg_count);
    for (int i = 0; i < node->call.arg_count; i++) {
      args[i] = evaluate_expression(interpreter, node->call.args[i]);
    }

    // For functions from libraries need to pass function name through environment
    // Check if function is in the list of registered functions
    const char *func_name = NULL;
    for (int i = 0; i < interpreter->lib_functions.count; i++) {
      if (strcmp(interpreter->lib_functions.script_names[i], node->call.name) ==
          0) {
        func_name = interpreter->lib_functions.func_names[i];
        break;
      }
    }

    // If this is a function from library, create temporary environment with function
    // name and pointer
    Environment *call_env = interpreter->current;
    if (func_name) {
      call_env = environment_create(interpreter->current);
      environment_define(call_env, "__lib_func_name__",
                         value_create_string(func_name));
      // Find pointer to function
      void *func_ptr = NULL;
      for (int i = 0; i < interpreter->lib_functions.count; i++) {
        if (strcmp(interpreter->lib_functions.script_names[i],
                   node->call.name) == 0) {
          func_ptr = interpreter->lib_functions.func_ptrs[i];
          break;
        }
      }
      if (func_ptr) {
        environment_define(call_env, "__lib_func_ptr__",
                           value_create_number((double)(uintptr_t)func_ptr));
      }
    }

    Value *result =
        callee->native_function(call_env, args, node->call.arg_count);

    if (func_name && call_env != interpreter->current) {
      environment_destroy(call_env);
    }

    for (int i = 0; i < node->call.arg_count; i++) {
      value_destroy(args[i]);
    }
    free(args);

    return result;
  } else if (callee->type == VALUE_FUNCTION) {
    if (!callee->function.body) {
      print_error_from_node(interpreter, node, "Function body is null");
      return value_create_null();
    }

    // Create closure environment
    // If closure is NULL, use globals
    Environment *closure_env = callee->function.closure;
    if (!closure_env) {
      closure_env = interpreter->globals;
    }
    Environment *closure = environment_create(closure_env);

    if (node->call.arg_count != callee->function.param_count) {
      print_error_from_node(interpreter, node, "Expected %d arguments, got %d",
                            callee->function.param_count, node->call.arg_count);
      environment_destroy(closure);
      return value_create_null();
    }

    for (int i = 0;
         i < node->call.arg_count && i < callee->function.param_count; i++) {
      Value *arg_value = evaluate_expression(interpreter, node->call.args[i]);
      if (callee->function.params && callee->function.params[i] &&
          callee->function.params[i]->type == AST_IDENTIFIER) {
        environment_define(closure,
                           callee->function.params[i]->literal.identifier_value,
                           arg_value);
      } else {
        value_destroy(arg_value);
      }
    }

    Environment *previous = interpreter->current;
    interpreter->current = closure;

    // Initialize return value as null
    // Use special marker to distinguish explicit return from absence
    // return
    Value *result = value_create_null();
    Value *return_marker = value_create_boolean(
        0); // Marker: false = no return, true = is return
    environment_define(closure, "__return__", result);
    environment_define(closure, "__has_return__", return_marker);

    execute_statement(interpreter, callee->function.body);

    // Check if there was a return statement
    Value *has_return = environment_get(closure, "__has_return__");
    if (has_return && has_return->boolean) {
      // There was a return statement, get return value
      Value *return_value = environment_get(closure, "__return__");
      if (return_value) {
        value_destroy(result);
        result = value_copy(return_value);
      }
    }
    // If return was not, result remains null

    // If exception was thrown, propagate it further
    // (exception is already set in interpreter->current_exception)

    interpreter->current = previous;
    environment_destroy(closure);

    return result;
  } else {
    print_error_from_node(interpreter, node, "'%s' is not callable",
                          node->call.name);
    return value_create_null();
  }
}

static Value *evaluate_expression(Interpreter *interpreter, ASTNode *node) {
  if (!node) {
    return value_create_null();
  }

  switch (node->type) {
  case AST_NUMBER:
    return value_create_number(node->literal.number_value);

  case AST_FSTRING: {
    // Format f-string: replace {var} with variable values
    char *fstring = node->literal.string_value;
    char *result = (char *)malloc(1);
    result[0] = '\0';
    size_t result_size = 1;
    size_t result_len = 0;

    const char *p = fstring;
    while (*p) {
      if (*p == '{' && *(p + 1) != '{') {
        // Found start of expression {var}
        const char *expr_start = p + 1;
        const char *expr_end = strchr(expr_start, '}');
        if (expr_end) {
          // Extract variable/expression name
          size_t expr_len = expr_end - expr_start;
          char *expr_name = (char *)malloc(expr_len + 1);
          strncpy(expr_name, expr_start, expr_len);
          expr_name[expr_len] = '\0';

          // Get variable value from environment
          Value *var_value = environment_get(interpreter->current, expr_name);
          if (!var_value) {
            var_value = environment_get(interpreter->globals, expr_name);
          }

          if (var_value) {
            char *var_str = value_to_string(var_value);
            size_t var_str_len = strlen(var_str);

            // Expand result buffer
            while (result_len + var_str_len + 1 >= result_size) {
              result_size *= 2;
              result = (char *)realloc(result, result_size);
            }

            strcat(result, var_str);
            result_len += var_str_len;
            free(var_str);
          } else {
            // Variable not found, leave as is
            size_t expr_full_len = expr_end - p + 1;
            while (result_len + expr_full_len + 1 >= result_size) {
              result_size *= 2;
              result = (char *)realloc(result, result_size);
            }
            strncat(result, p, expr_full_len);
            result_len += expr_full_len;
          }

          free(expr_name);
          p = expr_end + 1;
          continue;
        }
      } else if (*p == '{' && *(p + 1) == '{') {
        // Escaped curly brace {{
        while (result_len + 2 >= result_size) {
          result_size *= 2;
          result = (char *)realloc(result, result_size);
        }
        strcat(result, "{");
        result_len += 1;
        p += 2;
        continue;
      } else if (*p == '}' && *(p + 1) == '}') {
        // Escaped curly brace }}
        while (result_len + 2 >= result_size) {
          result_size *= 2;
          result = (char *)realloc(result, result_size);
        }
        strcat(result, "}");
        result_len += 1;
        p += 2;
        continue;
      }

      // Regular character
      while (result_len + 2 >= result_size) {
        result_size *= 2;
        result = (char *)realloc(result, result_size);
      }
      size_t to_copy = 1;
      strncat(result, p, to_copy);
      result_len += to_copy;
      p++;
    }

    Value *result_value = value_create_string(result);
    free(result);
    return result_value;
  }
  case AST_STRING:
    return value_create_string(node->literal.string_value);

  case AST_IDENTIFIER: {
    // Special case: if identifier is "this", return a copy that shares the same fields
    // Actually, we need to return the object directly for member access to work
    // But we need to be careful about memory management
    if (strcmp(node->literal.identifier_value, "this") == 0) {
    Value *this_value = environment_get(interpreter->current, "this");
      if (this_value) {
        // Return the object directly - it's owned by the environment, not by us
        // We need to increment a reference count or mark it as not to be destroyed
        // For now, just return it and hope the caller doesn't destroy it
        // Actually, we should return a copy but share the fields environment
        // The simplest solution: return value_copy which creates a deep copy
        // But that won't work for field assignment
        // Better: return the object directly and mark it somehow
        // Actually, the best solution is to return it directly and not destroy it
        return this_value;
      }
      print_error_from_node(interpreter, node, "'this' is not available in this context");
      return value_create_null();
    }

    // Regular variable search (first in current environment, then in global)
    // This allows constructor parameters to shadow object fields
    Value *value =
        environment_get(interpreter->current, node->literal.identifier_value);
    if (!value) {
      // Check in global environment
      value =
          environment_get(interpreter->globals, node->literal.identifier_value);
    }
    
    // If variable not found, check object field through this
    if (!value) {
      Value *this_value = environment_get(interpreter->current, "this");
      if (this_value && this_value->type == VALUE_OBJECT) {
        // Try to get object field
        Value *field = environment_get(this_value->object_value.fields,
                            node->literal.identifier_value);
        if (field) {
          return value_copy(field);
        }
      }
    }
    if (!value) {
      const char *var_name = node->literal.identifier_value;
      if (!var_name || strlen(var_name) == 0) {
        var_name = "<unknown>";
      }
      print_error_from_node(interpreter, node, "Undefined variable '%s'",
                            var_name);
      return value_create_null();
    }
    // Return a copy to avoid double-free issues
    return value_copy(value);
  }

  case AST_BINARY_OP:
    return evaluate_binary_op(interpreter, node);

  case AST_UNARY_OP:
    return evaluate_unary_op(interpreter, node);

  case AST_CALL:
    return evaluate_call(interpreter, node);

  case AST_ARRAY_LITERAL: {
    Value *array = value_create_array();
    for (int i = 0; i < node->array_literal.element_count; i++) {
      Value *element =
          evaluate_expression(interpreter, node->array_literal.elements[i]);
      // Add element to array
      if (array->array.count >= array->array.capacity) {
        int new_capacity =
            array->array.capacity == 0 ? 4 : array->array.capacity * 2;
        array->array.elements = (Value **)realloc(
            array->array.elements, sizeof(Value *) * new_capacity);
        array->array.capacity = new_capacity;
      }
      array->array.elements[array->array.count++] = element;
    }
    return array;
  }

  case AST_HASHMAP_LITERAL: {
    Value *hashmap = value_create_hashmap();
    for (int i = 0; i < node->hashmap_literal.pair_count; i++) {
      char *key = node->hashmap_literal.keys[i];
      ASTNode *value_node = node->hashmap_literal.values[i];
      Value *value = evaluate_expression(interpreter, value_node);

      // Add key-value pair
      if (hashmap->hashmap.count >= hashmap->hashmap.capacity) {
        int new_capacity =
            hashmap->hashmap.capacity == 0 ? 4 : hashmap->hashmap.capacity * 2;
        hashmap->hashmap.keys = (char **)realloc(hashmap->hashmap.keys,
                                                 sizeof(char *) * new_capacity);
        hashmap->hashmap.values = (Value **)realloc(
            hashmap->hashmap.values, sizeof(Value *) * new_capacity);
        hashmap->hashmap.capacity = new_capacity;
      }

      // Copy key
      hashmap->hashmap.keys[hashmap->hashmap.count] =
          (char *)malloc(strlen(key) + 1);
      strcpy(hashmap->hashmap.keys[hashmap->hashmap.count], key);
      hashmap->hashmap.values[hashmap->hashmap.count] = value;
      hashmap->hashmap.count++;
    }
    return hashmap;
  }

  case AST_ARRAY_ACCESS: {
    Value *container_val =
        evaluate_expression(interpreter, node->array_access.array);

    // Check if this is array or hashmap
    if (container_val->type == VALUE_ARRAY) {
      // Array access
      Value *index_val =
          evaluate_expression(interpreter, node->array_access.index);
      if (index_val->type != VALUE_NUMBER) {
        print_error_from_node(interpreter, node,
                              "Array index must be a number");
        value_destroy(container_val);
        value_destroy(index_val);
        return value_create_null();
      }
      int index = (int)index_val->number;
      value_destroy(index_val);
      if (index < 0 || index >= container_val->array.count) {
        print_error_from_node(interpreter, node, "Array index out of bounds");
        value_destroy(container_val);
        return value_create_null();
      }
      Value *result = value_copy(container_val->array.elements[index]);
      value_destroy(container_val);
      return result;
    } else if (container_val->type == VALUE_HASHMAP) {
      // Hashmap access
      Value *key_val =
          evaluate_expression(interpreter, node->array_access.index);
      char *key_str = value_to_string(key_val);
      value_destroy(key_val);

        // Search key in hashmap
      Value *result = value_create_null();
      for (int i = 0; i < container_val->hashmap.count; i++) {
        if (container_val->hashmap.keys[i] &&
            strcmp(container_val->hashmap.keys[i], key_str) == 0) {
          value_destroy(result);
          result = value_copy(container_val->hashmap.values[i]);
          break;
        }
      }

      free(key_str);
      value_destroy(container_val);
      return result;
    } else {
      print_error_from_node(interpreter, node,
                            "Cannot index non-array/non-hashmap value");
      value_destroy(container_val);
      return value_create_null();
    }
  }

  case AST_STRUCT_INSTANCE: {
    // Get struct definition from environment
    Value *struct_def = environment_get(interpreter->globals,
                                        node->struct_instance.struct_name);
    if (!struct_def || struct_def->type != VALUE_STRUCT) {
      const char *struct_name = node->struct_instance.struct_name;
      if (!struct_name || strlen(struct_name) == 0) {
        struct_name = "<unknown>";
      }
      print_error_from_node(interpreter, node, "Undefined struct '%s'",
                            struct_name);
      return value_create_null();
    }
    // Create new struct instance
    Value *instance = value_create_struct(node->struct_instance.struct_name);
    // Set field values
    for (int i = 0; i < node->struct_instance.field_count; i++) {
      Value *field_value = NULL;
      if (node->struct_instance.field_values[i]) {
        field_value = evaluate_expression(
            interpreter, node->struct_instance.field_values[i]);
      } else {
        field_value = value_create_null();
      }
      environment_define(instance->struct_value.fields,
                         node->struct_instance.field_names[i], field_value);
    }
    return instance;
  }

  case AST_MEMBER_ACCESS: {
    Value *object =
        evaluate_expression(interpreter, node->member_access.object);
    if (object->type == VALUE_STRUCT) {
      Value *field = environment_get(object->struct_value.fields,
                                     node->member_access.member_name);
      value_destroy(object);
      if (!field) {
        print_error_from_node(interpreter, node, "Struct field '%s' not found",
                              node->member_access.member_name);
        return value_create_null();
      }
      return value_copy(field);
    } else if (object->type == VALUE_OBJECT) {
      // Access to object field or method
      Value *field = environment_get(object->object_value.fields,
                                     node->member_access.member_name);
      if (field) {
        // This is a field
        // Check if object is "this" - if so, don't destroy it
        Value *this_in_env = environment_get(interpreter->current, "this");
        if (this_in_env != object) {
        value_destroy(object);
        }
        return value_copy(field);
      }

      // Check if this is a method
      if (object->object_value.class_def) {
        Value *method =
            environment_get(object->object_value.class_def->class_value.methods,
                            node->member_access.member_name);
        if (method && method->type == VALUE_FUNCTION) {
          // Return object for chained calls (obj.method())
          // If this is "this", we already have a reference, so don't destroy
          Value *this_in_env = environment_get(interpreter->current, "this");
          if (this_in_env != object) {
            // Not "this", so we can destroy the evaluated object
            // But wait, we're returning it, so we shouldn't destroy it
          }
          return object;
        }
      }

      // Check if object is "this" - if so, don't destroy it
      Value *this_in_env = environment_get(interpreter->current, "this");
      if (this_in_env != object) {
      value_destroy(object);
      }
      print_error_from_node(interpreter, node,
                            "Object field/method '%s' not found",
                            node->member_access.member_name);
      return value_create_null();
    } else if (object->type == VALUE_ARRAY) {
      // Array methods
      const char *method = node->member_access.member_name;
      if (strcmp(method, "length") == 0) {
        Value *result = value_create_number(object->array.count);
        value_destroy(object);
        return result;
      } else if (strcmp(method, "add") == 0 || strcmp(method, "push") == 0) {
        // These will be handled as function calls, return the array for
        // chaining
        return object;
      } else if (strcmp(method, "get") == 0) {
        // Will be handled as function call
        return object;
      } else if (strcmp(method, "set") == 0) {
        // Will be handled as function call
        return object;
      } else if (strcmp(method, "remove") == 0) {
        // Will be handled as function call
        return object;
      } else {
        value_destroy(object);
        print_error_from_node(interpreter, node, "Unknown array method '%s'",
                              method);
        return value_create_null();
      }
    } else if (object->type == VALUE_HASHMAP) {
      // Hashmap methods and direct key access
      const char *method = node->member_access.member_name;

      // Check if this is a method or direct key access
      if (strcmp(method, "size") == 0 || strcmp(method, "length") == 0) {
        Value *result = value_create_number(object->hashmap.count);
        value_destroy(object);
        return result;
      } else if (strcmp(method, "get") == 0 || strcmp(method, "set") == 0 ||
                 strcmp(method, "remove") == 0 || strcmp(method, "has") == 0 ||
                 strcmp(method, "contains") == 0 ||
                 strcmp(method, "keys") == 0 || strcmp(method, "values") == 0) {
        // These will be handled as function calls, return the hashmap for
        // chaining
        return object;
      } else {
        // Try as direct key access (map.key)
        Value *result = value_create_null();
        for (int i = 0; i < object->hashmap.count; i++) {
          if (object->hashmap.keys[i] &&
              strcmp(object->hashmap.keys[i], method) == 0) {
            value_destroy(result);
            result = value_copy(object->hashmap.values[i]);
            break;
          }
        }
        value_destroy(object);
        return result;
      }
    } else {
      // Fallback for other types
      value_destroy(object);
      print_error_from_node(
          interpreter, node,
          "Cannot access member of non-struct/non-array/non-hashmap/non-module "
          "value");
      return value_create_null();
    }
  }

  case AST_AWAIT: {
    // Await - wait for async operation completion
    // For simplicity, just execute expression synchronously
    // In real implementation there must be task queue and event loop
    if (node->await_stmt.expression) {
      Value *result =
          evaluate_expression(interpreter, node->await_stmt.expression);
      return result;
    }
    return value_create_null();
  }

  case AST_SPAWN: {
    // Spawn - create new thread for function execution
    // Use thread.spawn from standard library
    if (node->spawn_stmt.function_call) {
      // Get function from call
      Value *callee = NULL;
      if (node->spawn_stmt.function_call->call.name) {
        callee = environment_get(interpreter->current,
                                 node->spawn_stmt.function_call->call.name);
        if (!callee) {
          callee = environment_get(interpreter->globals,
                                   node->spawn_stmt.function_call->call.name);
        }
      }

      if (callee && callee->type == VALUE_FUNCTION) {
        // Create thread through thread.spawn
        Value *spawn_func =
            environment_get(interpreter->globals, "thread.spawn");
        if (spawn_func && spawn_func->type == VALUE_NATIVE_FUNCTION) {
          // Evaluate function arguments
          int arg_count = node->spawn_stmt.function_call->call.arg_count;
          Value **args = (Value **)malloc(sizeof(Value *) * (arg_count + 1));
          args[0] = value_copy(callee);

          // Evaluate arguments
          for (int i = 0; i < arg_count; i++) {
            args[i + 1] = evaluate_expression(
                interpreter, node->spawn_stmt.function_call->call.args[i]);
          }

          // Call thread.spawn with function and arguments
          Value *thread_id = spawn_func->native_function(interpreter->current,
                                                         args, arg_count + 1);

          // Free arguments
          for (int i = 0; i <= arg_count; i++) {
            value_destroy(args[i]);
          }
          free(args);
          return thread_id;
        }
      }
    }
    return value_create_null();
  }

  default:
    return value_create_null();
  }
}

static void execute_statement(Interpreter *interpreter, ASTNode *node) {
  if (!node)
    return;

  // If there is an active exception and this is not a try block, interrupt execution
  if (interpreter->current_exception && node->type != AST_TRY) {
    return;
  }

  switch (node->type) {
  case AST_VAR_DECL: {
    Value *value = NULL;
    if (node->var_decl.value) {
      value = evaluate_expression(interpreter, node->var_decl.value);
    } else {
      value = value_create_null();
    }

    // All variables are defined in current environment
    // Access modifiers: export and public export to global environment
    // Static variables are stored in global environment
    AccessModifier mods = node->var_decl.modifiers;
    if (mods & MODIFIER_STATIC || mods & MODIFIER_EXPORT || mods & MODIFIER_PUBLIC) {
      // Export to global environment
      environment_define(interpreter->globals, node->var_decl.name, value_copy(value));
      // Also define in current environment
      environment_define(interpreter->current, node->var_decl.name, value);
    } else {
      environment_define(interpreter->current, node->var_decl.name, value);
    }

    // Check if garbage collection is needed
    gc_check_and_collect(interpreter->gc, interpreter);
    break;
  }

  case AST_ASSIGN: {
    Value *value = evaluate_expression(interpreter, node->assign.value);
    if (node->assign.array_access) {
      // Check if this is member access assignment (this.x = value) or array access
      if (node->assign.array_access->type == AST_MEMBER_ACCESS) {
        // Member access assignment: this.x = value or obj.field = value or map.key = value
        // For assignment, we need the original container, not a copy
        // Try to get it directly from environment if it's a simple identifier
        Value *object_val = NULL;
        if (node->assign.array_access->member_access.object->type == AST_IDENTIFIER) {
          // Get original value from environment (not a copy)
          object_val = environment_get(interpreter->current,
                                       node->assign.array_access->member_access.object->literal.identifier_value);
          if (!object_val) {
            object_val = environment_get(interpreter->globals,
                                         node->assign.array_access->member_access.object->literal.identifier_value);
          }
        }
        
        // If not found or not a simple identifier, evaluate the expression
        if (!object_val) {
          object_val = evaluate_expression(interpreter, 
                                          node->assign.array_access->member_access.object);
        }
        
        if (object_val->type == VALUE_OBJECT) {
          // Object field assignment
          // Use environment_define to ensure the field is set correctly
          // It will update existing field or create new one
          Value *value_copy_for_assign = value_copy(value);
          environment_define(object_val->object_value.fields,
                           node->assign.array_access->member_access.member_name,
                           value_copy_for_assign);
          value_destroy(value); // Destroy original value from expression
          // Don't destroy object_val - it's a reference to the actual object
          // The object is owned by the caller, not by this evaluation
        } else if (object_val->type == VALUE_STRUCT) {
          // Struct field assignment
          // Check if we got the original struct from environment or a copy
          int is_original = 0;
          if (node->assign.array_access->member_access.object->type == AST_IDENTIFIER) {
            Value *check_val = environment_get(interpreter->current,
                                               node->assign.array_access->member_access.object->literal.identifier_value);
            if (!check_val) {
              check_val = environment_get(interpreter->globals,
                                         node->assign.array_access->member_access.object->literal.identifier_value);
            }
            // If we got the original struct from environment, don't destroy it
            if (check_val == object_val) {
              is_original = 1;
            }
          }
          
          environment_assign(object_val->struct_value.fields,
                           node->assign.array_access->member_access.member_name,
                           value);
          
          // Only destroy if it's a copy, not the original struct from environment
          if (!is_original) {
            value_destroy(object_val);
          }
        } else if (object_val->type == VALUE_HASHMAP) {
          // Hashmap field assignment: map.key = value
          const char *key_str = node->assign.array_access->member_access.member_name;
          
          // Search key in hashmap
          int found = 0;
          for (int i = 0; i < object_val->hashmap.count; i++) {
            if (object_val->hashmap.keys[i] &&
                strcmp(object_val->hashmap.keys[i], key_str) == 0) {
              // Key found, update value
              if (object_val->hashmap.values[i]) {
                value_destroy(object_val->hashmap.values[i]);
              }
              object_val->hashmap.values[i] = value;
              found = 1;
              break;
            }
          }
          
          if (!found) {
            // Key not found, add new pair
            if (object_val->hashmap.count >= object_val->hashmap.capacity) {
              int new_capacity = object_val->hashmap.capacity == 0
                                     ? 4
                                     : object_val->hashmap.capacity * 2;
              object_val->hashmap.keys = (char **)realloc(
                  object_val->hashmap.keys, sizeof(char *) * new_capacity);
              object_val->hashmap.values = (Value **)realloc(
                  object_val->hashmap.values, sizeof(Value *) * new_capacity);
              object_val->hashmap.capacity = new_capacity;
            }
            object_val->hashmap.keys[object_val->hashmap.count] =
                (char *)malloc(strlen(key_str) + 1);
            strcpy(object_val->hashmap.keys[object_val->hashmap.count], key_str);
            object_val->hashmap.values[object_val->hashmap.count] = value;
            object_val->hashmap.count++;
          }
          
          // Don't destroy object_val - it's a reference to the actual hashmap
        } else {
          print_error_from_node(interpreter, node,
                                "Cannot assign to field of non-object/non-struct/non-hashmap value");
          value_destroy(object_val);
          value_destroy(value);
        }
        break;
      }
      
      // Array element assignment: arr[0] = value or Hashmap assignment:
      // map[key] = value
      // For assignment, we need the original container, not a copy
      // Try to get it directly from environment if it's a simple identifier
      Value *container_val = NULL;
      if (node->assign.array_access->array_access.array->type == AST_IDENTIFIER) {
        // Get original value from environment (not a copy)
        container_val = environment_get(interpreter->current, 
                                        node->assign.array_access->array_access.array->literal.identifier_value);
        if (!container_val) {
          container_val = environment_get(interpreter->globals,
                                          node->assign.array_access->array_access.array->literal.identifier_value);
        }
      }
      
      // If not found or not a simple identifier, evaluate the expression
      if (!container_val) {
        container_val = evaluate_expression(
          interpreter, node->assign.array_access->array_access.array);
      }

      if (container_val->type == VALUE_ARRAY) {
        // Array element assignment
        Value *index_val = evaluate_expression(
            interpreter, node->assign.array_access->array_access.index);
        if (index_val->type != VALUE_NUMBER) {
          print_error_from_node(interpreter, node,
                                "Array index must be a number");
          value_destroy(container_val);
          value_destroy(index_val);
          value_destroy(value);
          break;
        }
        int index = (int)index_val->number;
        value_destroy(index_val);
        if (index < 0 || index >= container_val->array.count) {
          print_error_from_node(interpreter, node, "Array index out of bounds");
          value_destroy(container_val);
          value_destroy(value);
          break;
        }
        // Assign the value to the array element
        if (container_val->array.elements[index]) {
          value_destroy(container_val->array.elements[index]);
        }
        container_val->array.elements[index] = value;
        value_destroy(container_val);
      } else if (container_val->type == VALUE_HASHMAP) {
        // Hashmap assignment: map[key] = value
        Value *key_val = evaluate_expression(
            interpreter, node->assign.array_access->array_access.index);
        char *key_str = value_to_string(key_val);
        value_destroy(key_val);

        // Search key in hashmap
        int found = 0;
        for (int i = 0; i < container_val->hashmap.count; i++) {
          if (container_val->hashmap.keys[i] &&
              strcmp(container_val->hashmap.keys[i], key_str) == 0) {
            // Key found, update value
            if (container_val->hashmap.values[i]) {
              value_destroy(container_val->hashmap.values[i]);
            }
            container_val->hashmap.values[i] = value;
            found = 1;
            break;
          }
        }

        if (!found) {
          // Key not found, add new pair
          if (container_val->hashmap.count >= container_val->hashmap.capacity) {
            int new_capacity = container_val->hashmap.capacity == 0
                                   ? 4
                                   : container_val->hashmap.capacity * 2;
            container_val->hashmap.keys = (char **)realloc(
                container_val->hashmap.keys, sizeof(char *) * new_capacity);
            container_val->hashmap.values = (Value **)realloc(
                container_val->hashmap.values, sizeof(Value *) * new_capacity);
            container_val->hashmap.capacity = new_capacity;
          }
          container_val->hashmap.keys[container_val->hashmap.count] =
              (char *)malloc(strlen(key_str) + 1);
          strcpy(container_val->hashmap.keys[container_val->hashmap.count],
                 key_str);
          container_val->hashmap.values[container_val->hashmap.count] = value;
          container_val->hashmap.count++;
        }

        free(key_str);
        // Don't destroy container_val - it's a reference to the actual hashmap
        // The hashmap is owned by the variable, not by this evaluation
      } else {
        print_error_from_node(interpreter, node,
                              "Cannot assign to non-array/non-hashmap value");
        value_destroy(container_val);
        value_destroy(value);
      }
    } else {
      // Regular variable assignment
      // Check if this is assignment to object field through this (this.x = value)
      Value *this_value = environment_get(interpreter->current, "this");
      if (this_value && this_value->type == VALUE_OBJECT) {
        // Assignment to object field
        // Use environment_define to ensure the field is set correctly
        Value *value_copy_for_assign = value_copy(value);
        environment_define(this_value->object_value.fields, node->assign.name,
                           value_copy_for_assign);
        value_destroy(value);
      } else {
        // Regular variable assignment
        environment_assign(interpreter->current, node->assign.name, value);
      }
    }
    break;
  }

  case AST_NUMBER:
  case AST_STRING:
  case AST_FSTRING:
  case AST_BINARY_OP:
  case AST_UNARY_OP:
  case AST_CALL: {
    Value *value = evaluate_expression(interpreter, node);
    value_destroy(value);
    break;
  }

  case AST_AWAIT:
  case AST_SPAWN: {
    // Await and Spawn are handled in evaluate_expression
    Value *value = evaluate_expression(interpreter, node);
    value_destroy(value);
    break;
  }

  case AST_IDENTIFIER: {
    // Don't destroy identifier values as they belong to environment
    evaluate_expression(interpreter, node);
    break;
  }

  case AST_BLOCK: {
    Environment *previous = interpreter->current;
    Environment *block_env = environment_create(previous);
    interpreter->current = block_env;

    for (int i = 0; i < node->block.statement_count; i++) {
      execute_statement(interpreter, node->block.statements[i]);
      // If exception was thrown, interrupt block execution
      if (interpreter->current_exception) {
        break;
      }
      // Check if there was a return statement (is __has_return__ in current
      // environment)
      Value *has_return = environment_get(block_env, "__has_return__");
      if (has_return && has_return->boolean) {
        // Propagate return value and flag to parent environment
        Value *return_val = environment_get(block_env, "__return__");
        if (return_val) {
          environment_define(previous, "__return__", value_copy(return_val));
        }
        environment_define(previous, "__has_return__", value_create_boolean(1));
        break;
      }
    }

    interpreter->current = previous;
    environment_destroy(block_env);
    break;
  }

  case AST_IF: {
    Value *condition =
        evaluate_expression(interpreter, node->if_stmt.condition);
    if (is_truthy(condition)) {
      execute_statement(interpreter, node->if_stmt.then_branch);
    } else if (node->if_stmt.else_branch) {
      execute_statement(interpreter, node->if_stmt.else_branch);
    }
    value_destroy(condition);
    break;
  }

  case AST_WHILE: {
    while (1) {
      Value *condition =
          evaluate_expression(interpreter, node->while_stmt.condition);
      if (!is_truthy(condition)) {
        value_destroy(condition);
        break;
      }
      value_destroy(condition);
      execute_statement(interpreter, node->while_stmt.body);
    }
    break;
  }

  case AST_FOR: {
    Environment *previous = interpreter->current;
    Environment *for_env = environment_create(previous);
    interpreter->current = for_env;

    if (node->for_stmt.init) {
      execute_statement(interpreter, node->for_stmt.init);
    }

    while (1) {
      if (node->for_stmt.condition) {
        Value *condition =
            evaluate_expression(interpreter, node->for_stmt.condition);
        if (!is_truthy(condition)) {
          value_destroy(condition);
          break;
        }
        value_destroy(condition);
      }

      execute_statement(interpreter, node->for_stmt.body);

      if (node->for_stmt.increment) {
        // Increment can be either an expression or an assignment statement
        if (node->for_stmt.increment->type == AST_ASSIGN) {
          execute_statement(interpreter, node->for_stmt.increment);
        } else {
          Value *inc =
              evaluate_expression(interpreter, node->for_stmt.increment);
          value_destroy(inc);
        }
      }
    }

    interpreter->current = previous;
    environment_destroy(for_env);
    break;
  }

  case AST_RETURN: {
    // Evaluate return value
    Value *return_value = NULL;
    if (node->return_stmt.value) {
      return_value = evaluate_expression(interpreter, node->return_stmt.value);
    } else {
      return_value = value_create_null();
    }

    // Save return value in special variable __return__
    environment_define(interpreter->current, "__return__", return_value);
    // Set flag that there was a return statement
    Value *has_return = value_create_boolean(1);
    environment_define(interpreter->current, "__has_return__", has_return);
    break;
  }

  case AST_FUNCTION_DECL: {
    char *func_name = NULL;
    if (node->function.name) {
      func_name = (char *)malloc(strlen(node->function.name) + 1);
      strcpy(func_name, node->function.name);
    }
    Value *func = value_create_function(
        func_name, node->function.params, node->function.param_count,
        node->function.body, interpreter->current);

    // Check access modifiers
    AccessModifier mods = node->function.modifiers;
    if (mods & MODIFIER_EXPORT || mods & MODIFIER_PUBLIC) {
      // Export to global environment
      environment_define(interpreter->globals, node->function.name,
                         value_copy(func));
    }

    // Always define in current environment
    environment_define(interpreter->current, node->function.name, func);

    // Check if garbage collection is needed (same as for variables)
    gc_check_and_collect(interpreter->gc, interpreter);
    break;
  }

  case AST_USE:
    // Use statements are already processed in parser (included as preprocessor)
    break;

  case AST_STRUCT_DECL: {
    // Store struct definition in global environment
    Value *struct_def = value_create_struct(node->struct_decl.name);
    // Store field names in a special way (we'll use the struct itself as
    // definition) For now, just store the struct definition
    environment_define(interpreter->globals, node->struct_decl.name,
                       struct_def);
    break;
  }

  case AST_CLASS_DECL: {
    // Create class definition
    Value *class_def = value_create_class(node->class_decl.name);

    // Save field names
    if (node->class_decl.field_count > 0) {
      class_def->class_value.field_names =
          (char **)malloc(sizeof(char *) * node->class_decl.field_count);
      class_def->class_value.field_count = node->class_decl.field_count;
      for (int i = 0; i < node->class_decl.field_count; i++) {
        class_def->class_value.field_names[i] =
            (char *)malloc(strlen(node->class_decl.field_names[i]) + 1);
        strcpy(class_def->class_value.field_names[i],
               node->class_decl.field_names[i]);
      }
    }

    // Save constructor
    if (node->class_decl.constructor) {
      class_def->class_value.constructor = node->class_decl.constructor;
    }

    // Save methods in class environment
    for (int i = 0; i < node->class_decl.method_count; i++) {
      ASTNode *method_node = node->class_decl.methods[i];
      if (method_node && method_node->function.name) {
        char *method_name =
            (char *)malloc(strlen(method_node->function.name) + 1);
        strcpy(method_name, method_node->function.name);
        Value *method = value_create_function(
            method_name, method_node->function.params,
            method_node->function.param_count, method_node->function.body,
            interpreter->current);
        environment_define(class_def->class_value.methods, method_name, method);
      }
    }

    // Save class in global environment
    environment_define(interpreter->globals, node->class_decl.name, class_def);
    break;
  }

  case AST_USELIB: {
    // Load external library
    const char *lib_path = node->uselib_stmt.lib_path;
    const char *alias = node->uselib_stmt.alias;

    // Open library
    dll_handle_t handle = dll_open(lib_path);
    if (!handle) {
      print_error_from_node(interpreter, node, "Failed to load library '%s': %s",
                            lib_path, dll_error());
      break;
    }

    // Extract library name from path (without extension)
    const char *lib_name = lib_path;
    const char *last_slash = strrchr(lib_path, PATH_SEPARATOR);
    if (!last_slash) {
      last_slash = strrchr(lib_path, '/');
    }
    if (last_slash) {
      lib_name = last_slash + 1;
    }
    
    // Remove extension .so / .dll / .a
    char *clean_name = (char *)malloc(strlen(lib_name) + 1);
    strcpy(clean_name, lib_name);
    
    // Remove "lib" prefix
    char *name_start = clean_name;
    if (strncmp(clean_name, "lib", 3) == 0) {
      name_start = clean_name + 3;
    }
    
    // Remove extension
    char *dot = strchr(name_start, '.');
    if (dot) {
      *dot = '\0';
    }
    
    // Save library in list of loaded libraries for access through lib.getFunction
    interpreter->loaded_libs = (void **)realloc(
        interpreter->loaded_libs, sizeof(void *) * (interpreter->lib_count + 1));
    interpreter->lib_paths = (char **)realloc(
        interpreter->lib_paths, sizeof(char *) * (interpreter->lib_count + 1));
    
    interpreter->loaded_libs[interpreter->lib_count] = handle;
    interpreter->lib_paths[interpreter->lib_count] = 
        (char *)malloc(strlen(lib_path) + 1);
    strcpy(interpreter->lib_paths[interpreter->lib_count], lib_path);
    interpreter->lib_count++;
    
    // Create library object
    Value *lib_obj = value_create_library(alias ? alias : name_start, handle);
    
    // Define variable with library object
    environment_define(interpreter->current, 
                      alias ? alias : name_start, 
                      lib_obj);
    
    free(clean_name);
    break;
  }

  case AST_TRY: {
    // Save current exception
    Value *saved_exception = interpreter->current_exception;
    interpreter->current_exception = NULL;

    // Execute try block
    execute_statement(interpreter, node->try_stmt.try_block);

    // Check if exception was thrown
    Value *thrown_exception = interpreter->current_exception;
    if (thrown_exception) {
      // Exception was thrown, execute catch block
      interpreter->current_exception =
          NULL; // Temporarily clear for catch execution
      if (node->try_stmt.catch_block) {
        // Create variable for exception if specified
        if (node->try_stmt.catch_var_name) {
          environment_define(interpreter->current,
                             node->try_stmt.catch_var_name,
                             value_copy(thrown_exception));
        }
        execute_statement(interpreter, node->try_stmt.catch_block);
        // Exception handled
        value_destroy(thrown_exception);
        thrown_exception = NULL;
      }
      // If catch didn't handle, restore exception
      if (thrown_exception) {
        interpreter->current_exception = thrown_exception;
      }
    }

    // Execute finally block if exists
    if (node->try_stmt.finally_block) {
      // Save current exception before finally
      Value *before_finally = interpreter->current_exception;
      interpreter->current_exception = NULL;
      execute_statement(interpreter, node->try_stmt.finally_block);
      // Restore exception after finally (finally must not swallow
      // exceptions)
      if (before_finally && !interpreter->current_exception) {
        interpreter->current_exception = before_finally;
      } else if (before_finally &&
                 interpreter->current_exception != before_finally) {
        // New exception was thrown in finally
        value_destroy(before_finally);
      }
    }

    // If exception was not handled, propagate further
    // If was handled, restore saved
    if (!interpreter->current_exception) {
      interpreter->current_exception = saved_exception;
    } else if (saved_exception &&
               interpreter->current_exception != saved_exception) {
      // New exception was thrown, destroy old
      value_destroy(saved_exception);
    }
    break;
  }

  case AST_THROW: {
    Value *exception_value = NULL;

    if (node->throw_stmt.exception) {
      // Expression for exception
      Value *expr_value =
          evaluate_expression(interpreter, node->throw_stmt.exception);
      if (expr_value->type == VALUE_EXCEPTION) {
        // Already an exception
        exception_value = expr_value;
      } else if (expr_value->type == VALUE_STRING) {
        // String is the message
        exception_value = value_create_exception("Error", expr_value->string);
        value_destroy(expr_value);
      } else {
        // Convert to string
        char *str = value_to_string(expr_value);
        exception_value = value_create_exception("Error", str);
        free(str);
        value_destroy(expr_value);
      }
    } else {
      // Just throw without expression - re-throw current exception
      if (interpreter->current_exception) {
        // Already is exception, just leave it
        return; // Don't change current exception
      } else {
        // No current exception, create new
        exception_value = value_create_exception("Error", "Rethrown exception");
      }
    }

    // Set current exception
    if (interpreter->current_exception &&
        interpreter->current_exception != exception_value) {
      value_destroy(interpreter->current_exception);
    }
    if (exception_value) {
      interpreter->current_exception = exception_value;
    }
    break;
  }

  case AST_PROGRAM:
    for (int i = 0; i < node->program.statement_count; i++) {
      execute_statement(interpreter, node->program.statements[i]);
    }
    // Check if there is an unhandled exception
    if (interpreter->current_exception) {
      char *exception_str = value_to_string(interpreter->current_exception);
      print_error_from_node(interpreter, node, "Uncaught exception: %s",
                            exception_str);
      free(exception_str);
      value_destroy(interpreter->current_exception);
      interpreter->current_exception = NULL;
    }
    // Final garbage collection after program execution
    if (interpreter->gc) {
      gc_check_and_collect(interpreter->gc, interpreter);
    }
    break;

  default:
    break;
  }
}

// Helper function to get line from source code by line number
static char *get_line_from_source(const char *source, int line_num) {
  if (!source) {
    return NULL;
  }

  const char *start = source;
  int current_line = 1;

  while (current_line < line_num && *start) {
    if (*start == '\n') {
      current_line++;
    }
    start++;
  }

  if (current_line != line_num || !*start) {
    return NULL;
  }

  // Find end of line
  const char *end = start;
  while (*end && *end != '\n') {
    end++;
  }

  size_t len = end - start;
  char *line = (char *)malloc(len + 1);
  strncpy(line, start, len);
  line[len] = '\0';

  return line;
}

// Helper function to print error with information from AST node
static void print_error_from_node(Interpreter *interpreter, ASTNode *node,
                                  const char *format, ...) {
  va_list args;
  va_start(args, format);

  const char *module_path = interpreter->current_file_path;
  int line = 0;
  char *source_line = NULL;

  if (node && node->token) {
    line = node->token->line;
    if (interpreter->current_file_source) {
      source_line =
          get_line_from_source(interpreter->current_file_source, line);
    }
  }

  if (module_path && line > 0) {
    print_error_with_location(module_path, line, source_line, format, args);
  } else if (line > 0) {
    print_error_with_location(NULL, line, source_line, format, args);
  } else {
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
  }

  if (source_line) {
    free(source_line);
  }

  va_end(args);
}

Interpreter *interpreter_create(void) {
  Interpreter *interpreter = (Interpreter *)calloc(1, sizeof(Interpreter));
  interpreter->gc = gc_create();
  interpreter->globals = environment_create(NULL);
  interpreter->current = interpreter->globals;
  interpreter->had_error = 0;
  interpreter->current_exception = NULL;
  interpreter->current_file_path = NULL;
  interpreter->current_file_source = NULL;
  interpreter->loaded_libs = NULL;
  interpreter->lib_paths = NULL;
  interpreter->lib_count = 0;
  interpreter->lib_functions.script_names = NULL;
  interpreter->lib_functions.lib_paths = NULL;
  interpreter->lib_functions.func_names = NULL;
  interpreter->lib_functions.func_ptrs = NULL;
  interpreter->lib_functions.count = 0;

  // Set GC for object registration
  value_set_gc(interpreter->gc);

  return interpreter;
}

void interpreter_destroy(Interpreter *interpreter) {
  if (interpreter) {
    // Destroy current exception, if is
    if (interpreter->current_exception) {
      value_destroy(interpreter->current_exception);
    }
    // Close loaded libraries
    for (int i = 0; i < interpreter->lib_count; i++) {
      if (interpreter->loaded_libs[i]) {
        dll_close(interpreter->loaded_libs[i]);
      }
      if (interpreter->lib_paths[i]) {
        free(interpreter->lib_paths[i]);
      }
    }
    if (interpreter->loaded_libs) {
      free(interpreter->loaded_libs);
    }
    if (interpreter->lib_paths) {
      free(interpreter->lib_paths);
    }
    // Free information about registered functions
    for (int i = 0; i < interpreter->lib_functions.count; i++) {
      if (interpreter->lib_functions.script_names[i]) {
        free(interpreter->lib_functions.script_names[i]);
      }
      if (interpreter->lib_functions.lib_paths[i]) {
        free(interpreter->lib_functions.lib_paths[i]);
      }
      if (interpreter->lib_functions.func_names[i]) {
        free(interpreter->lib_functions.func_names[i]);
      }
    }
    if (interpreter->lib_functions.script_names) {
      free(interpreter->lib_functions.script_names);
    }
    if (interpreter->lib_functions.lib_paths) {
      free(interpreter->lib_functions.lib_paths);
    }
    if (interpreter->lib_functions.func_names) {
      free(interpreter->lib_functions.func_names);
    }
    if (interpreter->lib_functions.func_ptrs) {
      free(interpreter->lib_functions.func_ptrs);
    }
    // First execute final garbage collection
    if (interpreter->gc) {
      gc_collect(interpreter->gc, interpreter);
      gc_destroy(interpreter->gc);
    }
    environment_destroy(interpreter->globals);
    if (interpreter->current_file_path) {
      free(interpreter->current_file_path);
    }
    if (interpreter->current_file_source) {
      free(interpreter->current_file_source);
    }
    free(interpreter);
  }
}

Value *interpreter_evaluate(Interpreter *interpreter, ASTNode *node) {
  return evaluate_expression(interpreter, node);
}

void interpreter_execute(Interpreter *interpreter, ASTNode *node) {
  execute_statement(interpreter, node);
}

static char *read_file_content(const char *filename) {
  FILE *file = fopen(filename, "r");
  if (!file) {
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

void interpreter_load_module(Interpreter *interpreter,
                             const char *module_path) {
  if (!interpreter || !module_path) {
    return;
  }

  // Read module file contents
  char *source = read_file_content(module_path);
  if (!source) {
    print_error("Cannot load module '%s'", module_path);
    return;
  }

  // Parse module
  Lexer *lexer = lexer_create(source);
  if (!lexer) {
    free(source);
    return;
  }

  Parser *parser = parser_create(lexer);
  if (!parser) {
    lexer_destroy(lexer);
    free(source);
    return;
  }

  ASTNode *module_program = parser_parse(parser);
  if (!module_program) {
    parser_destroy(parser);
    lexer_destroy(lexer);
    free(source);
    return;
  }

  // Create separate environment for module with access to global variables
  Environment *module_env = environment_create(interpreter->globals);
  Environment *saved_current = interpreter->current;
  interpreter->current = module_env;

  // Execute module
  for (int i = 0; i < module_program->program.statement_count; i++) {
    ASTNode *stmt = module_program->program.statements[i];

    // Skip use statements in module
    if (stmt->type == AST_USE) {
      continue;
    }

    // Process only exported functions and variables
    if (stmt->type == AST_FUNCTION_DECL) {
      // Check that function name exists
      if (!stmt->function.name) {
        continue; // Skip functions without name
      }

      // Check access modifiers
      AccessModifier mods = stmt->function.modifiers;

      // Create function once
      char *func_name = (char *)malloc(strlen(stmt->function.name) + 1);
      strcpy(func_name, stmt->function.name);

      Value *func = value_create_function(func_name, stmt->function.params,
                                          stmt->function.param_count,
                                          stmt->function.body, module_env);

      // Always define in module environment for internal use
      environment_define(module_env, stmt->function.name, func);

      // Export to global environment if public or
      // exported
      if (mods & MODIFIER_EXPORT || mods & MODIFIER_PUBLIC) {
        Value *func_copy = value_copy(func);
        environment_define(interpreter->globals, stmt->function.name,
                           func_copy);
      }
    } else if (stmt->type == AST_VAR_DECL) {
      // Check that variable name exists
      if (!stmt->var_decl.name) {
        continue; // Skip variables without name
      }

      // Check access modifiers
      AccessModifier mods = stmt->var_decl.modifiers;

      // Evaluate value once
      Value *value = NULL;
      if (stmt->var_decl.value) {
        value = evaluate_expression(interpreter, stmt->var_decl.value);
      } else {
        value = value_create_null();
      }

      // Always define in module environment for internal use
      environment_define(module_env, stmt->var_decl.name, value);

      // Export to global environment if public or
      // exported
      if (mods & MODIFIER_EXPORT || mods & MODIFIER_PUBLIC) {
        environment_define(interpreter->globals, stmt->var_decl.name,
                           value_copy(value));
      }
    } else {
      // Execute other statements
      execute_statement(interpreter, stmt);
    }
  }

  // Restore current environment
  interpreter->current = saved_current;

  // Don't destroy module_env, as functions may reference it through
  // closure GC will take care of this

  ast_node_destroy(module_program);

  parser_destroy(parser);
  lexer_destroy(lexer);
  free(source);
}

// Get handle of loaded library by path
void *interpreter_get_lib_handle(Interpreter *interpreter,
                                 const char *lib_path) {
  if (!interpreter || !lib_path) {
    return NULL;
  }

  // Search for library in list of loaded libraries
  for (int i = 0; i < interpreter->lib_count; i++) {
    if (interpreter->lib_paths[i] &&
        strcmp(interpreter->lib_paths[i], lib_path) == 0) {
      return interpreter->loaded_libs[i];
    }
  }

  return NULL;
}

// Get pointer to function from library
void *interpreter_get_function(Interpreter *interpreter, const char *lib_path,
                               const char *func_name) {
  if (!interpreter || !lib_path || !func_name) {
    return NULL;
  }

  // Get library handle
  void *lib_handle = interpreter_get_lib_handle(interpreter, lib_path);
  if (!lib_handle) {
    return NULL;
  }

  // Get pointer to function through dll_symbol
  void *func_ptr = dll_symbol(lib_handle, func_name);
  if (!func_ptr) {
    const char *error = dll_error();
    if (error) {
      print_error("Function '%s' not found in library '%s': %s", func_name,
                  lib_path, error);
    }
  }
  return func_ptr;
}

// Universal wrapper for calling functions from library
static Value *lib_function_wrapper(Environment *env, Value **args,
                                   int arg_count) {
  // Get function name from environment (stored in special variable)
  Value *func_name_val = environment_get(env, "__lib_func_name__");
  if (!func_name_val || func_name_val->type != VALUE_STRING) {
    return value_create_null();
  }

  const char *func_name = func_name_val->string;

  // Get pointer to function from environment
  Value *func_ptr_val = environment_get(env, "__lib_func_ptr__");
  if (!func_ptr_val || func_ptr_val->type != VALUE_NUMBER) {
    return value_create_null();
  }

  void *func_ptr = (void *)(uintptr_t)func_ptr_val->number;

  // Call function depending on name
  // InitWindow(int width, int height, const char *title)
  if (strcmp(func_name, "InitWindow") == 0 && arg_count == 3) {
    typedef void (*InitWindowFunc)(int, int, const char *);
    InitWindowFunc func = (InitWindowFunc)func_ptr;
    if (args[0]->type == VALUE_NUMBER && args[1]->type == VALUE_NUMBER &&
        args[2]->type == VALUE_STRING) {
      func((int)args[0]->number, (int)args[1]->number, args[2]->string);
      return value_create_boolean(1);
    }
  }
  // WindowShouldClose() -> bool
  else if (strcmp(func_name, "WindowShouldClose") == 0 && arg_count == 0) {
    typedef int (*WindowShouldCloseFunc)(void);
    WindowShouldCloseFunc func = (WindowShouldCloseFunc)func_ptr;
    return value_create_boolean(func());
  }
  // BeginDrawing()
  else if (strcmp(func_name, "BeginDrawing") == 0 && arg_count == 0) {
    typedef void (*BeginDrawingFunc)(void);
    BeginDrawingFunc func = (BeginDrawingFunc)func_ptr;
    func();
    return value_create_null();
  }
  // ClearBackground(Color color) - Color is structure {r, g, b, a}
  else if (strcmp(func_name, "ClearBackground") == 0 && arg_count == 4) {
    typedef struct {
      unsigned char r, g, b, a;
    } Color;
    typedef void (*ClearBackgroundFunc)(Color);
    ClearBackgroundFunc func = (ClearBackgroundFunc)func_ptr;
    if (args[0]->type == VALUE_NUMBER && args[1]->type == VALUE_NUMBER &&
        args[2]->type == VALUE_NUMBER && args[3]->type == VALUE_NUMBER) {
      Color c = {(unsigned char)args[0]->number, (unsigned char)args[1]->number,
                 (unsigned char)args[2]->number,
                 (unsigned char)args[3]->number};
      func(c);
      return value_create_null();
    }
  }
  // DrawCircle(int centerX, int centerY, float radius, Color color)
  else if (strcmp(func_name, "DrawCircle") == 0 && arg_count == 4) {
    typedef struct {
      unsigned char r, g, b, a;
    } Color;
    typedef void (*DrawCircleFunc)(int, int, float, Color);
    DrawCircleFunc func = (DrawCircleFunc)func_ptr;
    if (args[0]->type == VALUE_NUMBER && args[1]->type == VALUE_NUMBER &&
        args[2]->type == VALUE_NUMBER && args[3]->type == VALUE_NUMBER) {
      // color passed as number (RGBA)
      unsigned int color_val = (unsigned int)args[3]->number;
      Color c = {(unsigned char)((color_val >> 24) & 0xFF),
                 (unsigned char)((color_val >> 16) & 0xFF),
                 (unsigned char)((color_val >> 8) & 0xFF),
                 (unsigned char)(color_val & 0xFF)};
      func((int)args[0]->number, (int)args[1]->number, (float)args[2]->number,
           c);
      return value_create_null();
    }
  }
  // DrawCircle(int centerX, int centerY, float radius, r, g, b, a) - with
  // separate color components
  else if (strcmp(func_name, "DrawCircle") == 0 && arg_count == 7) {
    typedef struct {
      unsigned char r, g, b, a;
    } Color;
    typedef void (*DrawCircleFunc)(int, int, float, Color);
    DrawCircleFunc func = (DrawCircleFunc)func_ptr;
    if (args[0]->type == VALUE_NUMBER && args[1]->type == VALUE_NUMBER &&
        args[2]->type == VALUE_NUMBER && args[3]->type == VALUE_NUMBER &&
        args[4]->type == VALUE_NUMBER && args[5]->type == VALUE_NUMBER &&
        args[6]->type == VALUE_NUMBER) {
      Color c = {(unsigned char)args[3]->number, (unsigned char)args[4]->number,
                 (unsigned char)args[5]->number,
                 (unsigned char)args[6]->number};
      func((int)args[0]->number, (int)args[1]->number, (float)args[2]->number,
           c);
      return value_create_null();
    }
  }
  // DrawRectangle(int x, int y, int width, int height, Color color)
  else if (strcmp(func_name, "DrawRectangle") == 0 && arg_count == 5) {
    typedef struct {
      unsigned char r, g, b, a;
    } Color;
    typedef void (*DrawRectangleFunc)(int, int, int, int, Color);
    DrawRectangleFunc func = (DrawRectangleFunc)func_ptr;
    if (args[0]->type == VALUE_NUMBER && args[1]->type == VALUE_NUMBER &&
        args[2]->type == VALUE_NUMBER && args[3]->type == VALUE_NUMBER &&
        args[4]->type == VALUE_NUMBER) {
      // color passed as number (RGBA)
      unsigned int color_val = (unsigned int)args[4]->number;
      Color c = {(unsigned char)((color_val >> 24) & 0xFF),
                 (unsigned char)((color_val >> 16) & 0xFF),
                 (unsigned char)((color_val >> 8) & 0xFF),
                 (unsigned char)(color_val & 0xFF)};
      func((int)args[0]->number, (int)args[1]->number, (int)args[2]->number,
           (int)args[3]->number, c);
      return value_create_null();
    }
  }
  // DrawRectangle(int x, int y, int width, int height, Color color) - with
  // separate color components
  else if (strcmp(func_name, "DrawRectangle") == 0 && arg_count == 8) {
    typedef struct {
      unsigned char r, g, b, a;
    } Color;
    typedef void (*DrawRectangleFunc)(int, int, int, int, Color);
    DrawRectangleFunc func = (DrawRectangleFunc)func_ptr;
    if (args[0]->type == VALUE_NUMBER && args[1]->type == VALUE_NUMBER &&
        args[2]->type == VALUE_NUMBER && args[3]->type == VALUE_NUMBER &&
        args[4]->type == VALUE_NUMBER && args[5]->type == VALUE_NUMBER &&
        args[6]->type == VALUE_NUMBER && args[7]->type == VALUE_NUMBER) {
      Color c = {(unsigned char)args[4]->number, (unsigned char)args[5]->number,
                 (unsigned char)args[6]->number,
                 (unsigned char)args[7]->number};
      func((int)args[0]->number, (int)args[1]->number, (int)args[2]->number,
           (int)args[3]->number, c);
      return value_create_null();
    }
  }
  // EndDrawing()
  else if (strcmp(func_name, "EndDrawing") == 0 && arg_count == 0) {
    typedef void (*EndDrawingFunc)(void);
    EndDrawingFunc func = (EndDrawingFunc)func_ptr;
    func();
    return value_create_null();
  }
  // CloseWindow()
  else if (strcmp(func_name, "CloseWindow") == 0 && arg_count == 0) {
    typedef void (*CloseWindowFunc)(void);
    CloseWindowFunc func = (CloseWindowFunc)func_ptr;
    func();
    return value_create_null();
  }

  return value_create_null();
}

// Get pointer to constant/variable from library
void *interpreter_get_constant(Interpreter *interpreter, const char *lib_path,
                               const char *const_name) {
  if (!interpreter || !lib_path || !const_name) {
    return NULL;
  }

  // Get library handle
  void *lib_handle = interpreter_get_lib_handle(interpreter, lib_path);
  if (!lib_handle) {
    return NULL;
  }

  // Get pointer to constant/variable through dll_symbol
  void *const_ptr = dll_symbol(lib_handle, const_name);
  if (!const_ptr) {
    const char *error = dll_error();
    if (error) {
      print_error("Constant '%s' not found in library '%s': %s", const_name,
                  lib_path, error);
    }
  }
  return const_ptr;
}

// Register constant/variable from library as value in interpreter
Value *interpreter_register_lib_constant(Interpreter *interpreter,
                                         const char *lib_path,
                                         const char *const_name,
                                         const char *script_name,
                                         const char *type) {
  if (!interpreter || !lib_path || !const_name || !script_name || !type) {
    return NULL;
  }

  // Get pointer to constant
  void *const_ptr = interpreter_get_constant(interpreter, lib_path, const_name);
  if (!const_ptr) {
    return NULL;
  }

  Value *value = NULL;

  // Convert value depending on type
  if (strcmp(type, "int") == 0) {
    int *int_ptr = (int *)const_ptr;
    value = value_create_number((double)*int_ptr);
  } else if (strcmp(type, "float") == 0) {
    float *float_ptr = (float *)const_ptr;
    value = value_create_number((double)*float_ptr);
  } else if (strcmp(type, "double") == 0) {
    double *double_ptr = (double *)const_ptr;
    value = value_create_number(*double_ptr);
  } else if (strcmp(type, "string") == 0 || strcmp(type, "char*") == 0) {
    const char **str_ptr = (const char **)const_ptr;
    value = value_create_string(*str_ptr);
  } else if (strcmp(type, "pointer") == 0 || strcmp(type, "void*") == 0) {
    // For pointers save as number (address)
    void **ptr_ptr = (void **)const_ptr;
    value = value_create_number((double)(uintptr_t)*ptr_ptr);
  } else {
    // By default try as int
    int *int_ptr = (int *)const_ptr;
    value = value_create_number((double)*int_ptr);
  }

  if (value) {
    // Save in global environment
    environment_define(interpreter->globals, script_name, value);
  }

  return value;
}

// Register function from library as native function in interpreter
Value *interpreter_register_lib_function(Interpreter *interpreter,
                                         const char *lib_path,
                                         const char *func_name,
                                         const char *script_name) {
  if (!interpreter || !lib_path || !func_name || !script_name) {
    return NULL;
  }

  // Get pointer to function
  void *func_ptr = interpreter_get_function(interpreter, lib_path, func_name);
  if (!func_ptr) {
    return NULL;
  }

  // Save information about function in Interpreter
  interpreter->lib_functions.script_names =
      (char **)realloc(interpreter->lib_functions.script_names,
                       sizeof(char *) * (interpreter->lib_functions.count + 1));
  interpreter->lib_functions.lib_paths =
      (char **)realloc(interpreter->lib_functions.lib_paths,
                       sizeof(char *) * (interpreter->lib_functions.count + 1));
  interpreter->lib_functions.func_names =
      (char **)realloc(interpreter->lib_functions.func_names,
                       sizeof(char *) * (interpreter->lib_functions.count + 1));
  interpreter->lib_functions.func_ptrs =
      (void **)realloc(interpreter->lib_functions.func_ptrs,
                       sizeof(void *) * (interpreter->lib_functions.count + 1));

  interpreter->lib_functions.script_names[interpreter->lib_functions.count] =
      (char *)malloc(strlen(script_name) + 1);
  strcpy(
      interpreter->lib_functions.script_names[interpreter->lib_functions.count],
      script_name);

  interpreter->lib_functions.lib_paths[interpreter->lib_functions.count] =
      (char *)malloc(strlen(lib_path) + 1);
  strcpy(interpreter->lib_functions.lib_paths[interpreter->lib_functions.count],
         lib_path);

  interpreter->lib_functions.func_names[interpreter->lib_functions.count] =
      (char *)malloc(strlen(func_name) + 1);
  strcpy(
      interpreter->lib_functions.func_names[interpreter->lib_functions.count],
      func_name);

  interpreter->lib_functions.func_ptrs[interpreter->lib_functions.count] =
      func_ptr;

  // Create native function wrapper
  // Information about function (name and pointer) is passed through environment when
  // calling in evaluate_call, so here just create wrapper
  Value *native_func = value_create_native_function(lib_function_wrapper);

  // Save connection between script_name and function
  environment_define(interpreter->globals, script_name, native_func);

  interpreter->lib_functions.count++;

  return native_func;
}
