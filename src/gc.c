#include "../include/gc.h"
#include "../include/value.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GC_INITIAL_CAPACITY 256
#define GC_GROWTH_FACTOR 2
#define GC_THRESHOLD_MULTIPLIER 2

GC *gc_create(void) {
  GC *gc = (GC *)calloc(1, sizeof(GC));
  gc->object_capacity = GC_INITIAL_CAPACITY;
  gc->objects = (Value **)malloc(sizeof(Value *) * gc->object_capacity);
  gc->object_count = 0;
  gc->auto_mode = 1; // Automatic mode by default
  gc->next_gc_threshold = GC_INITIAL_CAPACITY;
  return gc;
}

void gc_destroy(GC *gc) {
  if (!gc)
    return;

  // Free all objects
  for (int i = 0; i < gc->object_count; i++) {
    if (gc->objects[i]) {
      value_destroy(gc->objects[i]);
    }
  }

  free(gc->objects);
  free(gc);
}

void gc_register_object(GC *gc, Value *value) {
  if (!gc || !value)
    return;

  // Check if not already registered
  for (int i = 0; i < gc->object_count; i++) {
    if (gc->objects[i] == value) {
      return; // Already registered
    }
  }

  // Expand array if necessary
  if (gc->object_count >= gc->object_capacity) {
    gc->object_capacity *= GC_GROWTH_FACTOR;
    gc->objects =
        (Value **)realloc(gc->objects, sizeof(Value *) * gc->object_capacity);
  }

  gc->objects[gc->object_count++] = value;
}

void gc_unregister_object(GC *gc, Value *value) {
  if (!gc || !value)
    return;

  for (int i = 0; i < gc->object_count; i++) {
    if (gc->objects[i] == value) {
      // Shift elements left
      for (int j = i; j < gc->object_count - 1; j++) {
        gc->objects[j] = gc->objects[j + 1];
      }
      gc->object_count--;
      return;
    }
  }
}

// Helper structure for mark flag
// Add marked field to Value via union or separate structure
// For simplicity, use bitfield or add to Value structure
// But since we cannot modify Value, use external map
// For simplicity, add field at beginning of Value structure via macro or
// use separate structure for tracking

// Temporary solution: use pointer to structure with flag
typedef struct {
  Value *value;
  int marked;
} GCValue;

// Simpler solution: add marked field to Value
// But since we cannot modify the structure, use hash table
// For simplicity, use array of pairs (value, marked)

// Use separate array for each GC
// Add field to GC structure
// But since we cannot modify the structure, use hash table
// For simplicity, use array of pairs (value, marked) in GC structure itself

// Temporary solution: add marked_flags field to GC via structure extension
// But better to use separate structure for tracking

typedef struct {
  Value *value;
  int marked;
} GCValueInfo;

// Use array for tracking marked objects
static int *get_marked_flags(GC *gc) {
  // For simplicity, use static array of sufficient size
  // In real implementation, add field to GC structure
  static int *marked_flags_static = NULL;
  static int marked_capacity_static = 0;

  if (marked_capacity_static < gc->object_capacity) {
    marked_capacity_static = gc->object_capacity * 2;
    marked_flags_static = (int *)realloc(marked_flags_static,
                                         sizeof(int) * marked_capacity_static);
    memset(marked_flags_static, 0, sizeof(int) * marked_capacity_static);
  }

  return marked_flags_static;
}

static int get_mark_index(GC *gc, Value *value) {
  for (int i = 0; i < gc->object_count; i++) {
    if (gc->objects[i] == value) {
      return i;
    }
  }
  return -1;
}

static void mark_value(GC *gc, Value *value) {
  if (!value)
    return;

  int index = get_mark_index(gc, value);
  if (index < 0)
    return; // Not tracked by GC

  int *marked_flags = get_marked_flags(gc);
  if (marked_flags[index])
    return; // Already marked
  marked_flags[index] = 1;

  // Recursively mark related objects
  switch (value->type) {
  case VALUE_FUNCTION:
    // Mark closure environment
    if (value->function.closure) {
      gc_mark_environment(gc, value->function.closure);
    }
    break;
  case VALUE_ARRAY:
    // Mark all array elements
    for (int i = 0; i < value->array.count; i++) {
      if (value->array.elements[i]) {
        mark_value(gc, value->array.elements[i]);
      }
    }
    break;
  case VALUE_HASHMAP:
    // Mark all hashmap values
    for (int i = 0; i < value->hashmap.count; i++) {
      if (value->hashmap.values[i]) {
        mark_value(gc, value->hashmap.values[i]);
      }
    }
    // Keys are strings, already marked via values
    break;
  case VALUE_STRUCT:
    // Mark struct fields
    if (value->struct_value.fields) {
      gc_mark_environment(gc, value->struct_value.fields);
    }
    break;
  case VALUE_CLASS:
    // Mark class methods
    if (value->class_value.methods) {
      gc_mark_environment(gc, value->class_value.methods);
    }
    // constructor is pointer to AST, not marked
    break;
  case VALUE_OBJECT:
    // Mark object fields
    if (value->object_value.fields) {
      gc_mark_environment(gc, value->object_value.fields);
    }
    // Mark reference to class definition
    if (value->object_value.class_def) {
      mark_value(gc, value->object_value.class_def);
    }
    break;
  case VALUE_EXCEPTION:
    // Exceptions contain only strings, which are already marked
    break;
  case VALUE_LIBRARY:
    // Mark all functions in library environment
    if (value->library.env) {
      gc_mark_environment(gc, value->library.env);
    }
    break;
  case VALUE_PROMISE:
    // Mark promise result if it exists
    if (value->promise.result) {
      mark_value(gc, value->promise.result);
    }
    break;
  case VALUE_STRING:
  case VALUE_NUMBER:
  case VALUE_BOOLEAN:
  case VALUE_NULL:
  case VALUE_NATIVE_FUNCTION:
    // Primitive types do not contain pointers to other objects
    break;
  }
}

void gc_mark_value(GC *gc, Value *value) { mark_value(gc, value); }

// Helper function to check if environment was already visited
// Use simple array of pointers to track visited environments
static int is_environment_visited(Environment **visited, int visited_count,
                                  Environment *env) {
  for (int i = 0; i < visited_count; i++) {
    if (visited[i] == env) {
      return 1; // Already visited
    }
  }
  return 0; // Not visited
}

void gc_mark_environment(GC *gc, Environment *env) {
  if (!env)
    return;

  // Array to track visited environments (protection from cycles)
  static Environment *visited_envs[1024]; // Static array for simplicity
  static int visited_count = 0;

  // Reset counter at start of new garbage collection
  // (this is done in gc_mark_all, but check for safety)
  if (visited_count == 0) {
    // This is new call, reset array
  }

  // Mark all values in environment
  Environment *current = env;
  int depth = 0;
  const int MAX_DEPTH = 1000; // Protection from very deep chains

  while (current && depth < MAX_DEPTH) {
    // Check if we have not visited this environment
    if (is_environment_visited(visited_envs, visited_count, current)) {
      // Already visited, skip (protection from cycles)
      break;
    }

    // Add to visited list
    if (visited_count < 1024) {
      visited_envs[visited_count++] = current;
    }

    for (int i = 0; i < current->count; i++) {
      if (current->values[i]) {
        mark_value(gc, current->values[i]);
      }
    }
    current = current->parent;
    depth++;
  }

  // Reset counter after traversal completion
  visited_count = 0;
}

void gc_mark_all(GC *gc, Interpreter *interpreter) {
  if (!gc || !interpreter)
    return;

  int *marked_flags = get_marked_flags(gc);
  memset(marked_flags, 0, sizeof(int) * gc->object_capacity);

  // Mark all values in global environment
  gc_mark_environment(gc, interpreter->globals);

  // Mark all values in current environment
  gc_mark_environment(gc, interpreter->current);

  // Mark current exception, if exists
  if (interpreter->current_exception) {
    mark_value(gc, interpreter->current_exception);
  }
}

void gc_sweep(GC *gc) {
  if (!gc)
    return;

  int *marked_flags = get_marked_flags(gc);
  int write_index = 0;
  for (int i = 0; i < gc->object_count; i++) {
    Value *value = gc->objects[i];
    int index = get_mark_index(gc, value);

    if (index >= 0 && marked_flags[index]) {
      // Object marked - keep it
      gc->objects[write_index++] = value;
      marked_flags[index] = 0; // Reset flag for next cycle
    } else {
      // Object not marked - remove it
      // Use internal destruction function without GC
      switch (value->type) {
      case VALUE_STRING:
        if (value->string)
          free(value->string);
        break;
      case VALUE_FUNCTION:
        if (value->function.name)
          free(value->function.name);
        break;
      case VALUE_ARRAY:
        if (value->array.elements)
          free(value->array.elements);
        break;
      case VALUE_HASHMAP:
        if (value->hashmap.keys) {
          for (int i = 0; i < value->hashmap.count; i++) {
            if (value->hashmap.keys[i])
              free(value->hashmap.keys[i]);
          }
          free(value->hashmap.keys);
        }
        if (value->hashmap.values)
          free(value->hashmap.values);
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
        break;
      case VALUE_PROMISE:
        // result managed by GC, so not freed here
        break;
      default:
        break;
      }
      free(value);
    }
  }

  gc->object_count = write_index;
}

void gc_collect(GC *gc, Interpreter *interpreter) {
  if (!gc || !interpreter)
    return;

  gc_mark_all(gc, interpreter);
  gc_sweep(gc);

  // Update threshold for next GC
  gc->next_gc_threshold = gc->object_count * GC_THRESHOLD_MULTIPLIER;
}

void gc_set_auto_mode(GC *gc, int enabled) {
  if (!gc)
    return;
  gc->auto_mode = enabled;
}

int gc_get_auto_mode(GC *gc) {
  if (!gc)
    return 0;
  return gc->auto_mode;
}

void gc_check_and_collect(GC *gc, Interpreter *interpreter) {
  if (!gc || !interpreter)
    return;

  if (gc->auto_mode && gc->object_count >= gc->next_gc_threshold) {
    gc_collect(gc, interpreter);
  }
}

int gc_get_object_count(GC *gc) {
  if (!gc)
    return 0;
  return gc->object_count;
}
