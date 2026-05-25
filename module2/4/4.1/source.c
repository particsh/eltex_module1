#include "header.h"

// Повторяет ввод, пока обязательное поле не будет заполнено.
static void read_required_string(char *buffer, int max_len, const char *prompt) {
  do {
    safe_read_string(buffer, max_len, prompt);
    if (buffer[0] == '\0') {
      printf("Поле обязательно для заполнения.\n");
    }
  } while (buffer[0] == '\0');
}

// Универсальный ввод массивов строк внутри контакта.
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

// Очищает старые значения перед повторным вводом списка.
static void clear_string_list(char *items, int count, int item_len) {
  for (int i = 0; i < count; i++) {
    items[i * item_len] = '\0';
  }
}

// Выводит все заполненные элементы списочного поля.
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

// Полное заполнение структуры контакта перед вставкой в список.
static void read_contact(Contact *contact) {
  memset(contact, 0, sizeof(Contact));
  read_required_string(contact->LastName, MAX_NAME_LEN,
                       "Введите фамилию контакта: ");
  read_required_string(contact->FirstName, MAX_NAME_LEN,
                       "Введите имя контакта: ");
  safe_read_string(contact->Patronymic, MAX_NAME_LEN,
                   "Введите отчество контакта: ");
  safe_read_string(contact->PlaceOfWork, MAX_WORK_LEN,
                   "Введите место работы контакта: ");
  safe_read_string(contact->JobTitle, MAX_POSITION_LEN,
                   "Введите должность контакта: ");
  read_string_list((char *)contact->NumbersOfPhone, MAX_PHONES, MAX_PHONE_LEN,
                   "Введите номера телефонов");
  read_string_list((char *)contact->Emails, MAX_EMAILS, MAX_EMAIL_LEN,
                   "Введите адреса электронной почты");
  read_string_list((char *)contact->LinksSocialNetwork, MAX_LINKS,
                   MAX_LINK_LEN, "Введите ссылки на соцсети");
  read_string_list((char *)contact->Messengers, MAX_MESSENGERS,
                   MAX_MESSENGER_LEN, "Введите профили в мессенджерах");
}

// Краткая строка используется в меню выбора контакта.
static void print_contact_short(const Contact *contact, size_t index) {
  printf("%zu. %s %s", index + 1, contact->LastName, contact->FirstName);
  if (contact->Patronymic[0] != '\0') {
    printf(" %s", contact->Patronymic);
  }
  printf("\n");
}

// Полный вывод контакта с необязательными полями.
static void print_contact_full(const Contact *contact) {
  printf("Фамилия: %s\n", contact->LastName);
  printf("Имя: %s\n", contact->FirstName);
  printf("Отчество: %s\n",
         contact->Patronymic[0] ? contact->Patronymic : "не указано");
  printf("Место работы: %s\n",
         contact->PlaceOfWork[0] ? contact->PlaceOfWork : "не указано");
  printf("Должность: %s\n",
         contact->JobTitle[0] ? contact->JobTitle : "не указано");
  print_string_list("Номера телефонов", (char *)contact->NumbersOfPhone,
                    MAX_PHONES, MAX_PHONE_LEN);
  print_string_list("Адреса электронной почты", (char *)contact->Emails,
                    MAX_EMAILS, MAX_EMAIL_LEN);
  print_string_list("Ссылки на соцсети", (char *)contact->LinksSocialNetwork,
                    MAX_LINKS, MAX_LINK_LEN);
  print_string_list("Профили в мессенджерах", (char *)contact->Messengers,
                    MAX_MESSENGERS, MAX_MESSENGER_LEN);
}

// Возвращает узел, выбранный пользователем по номеру в отсортированном списке.
static ContactNode *choose_contact(ContactList *list, const char *prompt) {
  if (list->size == 0) {
    printf("Список контактов пуст.\n");
    return NULL;
  }

  size_t index = 0;
  for (ContactNode *node = list->head; node != NULL; node = node->next) {
    print_contact_short(&node->data, index++);
  }

  int choice = safe_read_int(prompt);
  if (choice < 1 || (size_t)choice > list->size) {
    printf("Неверный номер контакта.\n");
    return NULL;
  }

  return list_find_by_index(list, (size_t)choice - 1);
}

// Инициализация пустого двухсвязного списка.
void list_init(ContactList *list) {
  list->head = NULL;
  list->tail = NULL;
  list->size = 0;
}

// Освобождает все узлы списка.
void list_clear(ContactList *list) {
  ContactNode *current = list->head;

  while (current != NULL) {
    ContactNode *next = current->next;
    free(current);
    current = next;
  }

  list_init(list);
}

// Порядок сортировки: фамилия, имя, отчество.
int compare_contacts(const Contact *left, const Contact *right) {
  int result = strcmp(left->LastName, right->LastName);
  if (result != 0) {
    return result;
  }

  result = strcmp(left->FirstName, right->FirstName);
  if (result != 0) {
    return result;
  }

  return strcmp(left->Patronymic, right->Patronymic);
}

// Вставляет новый узел сразу в правильное место по алфавиту.
int list_insert_sorted(ContactList *list, const Contact *contact) {
  ContactNode *node = malloc(sizeof(ContactNode));
  if (node == NULL) {
    return 0;
  }

  node->data = *contact;
  node->prev = NULL;
  node->next = NULL;

  if (list->head == NULL) {
    list->head = node;
    list->tail = node;
  } else if (compare_contacts(contact, &list->head->data) < 0) {
    node->next = list->head;
    list->head->prev = node;
    list->head = node;
  } else {
    ContactNode *current = list->head;
    while (current->next != NULL &&
           compare_contacts(&current->next->data, contact) <= 0) {
      current = current->next;
    }

    node->next = current->next;
    node->prev = current;
    if (current->next != NULL) {
      current->next->prev = node;
    } else {
      list->tail = node;
    }
    current->next = node;
  }

  list->size++;
  return 1;
}

// Удаляет узел и аккуратно связывает соседей между собой.
void list_remove_node(ContactList *list, ContactNode *node) {
  if (node == NULL) {
    return;
  }

  if (node->prev != NULL) {
    node->prev->next = node->next;
  } else {
    list->head = node->next;
  }

  if (node->next != NULL) {
    node->next->prev = node->prev;
  } else {
    list->tail = node->prev;
  }

  free(node);
  list->size--;
}

// Поиск по индексу нужен для пользовательского выбора из меню.
ContactNode *list_find_by_index(ContactList *list, size_t index) {
  ContactNode *current = list->head;

  while (current != NULL && index > 0) {
    current = current->next;
    index--;
  }

  return current;
}

// Меню работает уже с динамическим списком, а не со статическим массивом.
void menu(ContactList *list) {
  int running = 1;

  while (running) {
    printf("\n*Упорядоченная книга контактов*\n");
    printf("1. Добавить контакт\n");
    printf("2. Редактировать контакт\n");
    printf("3. Удалить контакт\n");
    printf("4. Посмотреть контакт\n");
    printf("5. Выход\n");

    switch (safe_read_int("Выберите опцию: ")) {
    case 1:
      add_contact(list);
      break;
    case 2:
      edit_contact(list);
      break;
    case 3:
      delete_contact(list);
      break;
    case 4:
      view_contact(list);
      break;
    case 5:
      running = 0;
      break;
    default:
      printf("Неверный выбор.\n");
      break;
    }
  }
}

// Новый контакт вставляется с сохранением сортировки списка.
int add_contact(ContactList *list) {
  Contact contact;

  read_contact(&contact);
  if (!list_insert_sorted(list, &contact)) {
    printf("Ошибка: не удалось выделить память.\n");
    return 1;
  }

  printf("Контакт добавлен.\n");
  return 0;
}

// При изменении ФИО узел удаляется и вставляется заново, чтобы сохранить порядок.
int edit_contact(ContactList *list) {
  ContactNode *node = choose_contact(list, "Выберите контакт для изменения: ");
  Contact updated;
  int need_reinsert = 0;

  if (node == NULL) {
    return 1;
  }

  updated = node->data;
  printf("1. Фамилия\n");
  printf("2. Имя\n");
  printf("3. Отчество\n");
  printf("4. Место работы\n");
  printf("5. Должность\n");
  printf("6. Номера телефонов\n");
  printf("7. Адреса электронной почты\n");
  printf("8. Ссылки на соцсети\n");
  printf("9. Профили в мессенджерах\n");

  switch (safe_read_int("Выберите поле: ")) {
  case 1:
    read_required_string(updated.LastName, MAX_NAME_LEN,
                         "Введите новую фамилию: ");
    need_reinsert = 1;
    break;
  case 2:
    read_required_string(updated.FirstName, MAX_NAME_LEN, "Введите новое имя: ");
    need_reinsert = 1;
    break;
  case 3:
    safe_read_string(updated.Patronymic, MAX_NAME_LEN,
                     "Введите новое отчество: ");
    need_reinsert = 1;
    break;
  case 4:
    safe_read_string(updated.PlaceOfWork, MAX_WORK_LEN,
                     "Введите новое место работы: ");
    break;
  case 5:
    safe_read_string(updated.JobTitle, MAX_POSITION_LEN,
                     "Введите новую должность: ");
    break;
  case 6:
    clear_string_list((char *)updated.NumbersOfPhone, MAX_PHONES,
                      MAX_PHONE_LEN);
    read_string_list((char *)updated.NumbersOfPhone, MAX_PHONES, MAX_PHONE_LEN,
                     "Введите номера телефонов");
    break;
  case 7:
    clear_string_list((char *)updated.Emails, MAX_EMAILS, MAX_EMAIL_LEN);
    read_string_list((char *)updated.Emails, MAX_EMAILS, MAX_EMAIL_LEN,
                     "Введите адреса электронной почты");
    break;
  case 8:
    clear_string_list((char *)updated.LinksSocialNetwork, MAX_LINKS,
                      MAX_LINK_LEN);
    read_string_list((char *)updated.LinksSocialNetwork, MAX_LINKS,
                     MAX_LINK_LEN, "Введите ссылки на соцсети");
    break;
  case 9:
    clear_string_list((char *)updated.Messengers, MAX_MESSENGERS,
                      MAX_MESSENGER_LEN);
    read_string_list((char *)updated.Messengers, MAX_MESSENGERS,
                     MAX_MESSENGER_LEN, "Введите профили в мессенджерах");
    break;
  default:
    printf("Неверный выбор.\n");
    return 1;
  }

  if (need_reinsert) {
    list_remove_node(list, node);
    if (!list_insert_sorted(list, &updated)) {
      printf("Ошибка: не удалось сохранить контакт.\n");
      return 1;
    }
  } else {
    node->data = updated;
  }

  printf("Контакт обновлен.\n");
  return 0;
}

// Удаление выбранного пользователем контакта.
int delete_contact(ContactList *list) {
  ContactNode *node = choose_contact(list, "Выберите контакт для удаления: ");

  if (node == NULL) {
    return 1;
  }

  list_remove_node(list, node);
  printf("Контакт удален.\n");
  return 0;
}

// Просмотр выбранного контакта.
int view_contact(ContactList *list) {
  ContactNode *node = choose_contact(list, "Выберите контакт для просмотра: ");

  if (node == NULL) {
    return 1;
  }

  print_contact_full(&node->data);
  return 0;
}

// Защищенный ввод числа.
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

// Защищенный ввод строки.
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
