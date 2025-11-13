# Standard Library

RezoScript provides a comprehensive standard library accessible through the `std` module.

## Table of Contents

- [Output](#output)
- [Mathematical Functions](#mathematical-functions)
- [Type Conversion](#type-conversion)
- [String Operations](#string-operations)

## Output

### std.println(...)

Prints values to standard output, separated by spaces:

```rzs
use std;

std.println("Hello", "World");        // Hello World
std.println(42);                      // 42
std.println(true, false);             // 1 0
```

## Mathematical Functions

### std.sqrt(x)

Returns the square root of a number:

```rzs
use std;

var result = std.sqrt(16);  // 4.0
```

### std.pow(base, exponent)

Returns base raised to the power of exponent:

```rzs
use std;

var result = std.pow(2, 3);  // 8.0
```

### std.abs(x)

Returns the absolute value of a number:

```rzs
use std;

var result = std.abs(-10);  // 10.0
```

### std.max(a, b)

Returns the maximum of two numbers:

```rzs
use std;

var result = std.max(10, 20);  // 20.0
```

### std.min(a, b)

Returns the minimum of two numbers:

```rzs
use std;

var result = std.min(10, 20);  // 10.0
```

### std.floor(x)

Returns the largest integer less than or equal to x:

```rzs
use std;

var result = std.floor(3.7);  // 3.0
```

### std.ceil(x)

Returns the smallest integer greater than or equal to x:

```rzs
use std;

var result = std.ceil(3.2);  // 4.0
```

### std.round(x)

Returns the nearest integer to x:

```rzs
use std;

var result = std.round(3.5);  // 4.0
var result2 = std.round(3.2); // 3.0
```

## Type Conversion

### std.toString(value)

Converts a value to a string:

```rzs
use std;

var str = std.toString(42);      // "42"
var str2 = std.toString(true);   // "1"
```

### std.toNumber(str)

Converts a string to a number:

```rzs
use std;

var num = std.toNumber("42");    // 42.0
var num2 = std.toNumber("3.14"); // 3.14
```

## String Operations

### std.length(str)

Returns the length of a string:

```rzs
use std;

var len = std.length("Hello");  // 5
```

### std.substring(str, start, end)

Extracts a substring from a string:

```rzs
use std;

var sub = std.substring("Hello", 0, 3);  // "Hel"
```

### std.indexOf(str, substr)

Returns the index of the first occurrence of a substring:

```rzs
use std;

var idx = std.indexOf("Hello", "ll");  // 2
```

## Usage Example

```rzs
use std;

// Output
std.println("Calculating...");

// Math
var x = 16;
var sqrt = std.sqrt(x);
var power = std.pow(2, 8);

std.println("Square root of", x, "=", sqrt);
std.println("2^8 =", power);

// Type conversion
var numStr = std.toString(42);
var num = std.toNumber("3.14");

std.println("String:", numStr, "Number:", num);
```

