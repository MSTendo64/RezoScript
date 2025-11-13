#include "../include/interpreter.h"
#include "../include/stdlib_api.h"
#include "../include/value.h"
#include "../include/platform.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if PLATFORM_WINDOWS
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// file.exists(path) - checks existence of file/folder
static Value *file_exists(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  #if PLATFORM_WINDOWS
  DWORD dwAttrib = GetFileAttributesA(args[0]->string);
  return value_create_boolean(dwAttrib != INVALID_FILE_ATTRIBUTES);
  #else
  struct stat st;
  if (stat(args[0]->string, &st) == 0) {
    return value_create_boolean(1);
  }
  return value_create_boolean(0);
  #endif
}

// file.isFile(path) - checks if path is a file
static Value *file_isFile(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  #if PLATFORM_WINDOWS
  DWORD dwAttrib = GetFileAttributesA(args[0]->string);
  return value_create_boolean(
    dwAttrib != INVALID_FILE_ATTRIBUTES && 
    !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY)
  );
  #else
  struct stat st;
  if (stat(args[0]->string, &st) == 0) {
    return value_create_boolean(S_ISREG(st.st_mode));
  }
  return value_create_boolean(0);
  #endif
}

// file.isDir(path) - checks if path is a directory
static Value *file_isDir(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  #if PLATFORM_WINDOWS
  DWORD dwAttrib = GetFileAttributesA(args[0]->string);
  return value_create_boolean(
    dwAttrib != INVALID_FILE_ATTRIBUTES && 
    (dwAttrib & FILE_ATTRIBUTE_DIRECTORY)
  );
  #else
  struct stat st;
  if (stat(args[0]->string, &st) == 0) {
    return value_create_boolean(S_ISDIR(st.st_mode));
  }
  return value_create_boolean(0);
  #endif
}

// file.read(path) - reads file content as string
static Value *file_read(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_null();
  }

  FILE *file = fopen(args[0]->string, "r");
  if (!file) {
    return value_create_null();
  }

  fseek(file, 0, SEEK_END);
  long length = ftell(file);
  fseek(file, 0, SEEK_SET);

  char *buffer = (char *)malloc(length + 1);
  if (!buffer) {
    fclose(file);
    return value_create_null();
  }

  size_t read = fread(buffer, 1, length, file);
  buffer[read] = '\0';

  fclose(file);

  Value *result = value_create_string(buffer);
  free(buffer);
  return result;
}

// file.write(path, content) - writes string to file
static Value *file_write(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 2 || args[0]->type != VALUE_STRING ||
      args[1]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  FILE *file = fopen(args[0]->string, "w");
  if (!file) {
    return value_create_boolean(0);
  }

  size_t written = fwrite(args[1]->string, 1, strlen(args[1]->string), file);
  fclose(file);

  return value_create_boolean(written == strlen(args[1]->string));
}

// file.append(path, content) - appends string to end of file
static Value *file_append(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 2 || args[0]->type != VALUE_STRING ||
      args[1]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  FILE *file = fopen(args[0]->string, "a");
  if (!file) {
    return value_create_boolean(0);
  }

  size_t written = fwrite(args[1]->string, 1, strlen(args[1]->string), file);
  fclose(file);

  return value_create_boolean(written == strlen(args[1]->string));
}

// file.remove(path) - removes file
static Value *file_remove(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  if (remove(args[0]->string) == 0) {
    return value_create_boolean(1);
  }

  return value_create_boolean(0);
}

// file.rename(oldPath, newPath) - renames file
static Value *file_rename(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 2 || args[0]->type != VALUE_STRING ||
      args[1]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  if (rename(args[0]->string, args[1]->string) == 0) {
    return value_create_boolean(1);
  }

  return value_create_boolean(0);
}

// file.mkdir(path) - creates directory
static Value *file_mkdir(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  // Create directory
  #if PLATFORM_WINDOWS
  if (_mkdir(args[0]->string) == 0) {
    return value_create_boolean(1);
  }
  // If directory already exists, consider it success
  if (errno == EEXIST) {
    return value_create_boolean(1);
  }
  #else
  if (mkdir(args[0]->string, 0755) == 0) {
    return value_create_boolean(1);
  }
  // If directory already exists, consider it success
  if (errno == EEXIST) {
    return value_create_boolean(1);
  }
  #endif
  return value_create_boolean(0);
}

// file.rmdir(path) - removes directory
static Value *file_rmdir(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_boolean(0);
  }

  #if PLATFORM_WINDOWS
  if (_rmdir(args[0]->string) == 0) {
    return value_create_boolean(1);
  }
  #else
  if (rmdir(args[0]->string) == 0) {
    return value_create_boolean(1);
  }
  #endif
  return value_create_boolean(0);
}

// file.listDir(path) - returns array of file names in directory
static Value *file_listDir(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_null();
  }

  Value *array = value_create_array();
  #if PLATFORM_WINDOWS
  WIN32_FIND_DATAA findData;
  char searchPath[MAX_PATH];
  snprintf(searchPath, MAX_PATH, "%s\\*", args[0]->string);
  HANDLE hFind = FindFirstFileA(searchPath, &findData);
  if (hFind != INVALID_HANDLE_VALUE) {
    do {
      if (strcmp(findData.cFileName, ".") != 0 && strcmp(findData.cFileName, "..") != 0) {
        Value *name = value_create_string(findData.cFileName);
        if (array->array.count >= array->array.capacity) {
          int new_capacity = array->array.capacity == 0 ? 4 : array->array.capacity * 2;
          array->array.elements = (Value **)realloc(array->array.elements, sizeof(Value *) * new_capacity);
          array->array.capacity = new_capacity;
        }
        array->array.elements[array->array.count++] = name;
      }
    } while (FindNextFileA(hFind, &findData));
    FindClose(hFind);
  } else {
    return value_create_null();
  }
  #else
  DIR *dir = opendir(args[0]->string);
  if (!dir) {
    return value_create_null();
  }

  struct dirent *entry;
  while ((entry = readdir(dir)) != NULL) {
    // Skip . and ..
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
      continue;
    }

    Value *name = value_create_string(entry->d_name);
    if (array->array.count >= array->array.capacity) {
      int new_capacity = array->array.capacity == 0 ? 4 : array->array.capacity * 2;
      array->array.elements = (Value **)realloc(array->array.elements, sizeof(Value *) * new_capacity);
      array->array.capacity = new_capacity;
    }
    array->array.elements[array->array.count++] = name;
  }

  closedir(dir);
  #endif
  return array;
}

// file.getCwd() - returns current working directory
static Value *file_getCwd(Environment *env, Value **args, int arg_count) {
  (void)env;
  (void)args;
  (void)arg_count;

  #if PLATFORM_WINDOWS
  char *cwd = (char *)malloc(MAX_PATH);
  if (!_getcwd(cwd, MAX_PATH)) {
    free(cwd);
    return value_create_null();
  }
  #else
  char *cwd = getcwd(NULL, 0);
  #endif
  if (!cwd) {
    return value_create_null();
  }

  Value *result = value_create_string(cwd);
  free(cwd);
  return result;
}

// file.getDir(path) - returns directory from path to file
static Value *file_getDir(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_null();
  }

  char *path_copy = (char *)malloc(strlen(args[0]->string) + 1);
  strcpy(path_copy, args[0]->string);
  char *dir = platform_dirname(path_copy);
  Value *result = value_create_string(dir);
  free(path_copy);
  return result;
}

// file.getBaseName(path) - returns file name from path
static Value *file_getBaseName(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count != 1 || args[0]->type != VALUE_STRING) {
    return value_create_null();
  }

  char *path_copy = (char *)malloc(strlen(args[0]->string) + 1);
  strcpy(path_copy, args[0]->string);
  char *name = platform_basename(path_copy);
  Value *result = value_create_string(name);
  free(path_copy);
  return result;
}

void stdlib_file_register(Interpreter *interpreter) {
  // Register file library functions with prefix file.
  environment_define(interpreter->globals, "file.exists",
                     value_create_native_function(file_exists));
  environment_define(interpreter->globals, "file.isFile",
                     value_create_native_function(file_isFile));
  environment_define(interpreter->globals, "file.isDir",
                     value_create_native_function(file_isDir));
  environment_define(interpreter->globals, "file.read",
                     value_create_native_function(file_read));
  environment_define(interpreter->globals, "file.write",
                     value_create_native_function(file_write));
  environment_define(interpreter->globals, "file.append",
                     value_create_native_function(file_append));
  environment_define(interpreter->globals, "file.remove",
                     value_create_native_function(file_remove));
  environment_define(interpreter->globals, "file.rename",
                     value_create_native_function(file_rename));
  environment_define(interpreter->globals, "file.mkdir",
                     value_create_native_function(file_mkdir));
  environment_define(interpreter->globals, "file.rmdir",
                     value_create_native_function(file_rmdir));
  environment_define(interpreter->globals, "file.listDir",
                     value_create_native_function(file_listDir));
  environment_define(interpreter->globals, "file.getCwd",
                     value_create_native_function(file_getCwd));
  environment_define(interpreter->globals, "file.getDir",
                     value_create_native_function(file_getDir));
  environment_define(interpreter->globals, "file.getBaseName",
                     value_create_native_function(file_getBaseName));
}
