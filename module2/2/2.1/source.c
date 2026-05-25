#include "header.h"

// Контакт считается занятым только если заполнены обязательные поля.
static int is_used(const Person *person) {
  return person->FirstName[0] != '\0' && person->LastName[0] != '\0';
}

// Повторяет ввод, пока пользователь не заполнит обязательную строку.
static void read_required_string(char *buffer, int max_len, const char *prompt) {
  do {
    safe_read_string(buffer, max_len, prompt);
    if (buffer[0] == '\0') {
      printf("Поле обязательно для заполнения.\n");
    }
  } while (buffer[0] == '\0');
}

// Универсальный ввод списочных полей: телефоны, почты, соцсети, мессенджеры.
static void read_string_list(char *items, int count, int item_len,
                             const char *title) {
  printf("%s, пустая строка - закончить\n", title);
  for (int i = 0; i < count; i++) {
    char prompt[64];
    snprintf(prompt, sizeof(prompt), "%d: ", i + 1);
    safe_read_string(items + i * item_len, item_len, prompt);
    if (items[i * item_len] == '\0') {
      break;
    }
  }
}

// Очищает списочное поле перед повторным вводом при редактировании.
static void clear_list(char *items, int count, int item_len) {
  for (int i = 0; i < count; i++) {
    items[i * item_len] = '\0';
  }
}

// Печатает список значений или сообщает, что поле не заполнено.
static void print_string_list(const char *title, char *items, int count,
                              int item_len) {
  int printed = 0;
  for (int i = 0; i < count && items[i * item_len] != '\0'; i++) {
    if (!printed) {
      printf("%s:\n", title);
      printed = 1;
    }
    printf("  %d. %s\n", i + 1, items + i * item_len);
  }
  if (!printed) {
    printf("%s: не указано\n", title);
  }
}

// Краткий формат нужен для меню выбора контакта.
static void print_contact_short(const Person *person, int index) {
  printf("%d. %s %s", index + 1, person->LastName, person->FirstName);
  if (person->Patronymic[0] != '\0') {
    printf(" %s", person->Patronymic);
  }
  printf("\n");
}

// Общая функция выбора контакта по номеру для просмотра, правки и удаления.
static int choose_contact(Person *target, int size, const char *prompt) {
  int actual_size = check_actual_size(target, size);
  if (actual_size == 0) {
    printf("Список контактов пуст.\n");
    return -1;
  }

  for (int i = 0; i < actual_size; i++) {
    print_contact_short(&target[i], i);
  }

  int choice = safe_read_int(prompt);
  if (choice < 1 || choice > actual_size) {
    printf("Неверный номер контакта.\n");
    return -1;
  }

  return choice - 1;
}

// Основное меню телефонной книги на статическом массиве.
void menu(Person *target, int size) {
  int flag = 1;

  while (flag) {
    printf("\n*Книга контактов*\n");
    printf("1. Добавить контакт\n");
    printf("2. Редактировать контакт\n");
    printf("3. Удалить контакт\n");
    printf("4. Посмотреть контакт\n");
    printf("5. Выход\n");

    switch (safe_read_int("Выберите опцию: ")) {
    case 1:
      add_person(target, size);
      break;
    case 2:
      edit_person(target, size);
      break;
    case 3:
      del_person(target, size);
      break;
    case 4:
      check_person(target, size);
      break;
    case 5:
      flag = 0;
      break;
    default:
      printf("Неверный выбор.\n");
      break;
    }
  }
}

// Удаление сдвигает хвост массива влево, чтобы внутри списка не было дыр.
int del_person(Person *target, int size) {
  if (target == NULL) {
    printf("Ошибка: указатель ведет на NULL.\n");
    return 1;
  }

  int idx = choose_contact(target, size, "Выберите контакт для удаления: ");
  if (idx < 0) {
    return 1;
  }

  for (int i = idx; i < size - 1; i++) {
    target[i] = target[i + 1];
  }
  memset(&target[size - 1], 0, sizeof(Person));

  printf("Контакт удален.\n");
  return 0;
}

// Добавляет контакт в первую свободную ячейку массива.
int add_person(Person *target, int size) {
  if (target == NULL) {
    printf("Ошибка: указатель ведет на NULL.\n");
    return 1;
  }

  int position = find_first_free(target, size);
  if (position == -1) {
    printf("Ошибка: список контактов полностью заполнен.\n");
    return 1;
  }

  memset(&target[position], 0, sizeof(Person));
  read_required_string(target[position].LastName, MAX_NAME_LEN,
                       "Введите фамилию контакта: ");
  read_required_string(target[position].FirstName, MAX_NAME_LEN,
                       "Введите имя контакта: ");

  safe_read_string(target[position].Patronymic, MAX_NAME_LEN,
                   "Введите отчество контакта: ");
  safe_read_string(target[position].PlaceOfWork, MAX_WORK_LEN,
                   "Введите место работы контакта: ");
  safe_read_string(target[position].JobTitle, MAX_POSITION_LEN,
                   "Введите должность контакта: ");

  read_string_list((char *)target[position].NumbersOfPhone, MAX_PHONES,
                   MAX_PHONE_LEN, "Введите номера телефонов");
  read_string_list((char *)target[position].Emails, MAX_EMAILS, MAX_EMAIL_LEN,
                   "Введите адреса электронной почты");
  read_string_list((char *)target[position].LinksSocialNetwork, MAX_LINKS,
                   MAX_LINK_LEN, "Введите ссылки на соцсети");
  read_string_list((char *)target[position].Messengers, MAX_MESSENGERS,
                   MAX_MESSENGER_LEN,
                   "Введите профили в мессенджерах");

  printf("Контакт добавлен.\n");
  return 0;
}

// Для списочных полей редактирование сделано как полный повторный ввод списка.
int edit_person(Person *target, int size) {
  if (target == NULL) {
    printf("Ошибка: указатель ведет на NULL.\n");
    return 1;
  }

  int idx =
      choose_contact(target, size, "Выберите контакт для редактирования: ");
  if (idx < 0) {
    return 1;
  }

  printf("1. Фамилия\n");
  printf("2. Имя\n");
  printf("3. Отчество\n");
  printf("4. Место работы\n");
  printf("5. Должность\n");
  printf("6. Номера телефонов\n");
  printf("7. Адреса электронной почты\n");
  printf("8. Ссылки на соцсети\n");
  printf("9. Профили в мессенджерах\n");

  switch (safe_read_int("Выберите поле для редактирования: ")) {
  case 1:
    read_required_string(target[idx].LastName, MAX_NAME_LEN,
                         "Введите новую фамилию: ");
    break;
  case 2:
    read_required_string(target[idx].FirstName, MAX_NAME_LEN,
                         "Введите новое имя: ");
    break;
  case 3:
    safe_read_string(target[idx].Patronymic, MAX_NAME_LEN,
                     "Введите новое отчество: ");
    break;
  case 4:
    safe_read_string(target[idx].PlaceOfWork, MAX_WORK_LEN,
                     "Введите новое место работы: ");
    break;
  case 5:
    safe_read_string(target[idx].JobTitle, MAX_POSITION_LEN,
                     "Введите новую должность: ");
    break;
  case 6:
    clear_list((char *)target[idx].NumbersOfPhone, MAX_PHONES, MAX_PHONE_LEN);
    read_string_list((char *)target[idx].NumbersOfPhone, MAX_PHONES,
                     MAX_PHONE_LEN, "Введите номера телефонов");
    break;
  case 7:
    clear_list((char *)target[idx].Emails, MAX_EMAILS, MAX_EMAIL_LEN);
    read_string_list((char *)target[idx].Emails, MAX_EMAILS, MAX_EMAIL_LEN,
                     "Введите адреса электронной почты");
    break;
  case 8:
    clear_list((char *)target[idx].LinksSocialNetwork, MAX_LINKS, MAX_LINK_LEN);
    read_string_list((char *)target[idx].LinksSocialNetwork, MAX_LINKS,
                     MAX_LINK_LEN, "Введите ссылки на соцсети");
    break;
  case 9:
    clear_list((char *)target[idx].Messengers, MAX_MESSENGERS,
               MAX_MESSENGER_LEN);
    read_string_list((char *)target[idx].Messengers, MAX_MESSENGERS,
                     MAX_MESSENGER_LEN,
                     "Введите профили в мессенджерах");
    break;
  default:
    printf("Неверный выбор.\n");
    return 1;
  }

  printf("Контакт обновлен.\n");
  return 0;
}

// Просмотр выводит обязательные и все заполненные необязательные поля.
int check_person(Person *target, int size) {
  if (target == NULL) {
    printf("Ошибка: указатель ведет на NULL.\n");
    return 1;
  }

  int idx = choose_contact(target, size, "Выберите контакт для просмотра: ");
  if (idx < 0) {
    return 1;
  }

  printf("Фамилия: %s\n", target[idx].LastName);
  printf("Имя: %s\n", target[idx].FirstName);
  printf("Отчество: %s\n",
         target[idx].Patronymic[0] ? target[idx].Patronymic : "не указано");
  printf("Место работы: %s\n",
         target[idx].PlaceOfWork[0] ? target[idx].PlaceOfWork : "не указано");
  printf("Должность: %s\n",
         target[idx].JobTitle[0] ? target[idx].JobTitle : "не указано");
  print_string_list("Номера телефонов", (char *)target[idx].NumbersOfPhone,
                    MAX_PHONES, MAX_PHONE_LEN);
  print_string_list("Адреса электронной почты", (char *)target[idx].Emails,
                    MAX_EMAILS, MAX_EMAIL_LEN);
  print_string_list("Ссылки на соцсети",
                    (char *)target[idx].LinksSocialNetwork, MAX_LINKS,
                    MAX_LINK_LEN);
  print_string_list("Профили в мессенджерах", (char *)target[idx].Messengers,
                    MAX_MESSENGERS, MAX_MESSENGER_LEN);

  return 0;
}

// Возвращает количество реально заполненных элементов массива.
int check_actual_size(Person *target, int size) {
  int actual_size = 0;
  if (target == NULL) {
    printf("Ошибка: указатель ведет на NULL.\n");
    return 0;
  }

  for (int i = 0; i < size; i++) {
    if (is_used(&target[i])) {
      actual_size++;
    }
  }

  return actual_size;
}

// Ищет первую пустую ячейку для добавления нового контакта.
int find_first_free(Person *target, int size) {
  if (target == NULL) {
    return -1;
  }

  for (int i = 0; i < size; i++) {
    if (!is_used(&target[i])) {
      return i;
    }
  }

  return -1;
}

// Защищенный ввод целого числа с очисткой остатка строки.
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

// Защищенный ввод строки с обрезкой символа новой строки.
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
