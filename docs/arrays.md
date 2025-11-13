# Arrays

Arrays in RezoScript are dynamic collections that can hold values of any type.

## Table of Contents

- [Creating Arrays](#creating-arrays)
- [Accessing Elements](#accessing-elements)
- [Array Methods](#array-methods)
- [Nested Arrays](#nested-arrays)

## Creating Arrays

Arrays are created using square brackets:

```rzs
var empty = [];
var numbers = [1, 2, 3, 4, 5];
var mixed = [1, "hello", true, null];
```

## Accessing Elements

Access elements by index (0-based):

```rzs
var arr = [10, 20, 30];
var first = arr[0];   // 10
var second = arr[1];   // 20
var third = arr[2];    // 30
```

Modify elements by assignment:

```rzs
var arr = [1, 2, 3];
arr[0] = 100;
// arr is now [100, 2, 3]
```

## Array Methods

### .length

Returns the number of elements in the array:

```rzs
var arr = [1, 2, 3];
var len = arr.length;  // 3
```

### .add(value)

Adds an element to the end of the array:

```rzs
var arr = [1, 2];
arr.add(3);
// arr is now [1, 2, 3]
```

### .push(value)

Alias for `.add()`:

```rzs
var arr = [1, 2];
arr.push(3);
// arr is now [1, 2, 3]
```

### .get(index)

Returns the element at the specified index:

```rzs
var arr = [10, 20, 30];
var value = arr.get(1);  // 20
```

### .set(index, value)

Sets the element at the specified index:

```rzs
var arr = [1, 2, 3];
arr.set(1, 100);
// arr is now [1, 100, 3]
```

### .remove(index)

Removes the element at the specified index:

```rzs
var arr = [1, 2, 3];
arr.remove(1);
// arr is now [1, 3]
```

## Iterating Over Arrays

Use a for loop to iterate:

```rzs
var arr = [10, 20, 30];

for (var i = 0; i < arr.length; i = i + 1) {
    std.println(arr[i]);
}
```

## Nested Arrays

Arrays can contain other arrays:

```rzs
var matrix = [
    [1, 2, 3],
    [4, 5, 6],
    [7, 8, 9]
];

var value = matrix[1][2];  // 6
```

## Examples

### Basic Operations

```rzs
use std;

var fruits = ["apple", "banana"];
std.println("Initial:", fruits.length);  // 2

fruits.push("orange");
std.println("After push:", fruits.length);  // 3

fruits[0] = "grape";
std.println("First fruit:", fruits[0]);  // "grape"
```

### Array Manipulation

```rzs
use std;

var numbers = [];
for (var i = 0; i < 5; i = i + 1) {
    numbers.push(i * 10);
}
// numbers is [0, 10, 20, 30, 40]

numbers.remove(2);
// numbers is [0, 10, 30, 40]

std.println("Length:", numbers.length);  // 4
```

### Finding Elements

```rzs
use std;

var arr = [10, 20, 30, 40, 50];
var target = 30;

for (var i = 0; i < arr.length; i = i + 1) {
    if (arr[i] == target) {
        std.println("Found at index:", i);
        break;
    }
}
```

