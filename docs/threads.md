# Multithreading

RezoScript provides native support for multithreading, allowing you to execute code concurrently.

## Table of Contents

- [Creating Threads](#creating-threads)
- [Joining Threads](#joining-threads)
- [Thread Sleep](#thread-sleep)
- [Mutexes](#mutexes)
- [Best Practices](#best-practices)

## Creating Threads

Use `thread.create()` to create a new thread:

```rzs
use std;

fnc worker(id) {
    std.println("Worker", id, "started");
    return id * 10;
}

var threadId = thread.create(worker, 1);
```

The first argument is the function to execute, followed by any arguments to pass to that function.

## Joining Threads

Use `thread.join()` to wait for a thread to complete and get its result:

```rzs
use std;

fnc worker(id) {
    std.println("Worker", id);
    return id * 10;
}

var t = thread.create(worker, 1);
var result = thread.join(t);
std.println("Result:", result);  // 10
```

**Important**: For best results, use threads sequentially (create → join → create next):

```rzs
// ✅ Recommended: Sequential threads
var t1 = thread.create(worker, 1);
var r1 = thread.join(t1);

var t2 = thread.create(worker, 2);
var r2 = thread.join(t2);
```

## Thread Sleep

Use `thread.sleep()` to pause the current thread:

```rzs
use std;

fnc worker(id) {
    std.println("Worker", id, "started");
    thread.sleep(1.0);  // Sleep for 1 second
    std.println("Worker", id, "finished");
}

var t = thread.create(worker, 1);
thread.join(t);
```

## Mutexes

Mutexes provide synchronization for shared resources.

### Creating Mutexes

```rzs
var mutex = mutex.create();
```

### Locking and Unlocking

```rzs
use std;

var sharedCounter = 0;
var mutex = mutex.create();

fnc incrementCounter(id, times) {
    for (var i = 0; i < times; i = i + 1) {
        mutex.lock(mutex);
        sharedCounter = sharedCounter + 1;
        std.println("Thread", id, "incremented to", sharedCounter);
        mutex.unlock(mutex);
        thread.sleep(0.01);
    }
}

var t1 = thread.create(incrementCounter, 1, 10);
var t2 = thread.create(incrementCounter, 2, 10);

thread.join(t1);
thread.join(t2);

std.println("Final counter:", sharedCounter);
```

### Destroying Mutexes

```rzs
mutex.destroy(mutex);
```

## Examples

### Basic Threading

```rzs
use std;

fnc worker(id, count) {
    std.println("Worker", id, "started");
    var sum = 0;
    for (var i = 0; i < count; i = i + 1) {
        sum = sum + i;
    }
    std.println("Worker", id, "finished, sum =", sum);
    return sum;
}

std.println("Creating threads...");
var t1 = thread.create(worker, 1, 100);
var t2 = thread.create(worker, 2, 200);

std.println("Waiting for threads...");
var r1 = thread.join(t1);
var r2 = thread.join(t2);

std.println("Results:", r1, r2);
```

### Sequential Threads (Recommended)

```rzs
use std;

fnc worker(id) {
    thread.sleep(0.1);
    return id * 10;
}

// Create and join sequentially
var t1 = thread.create(worker, 1);
var r1 = thread.join(t1);
std.println("Thread 1 result:", r1);

var t2 = thread.create(worker, 2);
var r2 = thread.join(t2);
std.println("Thread 2 result:", r2);
```

### Thread Synchronization with Mutex

```rzs
use std;

var sharedData = 0;
var mutex = mutex.create();

fnc updateData(id, value) {
    mutex.lock(mutex);
    sharedData = sharedData + value;
    std.println("Thread", id, "updated data to", sharedData);
    mutex.unlock(mutex);
}

var t1 = thread.create(updateData, 1, 10);
var t2 = thread.create(updateData, 2, 20);

thread.join(t1);
thread.join(t2);

std.println("Final shared data:", sharedData);
mutex.destroy(mutex);
```

## Best Practices

1. **Use sequential threads** - Create and join threads one at a time for best reliability
2. **Always join threads** - Don't leave threads running without joining
3. **Use mutexes for shared data** - Protect shared variables with mutexes
4. **Keep thread functions simple** - Complex logic in threads can cause issues
5. **Handle thread results** - Check return values from `thread.join()`

## Limitations

- Parallel threads (creating multiple threads before joining) may have limited support
- Thread execution is serialized internally for safety
- For maximum reliability, use sequential thread patterns

