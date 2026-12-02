# Лабораторная работа №5. Вариант 16. Сетевая сортировка массива

## Описание
Приложение реализует клиент-серверное взаимодействие по протоколу TCP. 
Клиент передает массив 32-битных целых чисел. Сервер проверяет размер, сортирует массив по возрастанию, подсчитывает количество повторяющихся значений и возвращает отсортированный массив клиенту.

## Требования к окружению
- ОС: Windows
- Компилятор: GCC (MinGW) или MSVC
- Библиотека: `ws2_32.lib` (Winsock2)
- Python 3.x (для построения графиков)

## Сборка
```bash
gcc src/server/main.c -o server.exe -lws2_32
gcc src/client/main.c -o client.exe -lws2_32
```
## Запуск
```bash
server.exe --host 127.0.0.1 --port 20016
client.exe --host 127.0.0.1 --port 20016 --size 1000 --id 16
```
## Протокол прикладного уровня
Формат TCP-фрейма: Payload содержит структуру Payload, описанную в src/common/protocol.h, включающую тип сообщения, request_id, размер массива, сам массив, счетчик дубликатов и текст ошибки.

```mermaid
sequenceDiagram
    participant Client
    participant Server

    Client->>Server: TCP SYN
    Server-->>Client: TCP SYN-ACK
    Client->>Server: TCP ACK (Соединение установлено)

    Client->>Server: [Length: 4B][REQ: request_id, array_size, array]
    Note over Server: Проверка размера
    Note over Server: Сортировка (qsort) и замер времени
    Note over Server: Подсчет дубликатов
    Server-->>Client: [Length: 4B][RESP: sorted_array, dup_count, server_time]

    Note over Client: Локальная сортировка и сверка (memcmp)
    Note over Client: Запись метрик в CSV

    Client->>Server: TCP FIN
    Server-->>Client: TCP FIN-ACK
```
