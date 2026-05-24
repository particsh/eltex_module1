#include "header.h"

// флаг остановки
volatile sig_atomic_t stop = 0;

int create_semaphores(void) {
  // создаем набор семафором
  int semid = semget(IPC_PRIVATE, 2, IPC_CREAT | 0600);

  if (semid == -1) {
    perror("semget");
    exit(EXIT_FAILURE);
  }

  // заполняем начальные значения семафоров
  union semun arg;
  unsigned short values[2] = {0, 0};

  arg.array = values;

  if (semctl(semid, 0, SETALL, arg) == -1) {
    perror("semctl SETALL");
    exit(EXIT_FAILURE);
  }

  return semid;
}

// ожидание семафора
void sem_wait(int semid, int sem_num) {
  struct sembuf op;

  op.sem_num = sem_num;
  op.sem_op = -1;
  op.sem_flg = 0;

  while (semop(semid, &op, 1) == -1) {
    if (errno == EINTR) {
      continue;
    }

    perror("semop wait");
    exit(EXIT_FAILURE);
  }
}

// поднятие семафора
void sem_signal(int semid, int sem_num) {
  struct sembuf op;

  op.sem_num = sem_num;
  op.sem_op = 1;
  op.sem_flg = 0;

  if (semop(semid, &op, 1) == -1) {
    perror("semop signal");
    exit(EXIT_FAILURE);
  }
}

// удаление семафоров
void remove_semaphores(int semid) {
  if (semctl(semid, 0, IPC_RMID) == -1) {
    perror("semctl IPC_RMID");
  }
}

// обработка строки
void processing_line(const char *line, int *max, int *min) {

  // если есть нулевые указатели - выходим
  if (line == NULL || max == NULL || min == NULL) {
    return;
  }

  // копируем дабы не менять строку
  char *copy = malloc(strlen(line) + 1);
  // выходим в случае невыделения памяти
  if (copy == NULL) {
    perror("malloc");
    exit(EXIT_FAILURE);
  }

  // strtok_r изменяет строку, поэтому работаем с копией
  strcpy(copy, line);

  char *saveptr = NULL;
  // нарезаем строку по пробелам
  const char *token = strtok_r(copy, " ", &saveptr);
  if (token == NULL) {
    // не забываем освободить память
    free(copy);
    return;
  }

  // инициализируем первое число
  int num = atoi(token);
  *max = num;
  *min = num;

  // продолжаем там же резать строку
  token = strtok_r(NULL, " ", &saveptr);

  // пока не уткнемся в NULL
  while (token != NULL) {
    num = atoi(token);
    if (num > *max) {
      *max = num;
    }
    if (num < *min) {
      *min = num;
    }
    token = strtok_r(NULL, " ", &saveptr);
  }

  // освобождаем память
  free(copy);
}

// генерация случайной строки
int generate_random_line(char *line, size_t size) {
  size_t count_of_nums = 1 + rand() % MAX_LEN_OF_NUMS;
  int used = 0;
  for (size_t i = 0; i < count_of_nums; i++) {
    int num = rand() % MAX_NUM; // сами случайные числа
    int written = snprintf(line + used, size - used, "%d ", num);

    if (written < 0) {
      perror("snprintf");
      exit(EXIT_FAILURE);
    }

    if ((size_t)written >= size - used) {
      break;
    }

    used += written;
  }

  return used;
}

// функция обработки сигнала
void handle_signal(int sig) {
  if (sig == SIGINT) {
    stop = 1;
  }
}
void cycle() {
  // задаем зерно рандома от времени
  srand(time(NULL));

  // заполняем структуру для обработчика сигналов
  struct sigaction sa;
  sa.sa_handler = handle_signal;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  // устанавливаем обработчик сигналов на SIGINT
  if (sigaction(SIGINT, &sa, NULL) == -1) {
    perror("sigaction");
    exit(EXIT_FAILURE);
  }

  // создаем сегмент общей памяти
  int shmid = shmget(IPC_PRIVATE, sizeof(SharedData), IPC_CREAT | 0600);
  if (shmid == -1) {
    perror("shmget");
    exit(EXIT_FAILURE);
  }
  // подключаем созданный сегмент общей памяти к адресному пространству процесса
  SharedData *data = shmat(shmid, NULL, 0);
  if (data == (void *)-1) {
    perror("shmat");
    exit(EXIT_FAILURE);
  }

  data->stop_flag = 0;

  int semid = create_semaphores();
  if (semid < 0) {
    exit(EXIT_FAILURE);
  }

  // создание подпроцесса
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    exit(EXIT_FAILURE);
  } else if (pid == 0) {
    while (1) {
      sleep(1); // ограничиваем частоту работы цикла, чтобы не грузить CPU
      sem_wait(semid, DATA_READY); // ждем семафоры
      if (data->stop_flag) {
        break;
      }
      processing_line(data->line, &data->max, &data->min);
      sem_signal(semid, RESULT_READY); // отдаем семафоры
    }
    shmdt(data);
    exit(EXIT_SUCCESS);
  } else {
    int count = 0;
    while (!stop) {
      sleep(1); // ограничиваем частоту работы цикла, чтобы не грузить CPU
      generate_random_line(data->line, MAX_LINE_SIZE);
      sem_signal(semid, DATA_READY);
      sem_wait(semid, RESULT_READY);
      printf("Max: %d\nMin: %d\n", data->max, data->min);
      count++;
    }
    data->stop_flag = 1;
    sem_signal(semid, DATA_READY);

    waitpid(pid, NULL, 0);

    printf("Пройденых итераций: %d\n", count);

    shmdt(data); // отсоедиение общей памяти
    shmctl(shmid, IPC_RMID, NULL); // пометка на удаление
    remove_semaphores(semid);
  }
}