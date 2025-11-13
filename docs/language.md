# Language Syntax

RezoScript is a dynamically-typed scripting language with a C-like syntax.

## Table of Contents

- [Variables](#variables)
- [Data Types](#data-types)
- [Operators](#operators)
- [Functions](#functions)
- [Control Flow](#control-flow)
- [Comments](#comments)

## Variables

Variables are declared using the `var` keyword:

```rzs
var x = 10;
var name = "RezoScript";
var isActive = true;
var empty = null;
```

Variables can be reassigned:

```rzs
var x = 10;
x = 20;
```

## Data Types

### Numbers

RezoScript supports both integers and floating-point numbers:

```rzs
var intValue = 42;
var floatValue = 3.14;
var negative = -10;
```

### Strings

Strings are enclosed in double quotes:

```rzs
var greeting = "Hello, World!";
var emptyString = "";
```

**F-strings** (formatted strings) allow expression interpolation:

```rzs
var name = "Alice";
var message = f"Hello, {name}!";
// Result: "Hello, Alice!"

var x = 10;
var y = 20;
var sum = f"Sum: {x + y}";
// Result: "Sum: 30"
```

To include literal curly braces, use `{{` and `}}`:

```rzs
var text = f"Value: {{x}}";
// Result: "Value: {x}"
```

### Booleans

```rzs
var isTrue = true;
var isFalse = false;
```

### Null

```rzs
var empty = null;
```

## Operators

### Arithmetic Operators

```rzs
var a = 10 + 5;   // 15
var b = 10 - 5;   // 5
var c = 10 * 5;   // 50
var d = 10 / 5;   // 2
var e = 10 % 3;   // 1 (modulo)
```

### Comparison Operators

```rzs
var eq = (10 == 10);  // true
var ne = (10 != 5);   // true
var lt = (5 < 10);    // true
var le = (5 <= 10);   // true
var gt = (10 > 5);    // true
var ge = (10 >= 5);   // true
```

### Logical Operators

```rzs
var and = (true && false);  // false
var or = (true || false);   // true
var not = (!true);          // false
```

### Unary Operators

```rzs
var neg = -10;     // -10
var pos = +10;     // 10
```

## Functions

Functions are declared using the `fnc` keyword:

```rzs
fnc greet(name) {
    return f"Hello, {name}!";
}

var message = greet("World");
```

Functions can have multiple parameters:

```rzs
fnc add(a, b, c) {
    return a + b + c;
}

var sum = add(1, 2, 3);
```

Functions without a return statement return `null`:

```rzs
fnc printMessage(msg) {
    std.println(msg);
    // Returns null implicitly
}
```

## Control Flow

### If-Else

```rzs
if (x > 10) {
    std.println("Large");
} else if (x > 5) {
    std.println("Medium");
} else {
    std.println("Small");
}
```

### While Loop

```rzs
var i = 0;
while (i < 10) {
    std.println(i);
    i = i + 1;
}
```

### For Loop

```rzs
for (var i = 0; i < 10; i = i + 1) {
    std.println(i);
}
```

For loop components:
- Initialization: `var i = 0`
- Condition: `i < 10`
- Increment: `i = i + 1`

## Comments

Single-line comments:

```rzs
// This is a comment
var x = 10; // Inline comment
```

Multi-line comments:

```rzs
/*
 * This is a
 * multi-line comment
 */
```

## Truthiness

The following values are considered "falsy":
- `false`
- `null`
- `0` (number zero)
- `""` (empty string)

All other values are "truthy".

## Scope

Variables are function-scoped:

```rzs
var global = 10;

fnc test() {
    var local = 20;
    std.println(global);  // 10
    std.println(local);   // 20
}

std.println(global);  // 10
// std.println(local); // Error: undefined variable
```

## Type Coercion

RezoScript performs automatic type coercion in certain contexts:

```rzs
var num = 10;
var str = "Value: " + num;  // "Value: 10"
```

Numbers are automatically converted to strings when concatenated.

