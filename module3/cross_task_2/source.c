#include "header.h"

// общий флаг работы для CLI и drivers
// меняется обработчиком сигнала
volatile sig_atomic_t running = 1;

// обработчик сигналов
// в нем нельзя делать сложную работу, поэтому только меняем флаг
static void signal_handler(int signo) {
  (void)signo;
  running = 0;
}

// имя общей очереди ответов содержит pid CLI, чтобы не конфликтовать с другими
// запусками
static void make_response_queue_name(char *buffer, size_t size) {
  snprintf(buffer, size, "/taxi_resp_%ld", (long)getpid());
}

// имя очереди команд уникально для каждого driver внутри текущего CLI
static void make_command_queue_name(char *buffer, size_t size, int index) {
  snprintf(buffer, size, "/taxi_cmd_%ld_%d", (long)getpid(), index);
}

// поиск driver по pid в массиве, который хранит CLI
static DriverInfo *find_driver(TaxiApp *app, pid_t pid) {
  for (int i = 0; i < app->drivers_count; i++) {
    if (app->drivers[i].pid == pid) {
      return &app->drivers[i];
    }
  }

  return NULL;
}

// безопасный перевод строки в положительное целое число
static int parse_positive_int(const char *text, int *value) {
  char *end = NULL;
  long parsed = strtol(text, &end, 10);

  // проверяем, что вся строка является числом и оно положительное
  if (end == text || *end != '\0' || parsed <= 0 || parsed > 2147483647L) {
    return 0;
  }

  *value = (int)parsed;
  return 1;
}

// отправка команды в очередь конкретного driver
static int send_command(DriverInfo *driver, const DriverCommand *command) {
  if (mq_send(driver->command_queue, (const char *)command, sizeof(*command),
              0) != 0) {
    perror("mq_send");
    return 0;
  }

  return 1;
}

// единый вывод ответа driver
static void print_response(const DriverResponse *response) {
  if (response->ok) {
    printf("driver %ld: %s\n", (long)response->driver_pid, response->text);
  } else {
    printf("driver %ld: error %s\n", (long)response->driver_pid,
           response->text);
  }
}

// чтение одного ответа из общей очереди ответов
// очередь открыта как non-blocking, поэтому EAGAIN означает "сообщений нет"
static int receive_response(TaxiApp *app, DriverResponse *response) {
  ssize_t bytes = mq_receive(app->response_queue, (char *)response,
                             sizeof(*response), NULL);

  (void)bytes;
  if (bytes < 0) {
    if (errno != EAGAIN) {
      perror("mq_receive");
    }
    return 0;
  }

  return 1;
}

// ожидание ответа на конкретный запрос
// select используется как мультиплексирование для дескриптора очереди сообщений
static int wait_response(TaxiApp *app, pid_t pid, int request_id) {
  int response_fd =
      (int)app->response_queue; // mqd_t в Linux можно ждать в select

  while (running) {
    fd_set read_fds;        // набор дескрипторов для select
    struct timeval timeout; // ограничение ожидания ответа
    int ready;

    // кладем очередь ответов в набор на чтение
    FD_ZERO(&read_fds);
    FD_SET(response_fd, &read_fds);
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;

    // ждем, пока driver пришлет ответ, либо пока пройдет timeout
    ready = select(response_fd + 1, &read_fds, NULL, NULL, &timeout);
    if (ready < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("select");
      return 0;
    }

    // если за 5 секунд ответа нет, считаем это ошибкой обмена
    if (ready == 0) {
      printf("driver %ld: нет ответа\n", (long)pid);
      return 0;
    }

    // очередь стала доступна на чтение
    if (FD_ISSET(response_fd, &read_fds)) {
      DriverResponse response;

      // вычитываем все накопившиеся ответы
      while (receive_response(app, &response)) {
        // нужен именно ответ от нужного driver и на нужный request_id
        if (response.driver_pid == pid && response.request_id == request_id) {
          print_response(&response);
          return 1;
        }
        // чужой ответ тоже печатаем, чтобы он не потерялся
        print_response(&response);
      }
    }
  }

  return 0;
}

// сколько секунд осталось до срабатывания timerfd
static int remaining_seconds(int timer_fd) {
  struct itimerspec timer_value;
  int remaining;

  // timerfd_gettime возвращает текущее состояние таймера
  if (timerfd_gettime(timer_fd, &timer_value) != 0) {
    return 0;
  }

  remaining = (int)timer_value.it_value.tv_sec;
  // округляем вверх, чтобы Busy 1 не показывалось как Busy 0
  if (timer_value.it_value.tv_nsec > 0) {
    remaining++;
  }

  return remaining;
}

// заполняет структуру ответа строкой Available или Busy N
static void fill_status_response(DriverResponse *response, int busy,
                                 int remaining) {
  response->ok = 1;
  response->busy = busy;
  response->remaining = remaining;

  if (busy) {
    snprintf(response->text, sizeof(response->text), "Busy %d", remaining);
  } else {
    snprintf(response->text, sizeof(response->text), "Available");
  }
}

// отправка ответа driver обратно в CLI
static void send_response(mqd_t response_queue,
                          const DriverResponse *response) {
  if (mq_send(response_queue, (const char *)response, sizeof(*response), 0) !=
      0) {
    perror("mq_send response");
  }
}

// запуск таймера занятости driver на seconds секунд
static void arm_timer(int timer_fd, int seconds) {
  struct itimerspec timer_value;

  // зануляем структуру: периодический таймер не нужен, только одно срабатывание
  memset(&timer_value, 0, sizeof(timer_value));
  timer_value.it_value.tv_sec = seconds;
  timerfd_settime(timer_fd, 0, &timer_value, NULL);
}

// вычитывает ответы, которые могли прийти асинхронно
static void drain_async_responses(TaxiApp *app) {
  DriverResponse response;

  while (receive_response(app, &response)) {
    print_response(&response);
  }
}

// подсказка по командам CLI
static void print_help(void) {
  printf("Команды:\n");
  printf("  create_driver\n");
  printf("  send_task <pid> <task_timer>\n");
  printf("  get_status <pid>\n");
  printf("  get_drivers\n");
  printf("  exit\n");
}

// парсинг строки, введенной пользователем в CLI
static void process_cli_command(TaxiApp *app, char *line) {
  const char *command = strtok(line, " \t\n");

  // пустая строка - ничего не делаем
  if (command == NULL) {
    return;
  }

  if (strcmp(command, "create_driver") == 0) {
    // создание нового driver процесса
    create_driver(app);
  } else if (strcmp(command, "send_task") == 0) {
    const char *pid_text = strtok(NULL, " \t\n");
    const char *timer_text = strtok(NULL, " \t\n");
    int timer_value;
    int pid_value;

    // проверяем наличие и корректность pid и времени задачи
    if (pid_text == NULL || timer_text == NULL ||
        !parse_positive_int(pid_text, &pid_value) ||
        !parse_positive_int(timer_text, &timer_value)) {
      printf("Использование: send_task <pid> <task_timer>\n");
      return;
    }
    send_task(app, (pid_t)pid_value, timer_value);
  } else if (strcmp(command, "get_status") == 0) {
    const char *pid_text = strtok(NULL, " \t\n");
    int pid_value;

    // get_status принимает только pid
    if (pid_text == NULL || !parse_positive_int(pid_text, &pid_value)) {
      printf("Использование: get_status <pid>\n");
      return;
    }
    get_status(app, (pid_t)pid_value);
  } else if (strcmp(command, "get_drivers") == 0) {
    // вывод статусов всех drivers, созданных этим CLI
    get_drivers(app);
  } else if (strcmp(command, "help") == 0) {
    print_help();
  } else if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) {
    // выход из основного цикла CLI
    running = 0;
  } else {
    printf("Неизвестная команда: %s\n", command);
    print_help();
  }
}

void install_signal_handlers(void) {
  struct sigaction action;

  // обнуляем структуру и задаем свой обработчик
  memset(&action, 0, sizeof(action));
  action.sa_handler = signal_handler;
  sigemptyset(&action.sa_mask);

  // Ctrl+C и обычное завершение переводят приложение к cleanup
  sigaction(SIGINT, &action, NULL);
  sigaction(SIGTERM, &action, NULL);
}

// основной цикл опорного пункта такси
void run_cli(void) {
  TaxiApp app;                  // состояние CLI
  struct mq_attr response_attr; // атрибуты POSIX очереди ответов

  // инициализируем состояние приложения
  memset(&app, 0, sizeof(app));
  app.next_request_id = 1;
  make_response_queue_name(app.response_queue_name,
                           sizeof(app.response_queue_name));

  // очередь ответов хранит структуры DriverResponse
  memset(&response_attr, 0, sizeof(response_attr));
  response_attr.mq_maxmsg = 10;
  response_attr.mq_msgsize = sizeof(DriverResponse);

  // удаляем старую очередь с таким именем, если прошлый запуск завершился плохо
  mq_unlink(app.response_queue_name);
  // O_NONBLOCK нужен, чтобы mq_receive не зависал без select
  app.response_queue =
      mq_open(app.response_queue_name, O_CREAT | O_RDONLY | O_NONBLOCK, 0600,
              &response_attr);
  if (app.response_queue == (mqd_t)-1) {
    perror("mq_open response");
    return;
  }

  install_signal_handlers();
  print_help();

  while (running) {
    fd_set read_fds; // набор дескрипторов для select
    int response_fd = (int)app.response_queue;
    int max_fd = response_fd > STDIN_FILENO ? response_fd : STDIN_FILENO;
    int ready;

    printf("taxi> ");
    fflush(stdout);

    // одновременно ждем ввод пользователя и сообщения от drivers
    FD_ZERO(&read_fds);
    FD_SET(STDIN_FILENO, &read_fds);
    FD_SET(response_fd, &read_fds);

    // select блокирует процесс до появления события
    ready = select(max_fd + 1, &read_fds, NULL, NULL, NULL);
    if (ready < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("select");
      break;
    }

    // если пришли ответы от drivers, вычитываем их
    if (FD_ISSET(response_fd, &read_fds)) {
      drain_async_responses(&app);
    }

    // если пользователь ввел команду, обрабатываем ее
    if (FD_ISSET(STDIN_FILENO, &read_fds)) {
      char line[MAX_LINE];

      if (fgets(line, sizeof(line), stdin) == NULL) {
        break;
      }
      process_cli_command(&app, line);
    }
  }

  // при выходе отправляем drivers команду STOP и удаляем очереди
  cleanup_app(&app);
}

// команда create_driver
int create_driver(TaxiApp *app) {
  struct mq_attr command_attr; // атрибуты очереди команд
  char command_queue_name[MQ_NAME_LEN]; // имя очереди команд нового driver
  mqd_t command_queue; // дескриптор очереди команд в родительском процессе
  pid_t pid;           // pid после fork

  // проверка лимита массива drivers
  if (app->drivers_count >= MAX_DRIVERS) {
    printf("Достигнут лимит drivers.\n");
    return 0;
  }

  make_command_queue_name(command_queue_name, sizeof(command_queue_name),
                          app->drivers_count + 1);

  // очередь команд хранит структуры DriverCommand
  memset(&command_attr, 0, sizeof(command_attr));
  command_attr.mq_maxmsg = 10;
  command_attr.mq_msgsize = sizeof(DriverCommand);

  // удаляем старую очередь с таким именем и создаем новую
  mq_unlink(command_queue_name);
  command_queue = mq_open(command_queue_name, O_CREAT | O_RDWR | O_NONBLOCK,
                          0600, &command_attr);
  if (command_queue == (mqd_t)-1) {
    perror("mq_open command");
    return 0;
  }

  // fork создает отдельный процесс driver
  pid = fork();
  if (pid < 0) {
    perror("fork");
    mq_close(command_queue);
    mq_unlink(command_queue_name);
    return 0;
  }

  if (pid == 0) {
    // дочерний процесс закрывает унаследованные дескрипторы
    // и заново открывает очереди внутри driver_process
    mq_close(command_queue);
    mq_close(app->response_queue);
    driver_process(command_queue_name, app->response_queue_name);
    exit(EXIT_SUCCESS);
  }

  // родитель сохраняет pid и очередь команд driver
  app->drivers[app->drivers_count].pid = pid;
  app->drivers[app->drivers_count].command_queue = command_queue;
  snprintf(app->drivers[app->drivers_count].command_queue_name,
           sizeof(app->drivers[app->drivers_count].command_queue_name), "%s",
           command_queue_name);
  app->drivers_count++;

  printf("Создан driver pid=%ld\n", (long)pid);
  return 1;
}

// команда send_task <pid> <task_timer>
int send_task(TaxiApp *app, pid_t pid, int task_timer) {
  DriverInfo *driver = find_driver(app, pid);
  DriverCommand command;
  int request_id = app->next_request_id++;

  // нельзя отправить задачу неизвестному driver
  if (driver == NULL) {
    printf("driver %ld не найден.\n", (long)pid);
    return 0;
  }

  // формируем сообщение-команду
  memset(&command, 0, sizeof(command));
  command.type = CMD_TASK;
  command.sender_pid = getpid();
  command.request_id = request_id;
  command.task_timer = task_timer;

  if (!send_command(driver, &command)) {
    return 0;
  }

  // ждем ответ: Available/Busy или ошибку Busy N
  return wait_response(app, pid, request_id);
}

// команда get_status <pid>
int get_status(TaxiApp *app, pid_t pid) {
  DriverInfo *driver = find_driver(app, pid);
  DriverCommand command;
  int request_id = app->next_request_id++;

  // проверка, что pid относится к driver из текущего CLI
  if (driver == NULL) {
    printf("driver %ld не найден.\n", (long)pid);
    return 0;
  }

  // формируем запрос статуса
  memset(&command, 0, sizeof(command));
  command.type = CMD_STATUS;
  command.sender_pid = getpid();
  command.request_id = request_id;

  if (!send_command(driver, &command)) {
    return 0;
  }

  // ожидаем ответ именно на этот запрос
  return wait_response(app, pid, request_id);
}

// команда get_drivers
int get_drivers(TaxiApp *app) {
  if (app->drivers_count == 0) {
    printf("drivers не созданы.\n");
    return 1;
  }

  // по очереди запрашиваем статус каждого driver
  for (int i = 0; i < app->drivers_count; i++) {
    get_status(app, app->drivers[i].pid);
  }

  return 1;
}

// очистка ресурсов CLI
void cleanup_app(TaxiApp *app) {
  DriverCommand stop_command;

  // одна команда STOP подойдет для всех drivers
  memset(&stop_command, 0, sizeof(stop_command));
  stop_command.type = CMD_STOP;
  stop_command.sender_pid = getpid();

  // сначала просим все дочерние процессы завершиться
  for (int i = 0; i < app->drivers_count; i++) {
    mq_send(app->drivers[i].command_queue, (const char *)&stop_command,
            sizeof(stop_command), 0);
  }

  // затем ждем завершения каждого driver и чистим его очередь команд
  for (int i = 0; i < app->drivers_count; i++) {
    int status;

    while (waitpid(app->drivers[i].pid, &status, 0) < 0 && errno == EINTR) {
    }
    mq_close(app->drivers[i].command_queue);
    mq_unlink(app->drivers[i].command_queue_name);
  }

  // закрываем и удаляем общую очередь ответов
  mq_close(app->response_queue);
  mq_unlink(app->response_queue_name);
}

// код дочернего процесса driver
void driver_process(const char *command_queue_name,
                    const char *response_queue_name) {
  // очередь команд открывается на чтение
  mqd_t command_queue = mq_open(command_queue_name, O_RDONLY | O_NONBLOCK);
  // очередь ответов открывается на запись
  mqd_t response_queue = mq_open(response_queue_name, O_WRONLY | O_NONBLOCK);
  // timerfd нужен, чтобы не ждать task_timer в while/sleep
  int timer_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK);
  int busy = 0;           // 0 - Available, 1 - Busy
  int driver_running = 1; // локальный флаг работы driver

  // если не удалось открыть очереди или таймер, driver не может работать
  if (command_queue == (mqd_t)-1 || response_queue == (mqd_t)-1 ||
      timer_fd < 0) {
    perror("driver init");
    exit(EXIT_FAILURE);
  }

  install_signal_handlers();

  while (driver_running && running) {
    fd_set read_fds; // набор дескрипторов для select
    int command_fd = (int)command_queue;
    int max_fd = command_fd > timer_fd ? command_fd : timer_fd;
    int ready;

    // driver одновременно ждет команды и срабатывание таймера
    FD_ZERO(&read_fds);
    FD_SET(command_fd, &read_fds);
    FD_SET(timer_fd, &read_fds);

    // select освобождает от пустого ожидания в цикле
    ready = select(max_fd + 1, &read_fds, NULL, NULL, NULL);
    if (ready < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("driver select");
      break;
    }

    // таймер сработал: задача завершена, driver становится Available
    if (FD_ISSET(timer_fd, &read_fds)) {
      uint64_t expirations;

      // чтение обязательно, иначе timerfd останется "готовым" для select
      if (read(timer_fd, &expirations, sizeof(expirations)) > 0) {
        busy = 0;
      }
    }

    // пришла команда из CLI
    if (FD_ISSET(command_fd, &read_fds)) {
      DriverCommand command;

      // очередь non-blocking, поэтому вычитываем все доступные команды
      while (mq_receive(command_queue, (char *)&command, sizeof(command),
                        NULL) >= 0) {
        DriverResponse response;
        int remaining = busy ? remaining_seconds(timer_fd) : 0;

        // базовые поля ответа одинаковые для всех команд
        memset(&response, 0, sizeof(response));
        response.driver_pid = getpid();
        response.request_id = command.request_id;

        // служебная команда завершения от CLI
        if (command.type == CMD_STOP) {
          driver_running = 0;
          break;
        }

        // запрос статуса: просто возвращаем Available или Busy N
        if (command.type == CMD_STATUS) {
          fill_status_response(&response, busy, remaining);
          send_response(response_queue, &response);
        } else if (command.type == CMD_TASK) {
          // если driver занят, новую задачу принимать нельзя
          if (busy) {
            response.ok = 0;
            response.busy = 1;
            response.remaining = remaining;
            snprintf(response.text, sizeof(response.text), "Busy %d",
                     remaining);
          } else {
            // если driver свободен, запускаем таймер и меняем состояние
            busy = 1;
            arm_timer(timer_fd, command.task_timer);
            fill_status_response(&response, busy, command.task_timer);
          }
          send_response(response_queue, &response);
        }
      }

      // EAGAIN - это нормальная ситуация: очередь просто закончилась
      if (driver_running && errno != EAGAIN) {
        perror("driver mq_receive");
      }
    }
  }

  // закрываем ресурсы driver перед завершением процесса
  close(timer_fd);
  mq_close(command_queue);
  mq_close(response_queue);
}
