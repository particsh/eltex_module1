#include "header.h"

// возвращает количество цифр в неотрицательном числе
int num_of_tens(int num) {
  int count = 0;

  if (num == 0) {
    return 1;
  }

  while (num > 0) {
    num /= 10;
    count++;
  }

  return count;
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
  // сообщаем о результатах
  printf("Max: %d\nMin: %d\n", *max, *min);
}

// генерация рандомной строки, внутри выделяется память, вызывающий код обязан
// вызвать free()
void generate_random_line(char **line) {
  // случайное количество чисел
  size_t count_of_nums = 1 + rand() % MAX_LEN_OF_NUMS;
  size_t one_num_len = num_of_tens(MAX_NUM) + 1;
  size_t len_line = count_of_nums * one_num_len;
  *line = malloc((len_line + 1) * sizeof(char));
  if (*line == NULL) {
    // выходим в случае невыделения памяти
    perror("malloc");
    exit(EXIT_FAILURE);
  }
  int used = 0;
  for (size_t i = 0; i < count_of_nums; i++) {
    int num = rand() % MAX_NUM; // сами случайные числа
    int written = snprintf(*line + used, len_line + 1 - used, "%d ", num);

    if (written < 0) {
      perror("snprintf");
      // не забываем очистить память в случае ошибки
      free(*line);
      exit(EXIT_FAILURE);
    }

    used += written;
  }
}

// цикл производителя
void producer_cycle(char *filename) {
  // задаем зерно для генерация случаных чисел
  srand(time(NULL));
  // ключ для семафора
  key_t key = ftok(filename, 'S');
  if (key == -1) {
    perror("ftok");
    exit(EXIT_FAILURE);
  }
  // создаем семафор
  int semid = semget(key, 1, IPC_CREAT | IPC_EXCL | 0666);
  if (semid >= 0) {
    // задаем значение о том что семафор свободен
    if (semctl(semid, 0, SETVAL, 1) == -1) {
      perror("semctl");
      exit(EXIT_FAILURE);
    }
  } else {
    // если семафор уже существует, получаем его id
    semid = semget(key, 1, 0666);
    if (semid == -1) {
      perror("semget");
      exit(EXIT_FAILURE);
    }
  }
  // блокировка и разблокировка соотвественно
  struct sembuf lock = {0, -1, SEM_UNDO};
  struct sembuf unlock = {0, 1, SEM_UNDO};
  while (1) {
    sleep(1); // ограничиваем частоту работы цикла, чтобы не грузить CPU
    // блокируем семафор - взаимодействуем с файлом
    if (semop(semid, &lock, 1) == -1) {
      perror("semop lock");
      exit(EXIT_FAILURE);
    }

    FILE *file = fopen(filename, "a");
    if (file == NULL) {
      perror("fopen");
      semop(semid, &unlock, 1);
      exit(EXIT_FAILURE);
    }

    char *line = NULL;

    generate_random_line(&line);

    fprintf(file, "%s\n", line);

    free(line);

    fclose(file);
    // разблокируем семафор
    if (semop(semid, &unlock, 1) == -1) {
      perror("semop unlock");
      exit(EXIT_FAILURE);
    }
  }
}

// цикл потребителя
void consumer_cycle(char *filename) {
  // ключ для семафора
  key_t key = ftok(filename, 'S');
  if (key == -1) {
    perror("ftok");
    exit(EXIT_FAILURE);
  }
  // создаем семафор, если его нет
  int semid = semget(key, 1, IPC_CREAT | IPC_EXCL | 0666);
  if (semid >= 0) {
    // задаем значение о том что семафор свободен
    if (semctl(semid, 0, SETVAL, 1) == -1) {
      perror("semctl");
      exit(EXIT_FAILURE);
    }
  } else {
    // или получаем уже существующий семафор
    semid = semget(key, 1, 0666);
    if (semid == -1) {
      perror("semget");
      exit(EXIT_FAILURE);
    }
  }
  // блокировка и разблокировка соотвественно
  struct sembuf lock = {0, -1, SEM_UNDO};
  struct sembuf unlock = {0, 1, SEM_UNDO};
  while (1) {
    sleep(1); // ограничиваем частоту работы цикла, чтобы не грузить CPU
    // блокируем семафор - взаимодействуем с файлом
    if (semop(semid, &lock, 1) == -1) {
      perror("semop lock");
      exit(EXIT_FAILURE);
    }

    FILE *file = fopen(filename, "r");
    if (file == NULL) {
      perror("fopen file");
      // разблокируем в случаи ошибки
      semop(semid, &unlock, 1);
      exit(EXIT_FAILURE);
    }

    char tmpname[MAX_LINE_SIZE];
    snprintf(tmpname, sizeof(tmpname), "%s.tmp", filename);
    // открываем доп файл дабы потом поменять местами их с основным
    FILE *file_tmp = fopen(tmpname, "w");
    if (file_tmp == NULL) {
      perror("fopen tmp");
      fclose(file);
      // разблокируем в случаи ошибки
      semop(semid, &unlock, 1);
      exit(EXIT_FAILURE);
    }

    char line[MAX_LINE_SIZE];
    char line_for_processing[MAX_LINE_SIZE];
    int found = 0; // переменная для определения обработана строка или нет
    while (fgets(line, sizeof(line), file) != NULL) {
      if (!found &&
          strchr(line, 'a') == NULL) { // а - пометка для уже обработнной строки
        if (line[0] == '\n' || line[0] == '\0') {
          fputs(line, file_tmp);
          continue;
        }
        found = 1;

        line[strcspn(line, "\n")] = '\0';

        strncpy(line_for_processing, line, sizeof(line_for_processing) - 1);
        line_for_processing[sizeof(line_for_processing) - 1] = '\0';

        fprintf(file_tmp, "%s a\n", line);
      } else {
        fputs(line, file_tmp);
      }
    }

    fclose(file);
    fclose(file_tmp);

    // меняем местами
    if (rename(tmpname, filename) == -1) {
      perror("rename");
      remove(tmpname);
      if (semop(semid, &unlock, 1) == -1) {
        perror("semop unlock");
        exit(EXIT_FAILURE);
      }
      exit(EXIT_FAILURE);
    }
    // разблокируем семафор
    if (semop(semid, &unlock, 1) == -1) {
      perror("semop unlock");
      exit(EXIT_FAILURE);
    }

    if (found) {
      int max;
      int min;
      processing_line(line_for_processing, &max, &min);
    }
  }
}