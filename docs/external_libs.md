# External Libraries

RezoScript can load and use external C libraries (`.so` files) using the `uselib` statement.

## Table of Contents

- [Loading Libraries](#loading-libraries)
- [Calling Functions](#calling-functions)
- [Library Aliases](#library-aliases)
- [Example: Raylib](#example-raylib)

## Loading Libraries

Use `uselib` to load an external library:

```rzs
uselib "path/to/library.so";
```

The library name (without extension) becomes available as an object:

```rzs
uselib "libs/libmylib.so";
// Creates object: mylib
```

## Library Aliases

You can specify a custom name using `as`:

```rzs
uselib "libs/libraylib.so.5.5.0" as raylib;
// Creates object: raylib
```

## Calling Functions

Call library functions using dot notation:

```rzs
uselib "libs/libmylib.so" as mylib;

mylib.Init();
mylib.DoSomething(10, 20);
mylib.Cleanup();
```

## Example: Raylib

Here's a complete example using the Raylib graphics library:

```rzs
use std;
uselib "tests/libs/libraylib.so.5.5.0" as raylib;

std.println("Initializing window...");
raylib.InitWindow(800, 600, "RezoScript Raylib Test");

std.println("Window created, waiting 2 seconds...");
thread.sleep(2.0);

std.println("Closing window...");
raylib.CloseWindow();

std.println("Done!");
```

### Creating Bindings Module

You can create a module that wraps library functions:

```rzs
// rlibBindings.rzs
uselib "tests/libs/libraylib.so.5.5.0" as raylib;

// Wrapper functions
public fnc initWindow(width, height, title) {
    raylib.InitWindow(width, height, title);
}

public fnc closeWindow() {
    raylib.CloseWindow();
}

public fnc windowShouldClose() {
    return raylib.WindowShouldClose();
}

// main.rzs
use "rlibBindings.rzs";
use std;

initWindow(800, 600, "My Window");

while (!windowShouldClose()) {
    // Game loop
    thread.sleep(0.016);  // ~60 FPS
}

closeWindow();
```

## Library Object

The library object returned by `uselib` contains:

- **Name**: The library name (without extension)
- **Handle**: Internal library handle
- **Environment**: Functions and constants from the library

## Function Signatures

Currently, the FFI (Foreign Function Interface) supports:

- Functions with 0 arguments: `lib.Function()`
- Functions with 3 arguments (int, int, const char*): `lib.Function(10, 20, "text")`

More function signatures will be supported in future versions.

## Getting Constants

You can retrieve constants from libraries:

```rzs
uselib "libs/libmylib.so" as mylib;

var constant = mylib.getConstant("MY_CONSTANT");
```

## Getting Structures

You can retrieve structure definitions:

```rzs
uselib "libs/libmylib.so" as mylib;

var structDef = mylib.getStruct("MyStruct");
```

## Best Practices

1. **Use aliases** - Give libraries meaningful names with `as`
2. **Create wrapper modules** - Wrap library calls in RezoScript functions
3. **Handle errors** - Library functions may fail
4. **Check library availability** - Ensure the library file exists
5. **Document bindings** - Create documentation for your library bindings

## Limitations

- Currently supports limited function signatures
- Type conversion is automatic but limited
- No support for callbacks yet
- Library must be a valid `.so` file

## Troubleshooting

### Library Not Found

```
Error: Failed to load library 'libs/mylib.so': file not found
```

**Solution**: Check the library path is correct and the file exists.

### Function Not Found

```
Error: Function 'MyFunction' not found in library 'mylib'
```

**Solution**: Ensure the function name matches exactly (case-sensitive).

### Symbol Resolution Error

```
Error: Failed to resolve symbol
```

**Solution**: The library may not export the requested symbol, or it may require different linking.

