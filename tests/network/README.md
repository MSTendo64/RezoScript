# Тесты сетевых функций RezoScript

## Библиотека `net` - TCP сокеты

### Функции:
- `net.createServer(host, port)` - создать TCP сервер
- `net.accept(server_socket)` - принять входящее соединение
- `net.connect(host, port)` - подключиться к серверу
- `net.send(socket, data)` - отправить данные
- `net.receive(socket, size)` - получить данные
- `net.close(socket)` - закрыть соединение

### Примеры:

#### TCP Сервер:
```rezoscript
var server = net.createServer("127.0.0.1", 8080);
var client = net.accept(server);
var data = net.receive(client, 1024);
net.send(client, "Echo: " + data);
net.close(client);
net.close(server);
```

#### TCP Клиент:
```rezoscript
var socket = net.connect("example.com", 80);
net.send(socket, "GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");
var response = net.receive(socket, 4096);
std.println(response);
net.close(socket);
```

## Библиотека `http` - HTTP клиент

### Функции:
- `http.get(url)` - выполнить GET запрос
- `http.post(url, data)` - выполнить POST запрос

### Примеры:

#### GET запрос:
```rezoscript
var response = http.get("http://example.com");
std.println(response);
```

#### POST запрос:
```rezoscript
var data = "key1=value1&key2=value2";
var response = http.post("http://example.com/api", data);
std.println(response);
```

## Запуск тестов

```bash
# TCP эхо-сервер
./rezo tests/network/test_tcp_echo.rzs

# TCP клиент
./rezo tests/network/test_tcp_client.rzs

# HTTP клиент
./rezo tests/network/test_http_client.rzs

# Полный тест
./rezo tests/network/test_tcp_full.rzs
```

## Примечания

- Для полноценных тестов клиент-сервер рекомендуется использовать многопоточность (`thread.spawn`)
- HTTP клиент поддерживает только HTTP (не HTTPS)
- DNS разрешение выполняется автоматически для HTTP запросов
- Все сокеты работают в блокирующем режиме

