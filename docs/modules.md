# Modules

RezoScript supports a module system that allows you to organize code into separate files and reuse code across projects.

## Table of Contents

- [Importing Modules](#importing-modules)
- [Module Resolution](#module-resolution)
- [Access Modifiers](#access-modifiers)
- [Exporting](#exporting)

## Importing Modules

Use the `use` statement to import modules:

```rzs
use "math.rzs";
use "./utils.rzs";
use "/absolute/path/to/module.rzs";
```

After importing, you can use functions and variables from the module:

```rzs
// math.rzs
fnc add(a, b) {
    return a + b;
}

// main.rzs
use "math.rzs";
var result = add(5, 3);
```

## Module Resolution

The interpreter searches for modules in the following order:

1. **Absolute paths** - If the path starts with `/` or `./`
2. **Script directory** - The directory containing the current script
3. **Interpreter directory** - The directory where the interpreter executable is located
4. **Full path from root** - Complete path from filesystem root

Example:

```rzs
// If script is at /home/user/project/main.rzs
use "utils.rzs";  // Searches:
                  // 1. /home/user/project/utils.rzs
                  // 2. /path/to/interpreter/utils.rzs
```

## Access Modifiers

Modules support access modifiers for functions and variables:

### `public`

Public functions and variables are accessible from other modules:

```rzs
// module.rzs
public fnc publicFunction(x) {
    return x * 2;
}

public var publicVar = 100;
```

### `private`

Private functions and variables are only accessible within the same module:

```rzs
// module.rzs
private fnc privateFunction(x) {
    return x + 1;
}

private var privateVar = 50;
```

### `static`

Static functions and variables belong to the module itself:

```rzs
// module.rzs
static var moduleCounter = 0;

static fnc incrementCounter() {
    moduleCounter = moduleCounter + 1;
}
```

### `export`

Export makes functions and variables available for external use:

```rzs
// module.rzs
export fnc exportedFunction(x) {
    return x * 3;
}
```

## Examples

### Simple Module

```rzs
// math.rzs
public fnc add(a, b) {
    return a + b;
}

public fnc multiply(a, b) {
    return a * b;
}

// main.rzs
use "math.rzs";
use std;

var sum = add(5, 3);
var product = multiply(4, 2);

std.println("Sum:", sum);        // 8
std.println("Product:", product); // 8
```

### Module with Private Functions

```rzs
// calculator.rzs
private fnc validate(x) {
    return x != null && x >= 0;
}

public fnc sqrt(x) {
    if (!validate(x)) {
        return null;
    }
    return std.sqrt(x);
}

// main.rzs
use "calculator.rzs";
use std;

var result = sqrt(16);  // 4.0
// validate(16);        // Error: private function
```

### Module with Constants

```rzs
// constants.rzs
public var PI = 3.14159;
public var E = 2.71828;

// main.rzs
use "constants.rzs";
use std;

std.println("PI =", PI);
std.println("E =", E);
```

### Nested Module Access

Modules can be organized in subdirectories:

```rzs
// utils/math.rzs
public fnc add(a, b) {
    return a + b;
}

// main.rzs
use "utils/math.rzs";
var result = add(5, 3);
```

## Best Practices

1. **Use descriptive module names** - Make it clear what the module provides
2. **Keep modules focused** - Each module should have a single responsibility
3. **Use access modifiers** - Control what is exposed to other modules
4. **Document public APIs** - Add comments for exported functions
5. **Avoid circular dependencies** - Module A shouldn't import Module B if B imports A

