#ifndef GC_H
#define GC_H

#include "interpreter.h"
#include "value.h"

typedef struct GC GC;

struct GC {
  Value **objects; // Array of all tracked objects
  int object_count;    // Number of objects
  int object_capacity; // Array capacity
  int auto_mode; // Automatic mode (1) or manual (0)
  int next_gc_threshold; // Threshold for next GC
};

// Create and destroy GC
GC *gc_create(void);
void gc_destroy(GC *gc);

// Register objects
void gc_register_object(GC *gc, Value *value);
void gc_unregister_object(GC *gc, Value *value);

// Mark-and-sweep algorithm
void gc_mark_value(GC *gc, Value *value);
void gc_mark_environment(GC *gc, Environment *env);
void gc_mark_all(GC *gc, Interpreter *interpreter);
void gc_sweep(GC *gc);
void gc_collect(GC *gc, Interpreter *interpreter);

// Automatic mode
void gc_set_auto_mode(GC *gc, int enabled);
int gc_get_auto_mode(GC *gc);
void gc_check_and_collect(GC *gc, Interpreter *interpreter);

// Statistics
int gc_get_object_count(GC *gc);

#endif
