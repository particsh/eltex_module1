#include "header.h"

// Разбор цифрового представления прав: 755, 644, 0 и т.п.
static int parse_octal_permissions(const char *input, mode_t *mode) {
  unsigned int value = 0;

  if (input[0] == '\0') {
    return 0;
  }

  for (size_t i = 0; input[i] != '\0'; i++) {
    if (input[i] < '0' || input[i] > '7') {
      return 0;
    }
    value = value * 8 + (unsigned int)(input[i] - '0');
  }

  if (value > MODE_MASK) {
    return 0;
  }

  *mode = (mode_t)value;
  return 1;
}

// Разбор буквенного представления: rwxr-xr-x или -rwxr-xr-x.
static int parse_letter_permissions(const char *input, mode_t *mode) {
  size_t len = strlen(input);
  size_t start = 0;
  const mode_t bits[9] = {0400, 0200, 0100, 0040, 0020,
                          0010, 0004, 0002, 0001};
  const char expected[9] = {'r', 'w', 'x', 'r', 'w', 'x', 'r', 'w', 'x'};

  if (len == 10) {
    start = 1;
  } else if (len != 9) {
    return 0;
  }

  *mode = 0;
  for (size_t i = 0; i < 9; i++) {
    char current = input[start + i];
    if (current == expected[i]) {
      *mode |= bits[i];
    } else if (current != '-') {
      return 0;
    }
  }

  return 1;
}

// Преобразует mode_t в строку вида rwxr-xr-x.
static void mode_to_letters(mode_t mode, char output[10]) {
  const mode_t bits[9] = {0400, 0200, 0100, 0040, 0020,
                          0010, 0004, 0002, 0001};
  const char letters[9] = {'r', 'w', 'x', 'r', 'w', 'x', 'r', 'w', 'x'};

  for (size_t i = 0; i < 9; i++) {
    output[i] = (mode & bits[i]) ? letters[i] : '-';
  }
  output[9] = '\0';
}

// Показывает 9 бит доступа с разделением на user/group/other.
static void mode_to_bits(mode_t mode, char output[12]) {
  const mode_t bits[9] = {0400, 0200, 0100, 0040, 0020,
                          0010, 0004, 0002, 0001};
  size_t out = 0;

  for (size_t i = 0; i < 9; i++) {
    output[out++] = (mode & bits[i]) ? '1' : '0';
    if (i == 2 || i == 5) {
      output[out++] = ' ';
    }
  }
  output[out] = '\0';
}

// Первый символ в выводе ls -l зависит от типа файла.
static char file_type_char(mode_t mode) {
  if (S_ISDIR(mode)) {
    return 'd';
  }
  if (S_ISLNK(mode)) {
    return 'l';
  }
  if (S_ISCHR(mode)) {
    return 'c';
  }
  if (S_ISBLK(mode)) {
    return 'b';
  }
  if (S_ISFIFO(mode)) {
    return 'p';
  }
#ifdef S_ISSOCK
  if (S_ISSOCK(mode)) {
    return 's';
  }
#endif
  return '-';
}

// Возвращает маску класса прав: user, group, other или all.
static mode_t who_mask_from_char(char who) {
  switch (who) {
  case 'u':
    return 0700;
  case 'g':
    return 0070;
  case 'o':
    return 0007;
  case 'a':
    return 0777;
  default:
    return 0;
  }
}

// Переводит r/w/x из chmod-подобной команды в биты mode_t.
static mode_t permission_bits_for_who(const char *perms, mode_t who_mask,
                                      int *ok) {
  mode_t bits = 0;

  for (size_t i = 0; perms[i] != '\0'; i++) {
    switch (perms[i]) {
    case 'r':
      bits |= 0444 & who_mask;
      break;
    case 'w':
      bits |= 0222 & who_mask;
      break;
    case 'x':
      bits |= 0111 & who_mask;
      break;
    default:
      *ok = 0;
      return 0;
    }
  }

  return bits;
}

// Применяет одну часть модификатора, например u+x или g=rw.
static int apply_modifier_clause(mode_t *mode, const char *clause) {
  size_t pos = 0;
  mode_t who_mask = 0;
  char op = '\0';
  int ok = 1;

  while (clause[pos] == 'u' || clause[pos] == 'g' || clause[pos] == 'o' ||
         clause[pos] == 'a') {
    who_mask |= who_mask_from_char(clause[pos]);
    pos++;
  }

  if (who_mask == 0) {
    who_mask = 0777;
  }

  op = clause[pos];
  if (op != '+' && op != '-' && op != '=') {
    return 0;
  }
  pos++;

  mode_t bits = permission_bits_for_who(clause + pos, who_mask, &ok);
  if (!ok) {
    return 0;
  }

  switch (op) {
  case '+':
    *mode |= bits;
    break;
  case '-':
    *mode &= (mode_t)~bits;
    break;
  case '=':
    *mode &= (mode_t)~who_mask;
    *mode |= bits;
    break;
  default:
    return 0;
  }

  *mode &= MODE_MASK;
  return 1;
}

// Меню хранит текущую маску, чтобы ее можно было изменять модификаторами.
void menu(void) {
  mode_t current_mode = 0;
  int has_mode = 0;
  int running = 1;

  while (running) {
    printf("\n*Права доступа*\n");
    printf("1. Ввести права доступа\n");
    printf("2. Получить права файла\n");
    printf("3. Изменить текущие права\n");
    printf("4. Выход\n");

    switch (safe_read_int("Выберите опцию: ")) {
    case 1: {
      char input[64];
      safe_read_string(input, sizeof(input),
                       "Введите права (например 755 или rwxr-xr-x): ");
      if (parse_permissions(input, &current_mode)) {
        has_mode = 1;
        print_permissions(current_mode);
      } else {
        printf("Не удалось распознать права доступа.\n");
      }
      break;
    }
    case 2: {
      char path[256];
      safe_read_string(path, sizeof(path), "Введите имя файла: ");
      if (load_file_permissions(path, &current_mode)) {
        has_mode = 1;
      }
      break;
    }
    case 3: {
      char input[128];
      if (!has_mode) {
        printf("Сначала введите права или выберите файл.\n");
        break;
      }
      safe_read_string(input, sizeof(input),
                       "Введите модификатор (например u+x,g-w,o=rx): ");
      if (parse_permissions(input, &current_mode) ||
          apply_modifier(&current_mode, input)) {
        print_permissions(current_mode);
      } else {
        printf("Не удалось применить модификатор.\n");
      }
      break;
    }
    case 4:
      running = 0;
      break;
    default:
      printf("Неверный выбор.\n");
      break;
    }
  }
}

// Определяет формат ввода автоматически: цифровой или буквенный.
int parse_permissions(const char *input, mode_t *mode) {
  return parse_octal_permissions(input, mode) ||
         parse_letter_permissions(input, mode);
}

// Применяет список модификаторов, разделенных запятыми.
int apply_modifier(mode_t *mode, const char *input) {
  size_t pos = 0;

  if (input[0] == '\0') {
    return 0;
  }

  while (input[pos] != '\0') {
    char clause[32];
    size_t len = 0;

    while (input[pos] != '\0' && input[pos] != ',') {
      if (len + 1 >= sizeof(clause)) {
        return 0;
      }
      clause[len++] = input[pos++];
    }
    clause[len] = '\0';

    if (len == 0 || !apply_modifier_clause(mode, clause)) {
      return 0;
    }

    if (input[pos] == ',') {
      pos++;
    }
  }

  return 1;
}

// Выводит все три представления одной и той же маски доступа.
void print_permissions(mode_t mode) {
  char letters[10];
  char bits[12];

  mode &= MODE_MASK;
  mode_to_letters(mode, letters);
  mode_to_bits(mode, bits);

  printf("Буквенное представление: %s\n", letters);
  printf("Цифровое представление: %03o\n", (unsigned int)mode);
  printf("Битовое представление: %s\n", bits);
}

// Получает права файла через stat(), но не изменяет сам файл.
int load_file_permissions(const char *path, mode_t *mode) {
  struct stat st;
  char letters[10];

  if (stat(path, &st) != 0) {
    perror("stat");
    return 0;
  }

  *mode = st.st_mode & MODE_MASK;
  print_permissions(*mode);
  mode_to_letters(*mode, letters);
  printf("Формат как в ls -l: %c%s\n", file_type_char(st.st_mode), letters);

  return 1;
}

// Защищенный ввод пункта меню.
int safe_read_int(const char *prompt) {
  int value;

  while (1) {
    printf("%s", prompt);
    if (scanf("%d", &value) == 1) {
      while (getchar() != '\n') {
      }
      return value;
    }

    printf("Ошибка ввода. Введите целое число.\n");
    while (getchar() != '\n') {
    }
  }
}

// Ввод строки для пути, маски или chmod-подобного модификатора.
void safe_read_string(char *buffer, int max_len, const char *prompt) {
  printf("%s", prompt);
  if (fgets(buffer, max_len, stdin) == NULL) {
    buffer[0] = '\0';
    return;
  }

  size_t len = strlen(buffer);
  if (len > 0 && buffer[len - 1] == '\n') {
    buffer[len - 1] = '\0';
  } else {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
  }
}
