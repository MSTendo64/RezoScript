# File Operations

RezoScript provides comprehensive file and directory operations through the `file` module.

## Table of Contents

- [File Existence](#file-existence)
- [Reading Files](#reading-files)
- [Writing Files](#writing-files)
- [Directory Operations](#directory-operations)
- [Path Operations](#path-operations)
- [Examples](#examples)

## File Existence

### file.exists(path)

Checks if a file or directory exists:

```rzs
use std;

if (file.exists("data.txt")) {
    std.println("File exists");
}
```

### file.isFile(path)

Checks if the path is a file:

```rzs
if (file.isFile("data.txt")) {
    std.println("Is a file");
}
```

### file.isDir(path)

Checks if the path is a directory:

```rzs
if (file.isDir("docs")) {
    std.println("Is a directory");
}
```

## Reading Files

### file.read(path)

Reads the entire contents of a file:

```rzs
use std;

var content = file.read("data.txt");
if (content) {
    std.println("File content:", content);
}
```

## Writing Files

### file.write(path, content)

Writes content to a file (overwrites if exists):

```rzs
file.write("output.txt", "Hello, World!");
```

### file.append(path, content)

Appends content to a file:

```rzs
file.append("log.txt", "New log entry\n");
```

## File Management

### file.remove(path)

Deletes a file:

```rzs
file.remove("old_file.txt");
```

### file.rename(oldPath, newPath)

Renames or moves a file:

```rzs
file.rename("old.txt", "new.txt");
```

## Directory Operations

### file.mkdir(path)

Creates a directory:

```rzs
file.mkdir("new_directory");
```

### file.rmdir(path)

Removes an empty directory:

```rzs
file.rmdir("empty_directory");
```

### file.listDir(path)

Lists files and directories in a path:

```rzs
use std;

var entries = file.listDir(".");
for (var i = 0; i < entries.length; i = i + 1) {
    std.println(entries[i]);
}
```

## Path Operations

### file.getCwd()

Returns the current working directory:

```rzs
use std;

var cwd = file.getCwd();
std.println("Current directory:", cwd);
```

### file.getDir(path)

Returns the directory part of a path:

```rzs
use std;

var dir = file.getDir("/home/user/file.txt");
std.println("Directory:", dir);  // "/home/user"
```

### file.getBaseName(path)

Returns the filename part of a path:

```rzs
use std;

var name = file.getBaseName("/home/user/file.txt");
std.println("Filename:", name);  // "file.txt"
```

## Examples

### Reading a File

```rzs
use std;

var content = file.read("data.txt");
if (content) {
    std.println("File contents:");
    std.println(content);
} else {
    std.println("Failed to read file");
}
```

### Writing a File

```rzs
use std;

var data = "Line 1\nLine 2\nLine 3";
file.write("output.txt", data);
std.println("File written");
```

### Appending to a File

```rzs
use std;

file.append("log.txt", "Entry 1\n");
file.append("log.txt", "Entry 2\n");
file.append("log.txt", "Entry 3\n");
```

### Listing Directory Contents

```rzs
use std;

var files = file.listDir(".");
std.println("Files in current directory:");
for (var i = 0; i < files.length; i = i + 1) {
    std.println("  -", files[i]);
}
```

### Creating Directory Structure

```rzs
use std;

if (!file.exists("data")) {
    file.mkdir("data");
    std.println("Created data directory");
}

if (!file.exists("data/logs")) {
    file.mkdir("data/logs");
    std.println("Created logs directory");
}
```

### File Copy (using read/write)

```rzs
use std;

fnc copyFile(source, dest) {
    var content = file.read(source);
    if (content) {
        file.write(dest, content);
        return true;
    }
    return false;
}

var success = copyFile("source.txt", "dest.txt");
if (success) {
    std.println("File copied successfully");
}
```

### Checking File Type

```rzs
use std;

var path = "data.txt";

if (file.exists(path)) {
    if (file.isFile(path)) {
        std.println("Is a file");
    } else if (file.isDir(path)) {
        std.println("Is a directory");
    }
} else {
    std.println("Does not exist");
}
```

### Working with Paths

```rzs
use std;

var fullPath = "/home/user/documents/file.txt";

var dir = file.getDir(fullPath);
var name = file.getBaseName(fullPath);
var cwd = file.getCwd();

std.println("Full path:", fullPath);
std.println("Directory:", dir);
std.println("Filename:", name);
std.println("Current dir:", cwd);
```

## Best Practices

1. **Check existence** - Always check if a file exists before operations
2. **Handle errors** - Check return values from file operations
3. **Use appropriate methods** - Use `write` for new files, `append` for logs
4. **Clean up** - Remove temporary files when done
5. **Path safety** - Validate paths before using them

## Error Handling

File operations return `null` on failure:

```rzs
use std;

var content = file.read("nonexistent.txt");
if (!content) {
    std.println("File read failed");
}

var success = file.write("/invalid/path/file.txt", "data");
if (!success) {
    std.println("File write failed");
}
```

