# Networking

RezoScript provides networking capabilities through the `net` and `http` modules.

## Table of Contents

- [TCP Server](#tcp-server)
- [TCP Client](#tcp-client)
- [HTTP Client](#http-client)
- [Examples](#examples)

## TCP Server

### net.createServer(port)

Creates a TCP server listening on the specified port:

```rzs
use std;

var server = net.createServer(8080);
if (server) {
    std.println("Server started on port 8080");
}
```

### net.accept(server)

Accepts an incoming connection:

```rzs
var client = net.accept(server);
if (client) {
    std.println("Client connected");
}
```

### net.receive(client, size)

Receives data from a client:

```rzs
var data = net.receive(client, 1024);
if (data) {
    std.println("Received:", data);
}
```

### net.send(client, data)

Sends data to a client:

```rzs
net.send(client, "Hello, Client!");
```

### net.close(socket)

Closes a socket:

```rzs
net.close(client);
net.close(server);
```

## TCP Client

### net.connect(host, port)

Connects to a TCP server:

```rzs
use std;

var client = net.connect("localhost", 8080);
if (client) {
    std.println("Connected to server");
}
```

### Full Client Example

```rzs
use std;

var client = net.connect("localhost", 8080);
if (client) {
    net.send(client, "Hello, Server!");
    var response = net.receive(client, 1024);
    std.println("Server response:", response);
    net.close(client);
}
```

## HTTP Client

### http.get(url)

Performs an HTTP GET request:

```rzs
use std;

var response = http.get("https://api.example.com/data");
if (response) {
    std.println("Response:", response);
}
```

### http.post(url, data)

Performs an HTTP POST request:

```rzs
use std;

var data = "key=value";
var response = http.post("https://api.example.com/submit", data);
if (response) {
    std.println("Response:", response);
}
```

## Examples

### Simple TCP Echo Server

```rzs
use std;

var server = net.createServer(8080);
if (!server) {
    std.println("Failed to create server");
    return;
}

std.println("Echo server listening on port 8080");

while (true) {
    var client = net.accept(server);
    if (client) {
        var data = net.receive(client, 1024);
        if (data) {
            std.println("Received:", data);
            net.send(client, data);
        }
        net.close(client);
    }
    thread.sleep(0.1);
}
```

### TCP Client

```rzs
use std;

var client = net.connect("localhost", 8080);
if (client) {
    net.send(client, "Hello from client!");
    
    var response = net.receive(client, 1024);
    if (response) {
        std.println("Server echoed:", response);
    }
    
    net.close(client);
} else {
    std.println("Failed to connect");
}
```

### HTTP GET Request

```rzs
use std;

var response = http.get("https://httpbin.org/get");
if (response) {
    std.println("HTTP Response:");
    std.println(response);
} else {
    std.println("Request failed");
}
```

### HTTP POST Request

```rzs
use std;

var data = "name=RezoScript&version=1.0";
var response = http.post("https://httpbin.org/post", data);
if (response) {
    std.println("POST Response:");
    std.println(response);
}
```

## Error Handling

Always check if network operations succeed:

```rzs
use std;

var server = net.createServer(8080);
if (!server) {
    std.println("Server creation failed");
    return;
}

var client = net.accept(server);
if (!client) {
    std.println("Failed to accept connection");
    return;
}

var data = net.receive(client, 1024);
if (!data) {
    std.println("Failed to receive data");
    net.close(client);
    return;
}

// Process data...
```

## Best Practices

1. **Always check return values** - Network operations can fail
2. **Close sockets properly** - Use `net.close()` when done
3. **Handle timeouts** - Network operations may hang
4. **Use appropriate buffer sizes** - Don't request more data than needed
5. **Error handling** - Check for null returns from network functions

