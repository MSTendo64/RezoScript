# Hashmaps

Hashmaps (also called dictionaries or maps) are key-value data structures in RezoScript.

## Table of Contents

- [Creating Hashmaps](#creating-hashmaps)
- [Accessing Values](#accessing-values)
- [Hashmap Methods](#hashmap-methods)
- [Examples](#examples)

## Creating Hashmaps

Create hashmaps using curly braces with key-value pairs:

```rzs
var empty = {};
var map = {
    "name": "Alice",
    "age": 30,
    "city": "New York"
};
```

Keys can be strings or numbers:

```rzs
var map = {
    "name": "Bob",
    42: "answer",
    true: "yes"
};
```

## Accessing Values

Access values using square bracket notation:

```rzs
var person = {
    "name": "Alice",
    "age": 30
};

var name = person["name"];  // "Alice"
var age = person["age"];   // 30
```

Modify values by assignment:

```rzs
person["age"] = 31;
person["city"] = "Boston";
```

## Hashmap Methods

### .size

Returns the number of key-value pairs:

```rzs
var map = {"a": 1, "b": 2};
var size = map.size;  // 2
```

### .length

Alias for `.size`:

```rzs
var map = {"a": 1, "b": 2};
var len = map.length;  // 2
```

### .get(key)

Returns the value for a key:

```rzs
var map = {"name": "Alice"};
var name = map.get("name");  // "Alice"
```

### .set(key, value)

Sets a key-value pair:

```rzs
var map = {};
map.set("key", "value");
```

### .remove(key)

Removes a key-value pair:

```rzs
var map = {"a": 1, "b": 2};
map.remove("a");
// map is now {"b": 2}
```

### .has(key)

Checks if a key exists:

```rzs
var map = {"name": "Alice"};
var hasName = map.has("name");  // true
var hasAge = map.has("age");    // false
```

### .contains(key)

Alias for `.has()`:

```rzs
var map = {"name": "Alice"};
var contains = map.contains("name");  // true
```

### .keys()

Returns an array of all keys:

```rzs
var map = {"a": 1, "b": 2, "c": 3};
var keys = map.keys();  // ["a", "b", "c"]
```

### .values()

Returns an array of all values:

```rzs
var map = {"a": 1, "b": 2, "c": 3};
var values = map.values();  // [1, 2, 3]
```

## Examples

### Basic Usage

```rzs
use std;

var person = {
    "name": "John Doe",
    "age": 30,
    "email": "john@example.com"
};

std.println("Name:", person["name"]);
std.println("Age:", person["age"]);
std.println("Size:", person.size);
```

### Adding and Removing

```rzs
use std;

var map = {};
map.set("key1", "value1");
map.set("key2", "value2");

std.println("Size:", map.size);  // 2

map.remove("key1");
std.println("Size after remove:", map.size);  // 1
```

### Checking Existence

```rzs
use std;

var config = {
    "host": "localhost",
    "port": 8080
};

if (config.has("host")) {
    std.println("Host:", config["host"]);
}

if (!config.has("timeout")) {
    config.set("timeout", 30);
}
```

### Iterating Over Keys

```rzs
use std;

var map = {
    "apple": "red",
    "banana": "yellow",
    "grape": "purple"
};

var keys = map.keys();
for (var i = 0; i < keys.length; i = i + 1) {
    var key = keys[i];
    std.println(key, "->", map[key]);
}
```

### Iterating Over Values

```rzs
use std;

var scores = {
    "Alice": 95,
    "Bob": 87,
    "Charlie": 92
};

var values = scores.values();
var sum = 0;
for (var i = 0; i < values.length; i = i + 1) {
    sum = sum + values[i];
}

var average = sum / values.length;
std.println("Average score:", average);
```

### Nested Hashmaps

```rzs
use std;

var user = {
    "name": "Alice",
    "address": {
        "street": "123 Main St",
        "city": "New York",
        "zip": "10001"
    }
};

std.println("Name:", user["name"]);
std.println("City:", user["address"]["city"]);
```

### Using Hashmaps as Configuration

```rzs
use std;

var config = {
    "database": {
        "host": "localhost",
        "port": 5432,
        "name": "mydb"
    },
    "server": {
        "port": 8080,
        "timeout": 30
    }
};

std.println("DB Host:", config["database"]["host"]);
std.println("Server Port:", config["server"]["port"]);
```

## Best Practices

1. **Use descriptive keys** - Make key names clear and meaningful
2. **Check existence** - Use `.has()` before accessing keys
3. **Handle missing keys** - Provide default values when needed
4. **Use for configuration** - Hashmaps are great for settings
5. **Nest appropriately** - Use nested hashmaps for complex data

