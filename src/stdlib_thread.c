#include "../include/interpreter.h"
#include "../include/stdlib_api.h"
#include "../include/value.h"
#include "../include/platform.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Global interpreter pointer for threads
static Interpreter *g_interpreter_for_threads = NULL;

// Structure to store thread information
typedef struct {
  thread_t thread;
  int is_running;
  int is_joined;   // Whether join has already been called
  Value *result;
  Interpreter *interpreter;
  Value *function; // Function to execute
  Value **args;    // Function arguments
  int arg_count;   // Number of arguments
  Environment *env;
} ThreadInfo;

// Mutex structure
typedef struct {
  mutex_t mutex;
  int is_locked;
} MutexValue;

// Global array of active threads
static ThreadInfo **g_threads = NULL;
static int g_thread_count = 0;
static mutex_t g_threads_mutex;
static int g_threads_mutex_initialized = 0;

// Mutex to protect interpreter->current from race conditions
static mutex_t g_interpreter_mutex;
static int g_interpreter_mutex_initialized = 0;

// Thread execution function
#if PLATFORM_WINDOWS
static unsigned __stdcall thread_function(void *arg) {
#else
static void *thread_function(void *arg) {
#endif
  ThreadInfo *info = (ThreadInfo *)arg;

  // Execute the function
  if (info->function && info->interpreter &&
      info->function->type == VALUE_FUNCTION) {
    // IMPORTANT: DO NOT modify info->interpreter->current!
    // This causes race conditions with multiple threads.
    // Instead, create a local interpreter for the thread.

    // Create environment for the function
    Environment *closure_env = info->function->function.closure;
    if (!closure_env) {
      closure_env = info->interpreter->globals;
    }
    Environment *closure = environment_create(closure_env);

    // Pass arguments
    for (int i = 0;
         i < info->arg_count && i < info->function->function.param_count; i++) {
      if (info->function->function.params &&
          info->function->function.params[i] &&
          info->function->function.params[i]->type == AST_IDENTIFIER) {
        Value *arg_copy = value_copy(info->args[i]);
        environment_define(
            closure,
            info->function->function.params[i]->literal.identifier_value,
            arg_copy);
      }
    }

    // Initialize return value
    Value *result = value_create_null();
    Value *return_marker = value_create_boolean(0);
    environment_define(closure, "__return__", result);
    environment_define(closure, "__has_return__", return_marker);

    // Execute function body WITHOUT modifying interpreter->current
    // This is safe because interpreter->current is only used for variable lookup
    // and we pass all variables through closure
    if (info->function->function.body) {
      // CRITICAL SECTION: hold mutex until the very end
      mutex_lock(&g_interpreter_mutex);
      
      Environment *saved = info->interpreter->current;
      info->interpreter->current = closure;
      
      interpreter_execute(info->interpreter, info->function->function.body);
      
      // Check if there was a return statement
      Value *has_return = environment_get(closure, "__has_return__");
      if (has_return && has_return->boolean) {
        Value *return_value = environment_get(closure, "__return__");
        if (return_value) {
          value_destroy(result);
          result = value_copy(return_value);
        }
      }
      
      // Save result
      info->result = result;
      
      // Restore BEFORE unlocking mutex
      info->interpreter->current = saved;
      
      // Release mutex AT THE VERY END, before return
      // This ensures that when thread_join returns,
      // interpreter->current is already restored
      mutex_unlock(&g_interpreter_mutex);
    }
    
    // Destroy environment (does NOT touch result, as it was copied)
    environment_destroy(closure);
  }

  info->is_running = 0;
#if PLATFORM_WINDOWS
  return 0;
#else
  return NULL;
#endif
}

// thread.spawn(function, ...args) - creates a new thread
static Value *thread_spawn(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count < 1 || args[0]->type != VALUE_FUNCTION) {
    return value_create_null();
  }

  // Get interpreter from global environment
  Interpreter *interpreter = g_interpreter_for_threads;

  // Try to get from environment (if passed)
  if (!interpreter) {
    // Search in parent environments
    Environment *current_env = env;
    while (current_env && !interpreter) {
      Value *interp_val = environment_get(current_env, "__interpreter__");
      if (interp_val && interp_val->type == VALUE_NUMBER) {
        interpreter = (Interpreter *)(uintptr_t)interp_val->number;
        break;
      }
      current_env = current_env->parent;
    }
  }

  // If not found, return error
  if (!interpreter) {
    return value_create_null();
  }

  // Create structure for thread
  ThreadInfo *info = (ThreadInfo *)calloc(1, sizeof(ThreadInfo));
  if (!info) {
    return value_create_null();
  }

  info->is_running = 1;
  info->is_joined = 0;
  info->result = NULL;
  info->interpreter = interpreter;
  info->function = value_copy(args[0]);
  info->arg_count = arg_count - 1;

  // Copy arguments
  if (info->arg_count > 0) {
    info->args = (Value **)malloc(sizeof(Value *) * info->arg_count);
    for (int i = 0; i < info->arg_count; i++) {
      info->args[i] = value_copy(args[i + 1]);
    }
  } else {
    info->args = NULL;
  }

  // Create environment for thread
  info->env = environment_create(interpreter->globals);

  // Create thread
  if (thread_create(&info->thread, NULL, thread_function, info) != 0) {
    value_destroy(info->function);
    if (info->args) {
      for (int i = 0; i < info->arg_count; i++) {
        value_destroy(info->args[i]);
      }
      free(info->args);
    }
    environment_destroy(info->env);
    free(info);
    return value_create_null();
  }

  // Save thread
  mutex_lock(&g_threads_mutex);
  g_threads = (ThreadInfo **)realloc(g_threads, sizeof(ThreadInfo *) *
                                                    (g_thread_count + 1));
  g_threads[g_thread_count++] = info;
  mutex_unlock(&g_threads_mutex);

  // Return thread ID (index in array)
  return value_create_number((double)(g_thread_count - 1));
}

// thread.join(thread_id) - waits for thread completion
static Value *thread_join_func(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }

  int thread_id = (int)args[0]->number;

  mutex_lock(&g_threads_mutex);
  if (thread_id < 0 || thread_id >= g_thread_count || !g_threads[thread_id]) {
    mutex_unlock(&g_threads_mutex);
    return value_create_null();
  }

  ThreadInfo *info = g_threads[thread_id];
  
  // Check if join has already been called on this thread
  if (info->is_joined) {
    mutex_unlock(&g_threads_mutex);
    // Return saved result (copy)
    if (info->result) {
      return value_copy(info->result);
    }
    return value_create_null();
  }
  
  mutex_unlock(&g_threads_mutex);

  // Wait for thread completion
  if (thread_join(info->thread, NULL) != 0) {  // Use macro
    return value_create_null();
  }

  // Mark that join was called
  mutex_lock(&g_threads_mutex);
  info->is_joined = 1;
  mutex_unlock(&g_threads_mutex);

  // Return copy of result
  Value *result_copy = NULL;
  if (info->result) {
    result_copy = value_copy(info->result);
  } else {
    result_copy = value_create_null();
  }
  
  return result_copy;
}

// thread.sleep(seconds) - sleeps for specified time
static Value *thread_sleep(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }

  double seconds = args[0]->number;
  sleep_us((unsigned int)(seconds * 1000000));

  return value_create_null();
}

// mutex.create() - creates a new mutex
static Value *mutex_create(Environment *env, Value **args, int arg_count) {
  (void)env;
  (void)args;
  (void)arg_count;

  MutexValue *mutex_val = (MutexValue *)calloc(1, sizeof(MutexValue));
  if (!mutex_val) {
    return value_create_null();
  }

  mutex_init(&mutex_val->mutex);
  mutex_val->is_locked = 0;

  // Store in Value as pointer (using number to store pointer)
  Value *result = value_create_number((double)(uintptr_t)mutex_val);
  // TODO: Need to add special VALUE_MUTEX type
  return result;
}

// mutex.lock(mutex) - locks the mutex
static Value *mutex_lock_func(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }

  MutexValue *mutex_val = (MutexValue *)(uintptr_t)args[0]->number;
  if (!mutex_val) {
    return value_create_null();
  }

  mutex_lock(&mutex_val->mutex);  // Use macro
  mutex_val->is_locked = 1;
  return value_create_boolean(1);
}

// mutex.unlock(mutex) - unlocks the mutex
static Value *mutex_unlock_func(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }

  MutexValue *mutex_val = (MutexValue *)(uintptr_t)args[0]->number;
  if (!mutex_val) {
    return value_create_null();
  }

  mutex_unlock(&mutex_val->mutex);  // Use macro
  mutex_val->is_locked = 0;
  return value_create_boolean(1);
}

// mutex.destroy(mutex) - destroys the mutex
static Value *mutex_destroy_func(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_NUMBER) {
    return value_create_null();
  }

  MutexValue *mutex_val = (MutexValue *)(uintptr_t)args[0]->number;
  if (!mutex_val) {
    return value_create_null();
  }

  mutex_destroy(&mutex_val->mutex);  // Use macro
  free(mutex_val);

  return value_create_boolean(1);
}

void stdlib_thread_register(Interpreter *interpreter) {
  // Initialize mutexes if not already initialized
  if (!g_threads_mutex_initialized) {
    mutex_init(&g_threads_mutex);
    g_threads_mutex_initialized = 1;
  }
  if (!g_interpreter_mutex_initialized) {
    mutex_init(&g_interpreter_mutex);
    g_interpreter_mutex_initialized = 1;
  }

  // Save interpreter pointer for threads
  g_interpreter_for_threads = interpreter;

  // Save interpreter in environment for thread access
  environment_define(interpreter->globals, "__interpreter__",
                     value_create_number((double)(uintptr_t)interpreter));

  // Register thread library functions
  environment_define(interpreter->globals, "thread.create",
                     value_create_native_function(thread_spawn));
  environment_define(interpreter->globals, "thread.join",
                     value_create_native_function(thread_join_func));
  environment_define(interpreter->globals, "thread.sleep",
                     value_create_native_function(thread_sleep));

  // Register mutex library functions
  environment_define(interpreter->globals, "mutex.create",
                     value_create_native_function(mutex_create));
  environment_define(interpreter->globals, "mutex.lock",
                     value_create_native_function(mutex_lock_func));
  environment_define(interpreter->globals, "mutex.unlock",
                     value_create_native_function(mutex_unlock_func));
  environment_define(interpreter->globals, "mutex.destroy",
                     value_create_native_function(mutex_destroy_func));
}
