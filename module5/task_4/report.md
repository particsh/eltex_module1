# task
```
Задание 4 по модулю 5: Написать модуль ядра для своей версии ядра, который будет обмениваться информацией 
с userspace через chardev. 
Результаты выложить на github или др. общедоступный git. Cсылку на git выслать в ЛС для проверки.
Пример кода: https://pastebin.com/EDFLWM3m
Предварительно прочитав главу 3 и 4 http://rus-linux.net/MyLDP/BOOKS/lkmpg.html
Еще документация https://linux-kernel-labs.github.io/refs/heads/master/labs/device_drivers.html
Пример где есть write https://appusajeev.wordpress.com/2011/06/18/writing-a-linux-character-device-driver/
```

## 1. Редактируем код

### Прототипы, дефайны, переменные + надо было добавить поле owner, иначе устройство корректно не удалялось

![alt text](./img/image.png)

### В новых версиях ядра поменялось создание класса, теперь только имя требуется

![alt text](./img/image-1.png)

### остальное почти без изменений

![alt text](./img/image-2.png)

### чтение и запись взяты с готового кода по ссылке

![alt text](./img/image-3.png)

## 2. Компилируем

![alt text](./img/image-4.png)

## 3. Запускаем и тестируем

![alt text](./img/image-5.png)

![alt text](./img/image-6.png)
