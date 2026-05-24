# task
```
    Задание 12 (UDP сокеты)
    Реализовать чат для двух клиентов с использованием UDP-сокетов.
    Предусмотреть «асинхронное» взаимодействие (отправку сообщений в
    любом порядке).
```

# Makefile

- `make build` - сборка
- `make clean` - очистка
- `make style_check` - проверка стиля
- `make leaks_check` - проверка на утечки памяти
- `make cpp_check` - статический анализатор кода
- `make rebuild` - очистка + сборка

# Usage

- `./bin/producer *local_ip* *local_port* *peer_ip* *peer_port*`
- local_ip - ip клиента
- local_port - port клиента
- local_ip - ip собеседника
- local_port - port собеседника