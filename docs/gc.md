# Garbage Collector

RezoScript includes a garbage collector (GC) for automatic memory management.

## Table of Contents

- [Automatic Mode](#automatic-mode)
- [Manual Mode](#manual-mode)
- [GC Functions](#gc-functions)
- [Best Practices](#best-practices)

## Automatic Mode

By default, the garbage collector runs automatically:

```rzs
// GC runs automatically when needed
var arr = [];
for (var i = 0; i < 1000; i = i + 1) {
    arr.push(i);
}
// GC will collect unused objects automatically
```

## Manual Mode

You can control the garbage collector manually using the `gc` module:

```rzs
use gc;

// Switch to manual mode
gc.setAutoMode(false);

// Manually trigger collection
gc.collect();

// Switch back to automatic mode
gc.setAutoMode(true);
```

## GC Functions

### gc.collect()

Manually triggers a garbage collection:

```rzs
use gc;

gc.collect();
```

### gc.setAutoMode(enabled)

Sets automatic garbage collection mode:

```rzs
use gc;

gc.setAutoMode(true);   // Enable automatic mode
gc.setAutoMode(false);  // Disable automatic mode
```

### gc.getAutoMode()

Returns the current automatic mode status:

```rzs
use gc;
use std;

var isAuto = gc.getAutoMode();
std.println("Auto mode:", isAuto);
```

### gc.getObjectCount()

Returns the number of objects currently tracked by the GC:

```rzs
use gc;
use std;

var count = gc.getObjectCount();
std.println("Objects tracked:", count);
```

## Examples

### Automatic Collection

```rzs
use std;

// GC runs automatically
var data = [];
for (var i = 0; i < 10000; i = i + 1) {
    data.push(i);
}

// GC will collect when threshold is reached
std.println("Data created, GC will run automatically");
```

### Manual Collection

```rzs
use gc;
use std;

// Disable automatic mode
gc.setAutoMode(false);

// Create many objects
var objects = [];
for (var i = 0; i < 1000; i = i + 1) {
    objects.push([i, i * 2, i * 3]);
}

std.println("Objects before GC:", gc.getObjectCount());

// Manually trigger collection
gc.collect();

std.println("Objects after GC:", gc.getObjectCount());

// Re-enable automatic mode
gc.setAutoMode(true);
```

### Monitoring GC

```rzs
use gc;
use std;

std.println("Initial objects:", gc.getObjectCount());
std.println("Auto mode:", gc.getAutoMode());

// Create objects
var arr = [];
for (var i = 0; i < 100; i = i + 1) {
    arr.push(i);
}

std.println("After creation:", gc.getObjectCount());

// Force collection
gc.collect();

std.println("After collection:", gc.getObjectCount());
```

## Best Practices

1. **Use automatic mode** - Let GC handle memory automatically in most cases
2. **Manual collection for large operations** - Use manual GC before/after large data processing
3. **Monitor object count** - Use `gc.getObjectCount()` to track memory usage
4. **Don't over-collect** - Excessive manual collection can hurt performance
5. **Let GC work** - Trust the automatic collector for normal operations

## How It Works

The garbage collector uses a **mark-and-sweep** algorithm:

1. **Mark phase**: Traverses all reachable objects from roots (globals, stack)
2. **Sweep phase**: Frees all unmarked objects

Objects are automatically registered when created and unregistered when collected.

## Performance Considerations

- Automatic GC runs when object count exceeds a threshold
- Manual GC gives you control over when collection happens
- GC pauses execution briefly during collection
- For real-time applications, consider manual GC at safe points

