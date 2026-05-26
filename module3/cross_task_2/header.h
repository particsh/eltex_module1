#ifndef HEADER_H_
#define HEADER_H_

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/timerfd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_DRIVERS 128
#define MAX_LINE 256
#define MQ_NAME_LEN 64
#define RESPONSE_TEXT_LEN 128

// тип команды, которую CLI отправляет процессу driver
typedef enum driver_command_type {
  CMD_TASK = 1, // дать задачу на N секунд
  CMD_STATUS,  // запросить состояние driver
  CMD_STOP     // штатно завершить driver
} DriverCommandType;

// сообщение из CLI в очередь конкретного driver
typedef struct driver_command {
  DriverCommandType type; // какая команда отправляется
  pid_t sender_pid;       // pid отправителя, оставлен для отладки/расширения
  int request_id;         // номер запроса, чтобы отличать ответы
  int task_timer;         // длительность задачи для CMD_TASK
} DriverCommand;

// сообщение-ответ от driver в общую очередь ответов CLI
typedef struct driver_response {
  pid_t driver_pid;              // какой driver ответил
  int request_id;                // на какой запрос пришел ответ
  int ok;                        // 1 - команда выполнена, 0 - ошибка
  int busy;                      // 1 - driver занят
  int remaining;                 // сколько секунд осталось до Available
  char text[RESPONSE_TEXT_LEN];  // готовая строка статуса для печати
} DriverResponse;

// информация о driver, которую хранит основной CLI процесс
typedef struct driver_info {
  pid_t pid;                         // pid дочернего процесса
  mqd_t command_queue;               // очередь команд этого driver
  char command_queue_name[MQ_NAME_LEN]; // имя очереди для удаления при выходе
} DriverInfo;

// состояние всего приложения управления такси
typedef struct taxi_app {
  DriverInfo drivers[MAX_DRIVERS];   // все созданные из этого CLI drivers
  int drivers_count;                 // текущее количество drivers
  mqd_t response_queue;              // общая очередь ответов от всех drivers
  char response_queue_name[MQ_NAME_LEN]; // имя общей очереди ответов
  int next_request_id;               // счетчик запросов CLI
} TaxiApp;

extern volatile sig_atomic_t running;

// обработчики сигналов для штатного завершения процессов
void install_signal_handlers(void);
// основной CLI цикл
void run_cli(void);
// код дочернего процесса driver
void driver_process(const char *command_queue_name,
                    const char *response_queue_name);

// команды CLI
int create_driver(TaxiApp *app);
int send_task(TaxiApp *app, pid_t pid, int task_timer);
int get_status(TaxiApp *app, pid_t pid);
int get_drivers(TaxiApp *app);
// остановка drivers и удаление POSIX очередей
void cleanup_app(TaxiApp *app);

#endif
