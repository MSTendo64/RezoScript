# Exception Handling

RezoScript provides exception handling with `try-catch-finally` blocks.

## Table of Contents

- [Throwing Exceptions](#throwing-exceptions)
- [Catching Exceptions](#catching-exceptions)
- [Finally Blocks](#finally-blocks)
- [Exception Propagation](#exception-propagation)
- [Examples](#examples)

## Throwing Exceptions

Use `throw` to throw an exception:

```rzs
throw "Something went wrong!";
```

You can throw strings or exception objects:

```rzs
throw "Error message";

// Or create an exception object
var ex = exception("TypeError", "Invalid type");
throw ex;
```

## Catching Exceptions

Use `try-catch` to handle exceptions:

```rzs
try {
    // Code that might throw
    throw "An error occurred";
} catch (error) {
    // Handle the exception
    std.println("Caught:", error);
}
```

## Finally Blocks

Use `finally` to execute code regardless of whether an exception occurred:

```rzs
try {
    // Code that might throw
    throw "Error";
} catch (error) {
    // Handle exception
    std.println("Error:", error);
} finally {
    // Always executed
    std.println("Cleanup");
}
```

## Exception Propagation

Exceptions propagate up the call stack until caught:

```rzs
fnc risky() {
    throw "Error in risky()";
}

fnc caller() {
    risky();  // Exception propagates here
}

try {
    caller();  // Exception propagates here
} catch (error) {
    std.println("Caught:", error);  // Caught here
}
```

## Examples

### Basic Exception Handling

```rzs
use std;

try {
    var x = 10 / 0;  // Division by zero
} catch (error) {
    std.println("Caught error:", error);
}
```

### Custom Error Messages

```rzs
use std;

fnc divide(a, b) {
    if (b == 0) {
        throw "Division by zero!";
    }
    return a / b;
}

try {
    var result = divide(10, 0);
} catch (error) {
    std.println("Error:", error);
}
```

### Finally for Cleanup

```rzs
use std;

var resource = null;

try {
    resource = "opened";
    std.println("Using resource");
    throw "Something went wrong";
} catch (error) {
    std.println("Error occurred:", error);
} finally {
    if (resource) {
        std.println("Cleaning up resource");
        resource = null;
    }
}
```

### Nested Try-Catch

```rzs
use std;

try {
    try {
        throw "Inner error";
    } catch (inner) {
        std.println("Inner caught:", inner);
        throw "Outer error";  // Re-throw
    }
} catch (outer) {
    std.println("Outer caught:", outer);
}
```

### Exception in Functions

```rzs
use std;

fnc processData(data) {
    if (!data) {
        throw "Data is null";
    }
    if (data.length == 0) {
        throw "Data is empty";
    }
    return data.length;
}

try {
    var result = processData(null);
} catch (error) {
    std.println("Processing failed:", error);
}
```

### Multiple Error Types

```rzs
use std;

fnc validate(value) {
    if (value == null) {
        throw "ValueError: null value";
    }
    if (value < 0) {
        throw "ValueError: negative value";
    }
    return value;
}

try {
    validate(-5);
} catch (error) {
    if (std.indexOf(error, "null") >= 0) {
        std.println("Null value error");
    } else if (std.indexOf(error, "negative") >= 0) {
        std.println("Negative value error");
    } else {
        std.println("Unknown error:", error);
    }
}
```

## Best Practices

1. **Always handle exceptions** - Don't let exceptions go uncaught
2. **Use finally for cleanup** - Ensure resources are freed
3. **Provide meaningful messages** - Make error messages descriptive
4. **Catch specific errors** - Handle different error types appropriately
5. **Don't catch and ignore** - At least log the error

## Error Types

Currently, exceptions are primarily strings. Future versions may support typed exceptions:

```rzs
// Future: Typed exceptions
throw TypeError("Invalid type");
throw ValueError("Invalid value");
```

