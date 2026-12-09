# HTTP-сервер для просмотра текстовых файлов

Учебный HTTP/1.1-сервер на C++ для macOS/Linux. Сервер принимает TCP-подключения на порту `8080` и отдаёт содержимое файлов с расширениями `.txt` и `.log`.

## Структура проекта

```text
http_server_response_mac/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── network_common.hpp
│   └── response.hpp
├── src/
│   ├── server.cpp
│   └── response.cpp
└── homework/
    ├── example.txt
    └── example.log
```

## Сборка на macOS

Нужны Xcode Command Line Tools и CMake.

Из корневой папки проекта выполните:

```bash
cmake -S . -B build
cmake --build build
```

## Запуск

```bash
./build/http_server
```

Остановить сервер: `Ctrl+C`.

Корневая папка сервера — папка, в которой находится исполняемый файл. Поэтому тестовые файлы должны находиться в `build/homework`. Скопируйте их перед запуском:

```bash
mkdir -p build/homework
cp homework/example.txt homework/example.log build/homework/
```

## Проверка в браузере

- `http://127.0.0.1:8080/` — стартовая страница сервера.
- `http://127.0.0.1:8080/homework/example.txt` — текстовый файл.
- `http://127.0.0.1:8080/homework/example.log` — лог-файл.
- `http://127.0.0.1:8080/homework/missing.txt` — проверка ответа `404 Not Found`.

Файлы с расширениями, отличными от `.txt` и `.log`, не выдаются. Запросы с попыткой перейти выше корневой папки блокируются.

## Назначение исходных файлов

- `src/server.cpp` — создание TCP-сокета, ожидание подключений, приём HTTP GET-запроса, проверка пути и чтение файла.
- `src/response.cpp` и `include/response.hpp` — класс `Response`, который формирует HTTP-статус, заголовки и тело ответа.
- `include/network_common.hpp` — определения и функции для работы с POSIX-сокетами macOS/Linux.
- `CMakeLists.txt` — настройки сборки проекта.
