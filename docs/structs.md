# Structs

Structs allow you to create custom data types with named fields, similar to C structs.

## Table of Contents

- [Defining Structs](#defining-structs)
- [Creating Instances](#creating-instances)
- [Accessing Fields](#accessing-fields)
- [Nested Structs](#nested-structs)

## Defining Structs

Structs are defined using the `struct` keyword:

```rzs
struct Point {
    x, y
}
```

Multiple fields are separated by commas:

```rzs
struct Person {
    name, age, email
}
```

## Creating Instances

Create struct instances using the struct name followed by field assignments:

```rzs
struct Point {
    x, y
}

var p = Point { x = 10, y = 20 };
```

All fields must be provided:

```rzs
struct Person {
    name, age
}

var person = Person { name = "Alice", age = 30 };
```

## Accessing Fields

Access fields using dot notation:

```rzs
struct Point {
    x, y
}

var p = Point { x = 10, y = 20 };
std.println(p.x);  // 10
std.println(p.y);  // 20
```

Modify fields by assignment:

```rzs
var p = Point { x = 10, y = 20 };
p.x = 100;
p.y = 200;
```

## Nested Structs

Structs can contain other structs:

```rzs
struct Point {
    x, y
}

struct Rectangle {
    topLeft, bottomRight
}

var rect = Rectangle {
    topLeft = Point { x = 0, y = 0 },
    bottomRight = Point { x = 100, y = 100 }
};

std.println(rect.topLeft.x);  // 0
```

## Examples

### Basic Usage

```rzs
use std;

struct Point {
    x, y
}

var p1 = Point { x = 10, y = 20 };
var p2 = Point { x = 30, y = 40 };

std.println("Point 1:", p1.x, p1.y);
std.println("Point 2:", p2.x, p2.y);
```

### Complex Struct

```rzs
use std;

struct Address {
    street, city, zip
}

struct Person {
    name, age, address
}

var person = Person {
    name = "John Doe",
    age = 30,
    address = Address {
        street = "123 Main St",
        city = "New York",
        zip = "10001"
    }
};

std.println(person.name);
std.println(person.address.city);
```

### Struct as Function Parameter

```rzs
use std;

struct Point {
    x, y
}

fnc distance(p1, p2) {
    var dx = p2.x - p1.x;
    var dy = p2.y - p1.y;
    return std.sqrt(dx * dx + dy * dy);
}

var p1 = Point { x = 0, y = 0 };
var p2 = Point { x = 3, y = 4 };

var dist = distance(p1, p2);
std.println("Distance:", dist);  // 5.0
```

### Struct in Arrays

```rzs
use std;

struct Point {
    x, y
}

var points = [
    Point { x = 0, y = 0 },
    Point { x = 10, y = 10 },
    Point { x = 20, y = 20 }
];

for (var i = 0; i < points.length; i = i + 1) {
    std.println("Point", i, ":", points[i].x, points[i].y);
}
```

