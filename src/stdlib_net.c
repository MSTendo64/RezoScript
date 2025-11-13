#include "../include/stdlib_net.h"
#include "../include/colors.h"
#include "../include/value.h"
#include "../include/platform.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !PLATFORM_WINDOWS
#include <sys/types.h>
#endif

// TCP Socket: create TCP server
// net.createServer(host, port) -> socket_fd
static Value *net_create_server(Environment *env, Value **args,
                                 int arg_count) {
  (void)env;

  if (arg_count < 2) {
    print_error("net.createServer requires 2 arguments: host, port");
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING) {
    print_error("net.createServer: host must be a string");
    return value_create_null();
  }

  if (args[1]->type != VALUE_NUMBER) {
    print_error("net.createServer: port must be a number");
    return value_create_null();
  }

  const char *host = args[0]->string;
  int port = (int)args[1]->number;

  // Create socket
  socket_t sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == INVALID_SOCKET_VALUE) {
    print_error("Failed to create socket");
    return value_create_null();
  }

  // Allow address reuse
  int opt = 1;
  if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt)) < 0) {
    print_error("Failed to set socket options");
    socket_close(sockfd);
    return value_create_null();
  }

  // Configure address
  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(port);

  if (strcmp(host, "0.0.0.0") == 0 || strcmp(host, "") == 0) {
    server_addr.sin_addr.s_addr = INADDR_ANY;
  } else {
    #if PLATFORM_WINDOWS
    server_addr.sin_addr.s_addr = inet_addr(host);
    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
      print_error("Invalid host address");
      socket_close(sockfd);
      return value_create_null();
    }
    #else
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
      print_error("Invalid host address");
      socket_close(sockfd);
      return value_create_null();
    }
    #endif
  }

  // Bind socket to address
  if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
    print_error("Failed to bind socket");
    socket_close(sockfd);
    return value_create_null();
  }

  // Start listening
  if (listen(sockfd, 5) < 0) {
    print_error("Failed to listen on socket");
    socket_close(sockfd);
    return value_create_null();
  }

  return value_create_number(sockfd);
}

// TCP Socket: accept connection
// net.accept(server_socket) -> client_socket
static Value *net_accept(Environment *env, Value **args,
                         int arg_count) {
  (void)env;

  if (arg_count < 1) {
    print_error("net.accept requires 1 argument: server_socket");
    return value_create_null();
  }

  if (args[0]->type != VALUE_NUMBER) {
    print_error("net.accept: server_socket must be a number");
    return value_create_null();
  }

  socket_t server_fd = (socket_t)(intptr_t)args[0]->number;

  struct sockaddr_in client_addr;
  #if PLATFORM_WINDOWS
  int client_len = sizeof(client_addr);
  #else
  socklen_t client_len = sizeof(client_addr);
  #endif

  socket_t client_fd =
      accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
  if (client_fd == INVALID_SOCKET_VALUE) {
    print_error("Failed to accept connection");
    return value_create_null();
  }

  return value_create_number(client_fd);
}

// TCP Socket: connect to server
// net.connect(host, port) -> socket_fd
static Value *net_connect(Environment *env, Value **args,
                          int arg_count) {
  (void)env;

  if (arg_count < 2) {
    print_error("net.connect requires 2 arguments: host, port");
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING) {
    print_error("net.connect: host must be a string");
    return value_create_null();
  }

  if (args[1]->type != VALUE_NUMBER) {
    print_error("net.connect: port must be a number");
    return value_create_null();
  }

  const char *host = args[0]->string;
  int port = (int)args[1]->number;

  // Create socket
  socket_t sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == INVALID_SOCKET_VALUE) {
    print_error("Failed to create socket");
    return value_create_null();
  }

  // Configure address
  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(port);

  #if PLATFORM_WINDOWS
  server_addr.sin_addr.s_addr = inet_addr(host);
  if (server_addr.sin_addr.s_addr == INADDR_NONE) {
    print_error("Invalid host address");
    socket_close(sockfd);
    return value_create_null();
  }
  #else
  if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
    print_error("Invalid host address");
    socket_close(sockfd);
    return value_create_null();
  }
  #endif

  // Connect
  if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    print_error("Failed to connect to server");
    socket_close(sockfd);
    return value_create_null();
  }

  return value_create_number(sockfd);
}

// TCP Socket: send data
// net.send(socket, data) -> bytes_sent
static Value *net_send(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count < 2) {
    print_error("net.send requires 2 arguments: socket, data");
    return value_create_null();
  }

  if (args[0]->type != VALUE_NUMBER) {
    print_error("net.send: socket must be a number");
    return value_create_null();
  }

  if (args[1]->type != VALUE_STRING) {
    print_error("net.send: data must be a string");
    return value_create_null();
  }

  socket_t sockfd = (socket_t)(intptr_t)args[0]->number;
  const char *data = args[1]->string;
  size_t data_len = strlen(data);

  #if PLATFORM_WINDOWS
  int bytes_sent = send(sockfd, data, (int)data_len, 0);
  #else
  ssize_t bytes_sent = (ssize_t)send(sockfd, data, data_len, 0);
  #endif
  if (bytes_sent < 0) {
    print_error("Failed to send data");
    return value_create_null();
  }

  return value_create_number(bytes_sent);
}

// TCP Socket: get data
// net.receive(socket, size) -> data
static Value *net_receive(Environment *env, Value **args,
                          int arg_count) {
  (void)env;

  if (arg_count < 2) {
    print_error("net.receive requires 2 arguments: socket, size");
    return value_create_null();
  }

  if (args[0]->type != VALUE_NUMBER) {
    print_error("net.receive: socket must be a number");
    return value_create_null();
  }

  if (args[1]->type != VALUE_NUMBER) {
    print_error("net.receive: size must be a number");
    return value_create_null();
  }

  socket_t sockfd = (socket_t)(intptr_t)args[0]->number;
  int size = (int)args[1]->number;

  if (size <= 0 || size > 65536) {
    print_error("net.receive: size must be between 1 and 65536");
    return value_create_null();
  }

  char *buffer = (char *)malloc(size + 1);
  if (!buffer) {
    print_error("Failed to allocate memory for receive buffer");
    return value_create_null();
  }

  #if PLATFORM_WINDOWS
  int bytes_received = recv(sockfd, buffer, size, 0);
  #else
  ssize_t bytes_received = recv(sockfd, buffer, size, 0);
  #endif
  if (bytes_received < 0) {
    print_error("Failed to receive data");
    free(buffer);
    return value_create_null();
  }

  buffer[bytes_received] = '\0';
  Value *result = value_create_string(buffer);
  free(buffer);
  return result;
}

// TCP Socket: close connection
// net.close(socket) -> void
static Value *net_close(Environment *env, Value **args,
                        int arg_count) {
  (void)env;

  if (arg_count < 1) {
    print_error("net.close requires 1 argument: socket");
    return value_create_null();
  }

  if (args[0]->type != VALUE_NUMBER) {
    print_error("net.close: socket must be a number");
    return value_create_null();
  }

  socket_t sockfd = (socket_t)(intptr_t)args[0]->number;
  socket_close(sockfd);

  return value_create_null();
}

// HTTP: execute GET request
// http.get(url) -> response
static Value *http_get(Environment *env, Value **args, int arg_count) {
  (void)env;

  if (arg_count < 1) {
    print_error("http.get requires 1 argument: url");
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING) {
    print_error("http.get: url must be a string");
    return value_create_null();
  }

  const char *url = args[0]->string;

  // Simple URL parsing: http://host:port/path
  char host[256] = {0};
  char path[1024] = "/";
  int port = 80;

  if (strncmp(url, "http://", 7) == 0) {
    url += 7;
  }

  const char *slash = strchr(url, '/');
  const char *colon = strchr(url, ':');

  if (colon && (!slash || colon < slash)) {
    // Has port
    size_t host_len = colon - url;
    if (host_len >= sizeof(host))
      host_len = sizeof(host) - 1;
    strncpy(host, url, host_len);
    host[host_len] = '\0';

    port = atoi(colon + 1);

    if (slash) {
      strncpy(path, slash, sizeof(path) - 1);
    }
  } else if (slash) {
    // No port, has path
    size_t host_len = slash - url;
    if (host_len >= sizeof(host))
      host_len = sizeof(host) - 1;
    strncpy(host, url, host_len);
    host[host_len] = '\0';

    strncpy(path, slash, sizeof(path) - 1);
  } else {
    // Only host
    strncpy(host, url, sizeof(host) - 1);
  }

  // Create socket
  socket_t sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == INVALID_SOCKET_VALUE) {
    print_error("Failed to create socket");
    return value_create_null();
  }

  // Resolve DNS
  struct hostent *server = gethostbyname(host);
  if (!server) {
    print_error("Failed to resolve hostname");
    socket_close(sockfd);
    return value_create_null();
  }

  // Configure address
  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  memcpy(&server_addr.sin_addr.s_addr, server->h_addr_list[0], server->h_length);
  server_addr.sin_port = htons(port);

  // Connect
  if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    print_error("Failed to connect to server");
    socket_close(sockfd);
    return value_create_null();
  }

  // Form HTTP request
  char request[2048];
  snprintf(request, sizeof(request),
           "GET %s HTTP/1.1\r\n"
           "Host: %s\r\n"
           "Connection: close\r\n"
           "\r\n",
           path, host);

  // Send request
  if (send(sockfd, request, strlen(request), 0) < 0) {
    print_error("Failed to send HTTP request");
    socket_close(sockfd);
    return value_create_null();
  }

  // Get response
  char *response = (char *)malloc(65536);
  if (!response) {
    print_error("Failed to allocate memory for response");
    socket_close(sockfd);
    return value_create_null();
  }

  size_t total_received = 0;
  #if PLATFORM_WINDOWS
  int bytes_received;
  #else
  ssize_t bytes_received;
  #endif
  while ((bytes_received =
              recv(sockfd, response + total_received, 65536 - total_received - 1, 0)) >
         0) {
    total_received += bytes_received;
    if (total_received >= 65535)
      break;
  }

  response[total_received] = '\0';
  socket_close(sockfd);

  Value *result = value_create_string(response);
  free(response);
  return result;
}

// HTTP: execute POST request
// http.post(url, data) -> response
static Value *http_post(Environment *env, Value **args,
                        int arg_count) {
  (void)env;

  if (arg_count < 2) {
    print_error("http.post requires 2 arguments: url, data");
    return value_create_null();
  }

  if (args[0]->type != VALUE_STRING) {
    print_error("http.post: url must be a string");
    return value_create_null();
  }

  if (args[1]->type != VALUE_STRING) {
    print_error("http.post: data must be a string");
    return value_create_null();
  }

  const char *url = args[0]->string;
  const char *data = args[1]->string;

  // Simple URL parsing
  char host[256] = {0};
  char path[1024] = "/";
  int port = 80;

  if (strncmp(url, "http://", 7) == 0) {
    url += 7;
  }

  const char *slash = strchr(url, '/');
  const char *colon = strchr(url, ':');

  if (colon && (!slash || colon < slash)) {
    size_t host_len = colon - url;
    if (host_len >= sizeof(host))
      host_len = sizeof(host) - 1;
    strncpy(host, url, host_len);
    host[host_len] = '\0';

    port = atoi(colon + 1);

    if (slash) {
      strncpy(path, slash, sizeof(path) - 1);
    }
  } else if (slash) {
    size_t host_len = slash - url;
    if (host_len >= sizeof(host))
      host_len = sizeof(host) - 1;
    strncpy(host, url, host_len);
    host[host_len] = '\0';

    strncpy(path, slash, sizeof(path) - 1);
  } else {
    strncpy(host, url, sizeof(host) - 1);
  }

  // Create socket
  socket_t sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == INVALID_SOCKET_VALUE) {
    print_error("Failed to create socket");
    return value_create_null();
  }

  // Resolve DNS
  struct hostent *server = gethostbyname(host);
  if (!server) {
    print_error("Failed to resolve hostname");
    socket_close(sockfd);
    return value_create_null();
  }

  // Configure address
  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  memcpy(&server_addr.sin_addr.s_addr, server->h_addr_list[0], server->h_length);
  server_addr.sin_port = htons(port);

  // Connect
  if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    print_error("Failed to connect to server");
    socket_close(sockfd);
    return value_create_null();
  }

  // Form HTTP request
  char request[4096];
  snprintf(request, sizeof(request),
           "POST %s HTTP/1.1\r\n"
           "Host: %s\r\n"
           "Content-Type: application/x-www-form-urlencoded\r\n"
           "Content-Length: %zu\r\n"
           "Connection: close\r\n"
           "\r\n"
           "%s",
           path, host, strlen(data), data);

  // Send request
  if (send(sockfd, request, strlen(request), 0) < 0) {
    print_error("Failed to send HTTP request");
    socket_close(sockfd);
    return value_create_null();
  }

  // Get response
  char *response = (char *)malloc(65536);
  if (!response) {
    print_error("Failed to allocate memory for response");
    socket_close(sockfd);
    return value_create_null();
  }

  size_t total_received = 0;
  #if PLATFORM_WINDOWS
  int bytes_received;
  #else
  ssize_t bytes_received;
  #endif
  while ((bytes_received =
              recv(sockfd, response + total_received, 65536 - total_received - 1, 0)) >
         0) {
    total_received += bytes_received;
    if (total_received >= 65535)
      break;
  }

  response[total_received] = '\0';
  socket_close(sockfd);

  Value *result = value_create_string(response);
  free(response);
  return result;
}

void stdlib_net_register(Interpreter *interpreter) {
  // TCP sockets
  environment_define(interpreter->globals, "net.createServer",
                     value_create_native_function(net_create_server));
  environment_define(interpreter->globals, "net.accept",
                     value_create_native_function(net_accept));
  environment_define(interpreter->globals, "net.connect",
                     value_create_native_function(net_connect));
  environment_define(interpreter->globals, "net.send",
                     value_create_native_function(net_send));
  environment_define(interpreter->globals, "net.receive",
                     value_create_native_function(net_receive));
  environment_define(interpreter->globals, "net.close",
                     value_create_native_function(net_close));

  // HTTP client
  environment_define(interpreter->globals, "http.get",
                     value_create_native_function(http_get));
  environment_define(interpreter->globals, "http.post",
                     value_create_native_function(http_post));
}

