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

// Полное заполнение структуры контакта перед вставкой в дерево.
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

// Создает новый узел бинарного дерева.
static TreeNode *create_node(const Contact *contact) {
  TreeNode *node = malloc(sizeof(TreeNode));
  if (node == NULL) {
    return NULL;
  }

  node->data = *contact;
  node->left = NULL;
  node->right = NULL;
  return node;
}

// Рекурсивное освобождение поддерева.
static void clear_node(TreeNode *node) {
  if (node == NULL) {
    return;
  }
  clear_node(node->left);
  clear_node(node->right);
  free(node);
}

// Рекурсивная вставка по ключу ФИО.
static int insert_node(TreeNode **root, const Contact *contact) {
  int cmp;

  if (*root == NULL) {
    *root = create_node(contact);
    return *root != NULL;
  }

  cmp = compare_contacts(contact, &(*root)->data);
  if (cmp == 0) {
    return 0;
  }
  if (cmp < 0) {
    return insert_node(&(*root)->left, contact);
  }
  return insert_node(&(*root)->right, contact);
}

// Итеративный поиск узла по ключу ФИО.
static TreeNode *find_node(TreeNode *root, const Contact *key) {
  while (root != NULL) {
    int cmp = compare_contacts(key, &root->data);
    if (cmp == 0) {
      return root;
    }
    root = cmp < 0 ? root->left : root->right;
  }

  return NULL;
}

// Минимальный узел в правом поддереве нужен при удалении узла с двумя детьми.
static TreeNode *find_min(TreeNode *root) {
  while (root != NULL && root->left != NULL) {
    root = root->left;
  }
  return root;
}

// Удаление узла из бинарного дерева поиска.
static int delete_node(TreeNode **root, const Contact *key) {
  TreeNode *target;
  int cmp;

  if (*root == NULL) {
    return 0;
  }

  cmp = compare_contacts(key, &(*root)->data);
  if (cmp < 0) {
    return delete_node(&(*root)->left, key);
  }
  if (cmp > 0) {
    return delete_node(&(*root)->right, key);
  }

  target = *root;
  if (target->left == NULL) {
    *root = target->right;
    free(target);
  } else if (target->right == NULL) {
    *root = target->left;
    free(target);
  } else {
    TreeNode *successor = find_min(target->right);
    Contact successor_data = successor->data;
    target->data = successor_data;
    delete_node(&target->right, &successor_data);
  }

  return 1;
}

// Симметричный обход печатает контакты в отсортированном порядке.
static void print_inorder(TreeNode *root, size_t *index) {
  if (root == NULL) {
    return;
  }

  print_inorder(root->left, index);
  print_contact_short(&root->data, *index);
  (*index)++;
  print_inorder(root->right, index);
}

// Поиск n-го элемента в порядке симметричного обхода.
static TreeNode *find_by_index_node(TreeNode *root, size_t target,
                                    size_t *current) {
  TreeNode *found;

  if (root == NULL) {
    return NULL;
  }

  found = find_by_index_node(root->left, target, current);
  if (found != NULL) {
    return found;
  }

  if (*current == target) {
    return root;
  }
  (*current)++;

  return find_by_index_node(root->right, target, current);
}

// Собирает указатели на узлы в отсортированный массив перед балансировкой.
static void collect_nodes(TreeNode *root, TreeNode **nodes, size_t *index) {
  if (root == NULL) {
    return;
  }

  collect_nodes(root->left, nodes, index);
  nodes[*index] = root;
  (*index)++;
  collect_nodes(root->right, nodes, index);
}

// Пересобирает дерево из отсортированного массива узлов.
static TreeNode *build_balanced(TreeNode **nodes, size_t start, size_t end) {
  size_t middle;
  TreeNode *root;

  if (start >= end) {
    return NULL;
  }

  middle = start + (end - start) / 2;
  root = nodes[middle];
  root->left = build_balanced(nodes, start, middle);
  root->right = build_balanced(nodes, middle + 1, end);
  return root;
}

// Возвращает узел, выбранный пользователем по номеру.
static TreeNode *choose_contact(ContactTree *tree, const char *prompt) {
  size_t index = 0;
  int choice;

  if (tree->size == 0) {
    printf("Список контактов пуст.\n");
    return NULL;
  }

  print_inorder(tree->root, &index);
  choice = safe_read_int(prompt);
  if (choice < 1 || (size_t)choice > tree->size) {
    printf("Неверный номер контакта.\n");
    return NULL;
  }

  return tree_find_by_index(tree, (size_t)choice - 1);
}

// Инициализация пустого дерева.
void tree_init(ContactTree *tree) {
  tree->root = NULL;
  tree->size = 0;
  tree->operations_since_balance = 0;
}

// Освобождает все узлы дерева.
void tree_clear(ContactTree *tree) {
  clear_node(tree->root);
  tree_init(tree);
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

// Вставляет контакт и увеличивает счетчик размера.
int tree_insert(ContactTree *tree, const Contact *contact) {
  if (!insert_node(&tree->root, contact)) {
    return 0;
  }

  tree->size++;
  return 1;
}

// Удаляет контакт по ключу ФИО.
int tree_delete(ContactTree *tree, const Contact *key) {
  if (!delete_node(&tree->root, key)) {
    return 0;
  }

  tree->size--;
  return 1;
}

// Поиск контакта по ключу ФИО.
TreeNode *tree_find(ContactTree *tree, const Contact *key) {
  return find_node(tree->root, key);
}

// Поиск контакта по порядковому номеру в отсортированном обходе.
TreeNode *tree_find_by_index(ContactTree *tree, size_t index) {
  size_t current = 0;
  return find_by_index_node(tree->root, index, &current);
}

// Балансировка не создает новые контакты, а только перекидывает связи узлов.
void tree_balance(ContactTree *tree) {
  TreeNode **nodes;
  size_t index = 0;

  if (tree->size < 2) {
    return;
  }

  nodes = malloc(tree->size * sizeof(TreeNode *));
  if (nodes == NULL) {
    printf("Ошибка: не удалось выделить память для балансировки.\n");
    return;
  }

  collect_nodes(tree->root, nodes, &index);
  tree->root = build_balanced(nodes, 0, tree->size);
  free(nodes);
}

// Периодическая балансировка запускается после нескольких изменений дерева.
void tree_balance_if_needed(ContactTree *tree) {
  tree->operations_since_balance++;
  if (tree->operations_since_balance >= BALANCE_PERIOD) {
    tree_balance(tree);
    tree->operations_since_balance = 0;
    printf("Выполнена балансировка дерева.\n");
  }
}

// Меню контактной книги на бинарном дереве.
void menu(ContactTree *tree) {
  int running = 1;

  while (running) {
    printf("\n*Книга контактов на бинарном дереве*\n");
    printf("1. Добавить контакт\n");
    printf("2. Редактировать контакт\n");
    printf("3. Удалить контакт\n");
    printf("4. Посмотреть контакт\n");
    printf("5. Принудительно сбалансировать дерево\n");
    printf("6. Выход\n");

    switch (safe_read_int("Выберите опцию: ")) {
    case 1:
      add_contact(tree);
      break;
    case 2:
      edit_contact(tree);
      break;
    case 3:
      delete_contact(tree);
      break;
    case 4:
      view_contact(tree);
      break;
    case 5:
      tree_balance(tree);
      printf("Балансировка выполнена.\n");
      break;
    case 6:
      running = 0;
      break;
    default:
      printf("Неверный выбор.\n");
      break;
    }
  }
}

// Добавляет контакт в дерево и при необходимости запускает балансировку.
int add_contact(ContactTree *tree) {
  Contact contact;

  read_contact(&contact);
  if (!tree_insert(tree, &contact)) {
    printf("Ошибка: контакт с таким ФИО уже есть или нет памяти.\n");
    return 1;
  }

  printf("Контакт добавлен.\n");
  tree_balance_if_needed(tree);
  return 0;
}

// При изменении ФИО контакт удаляется и вставляется заново с новым ключом.
int edit_contact(ContactTree *tree) {
  TreeNode *node = choose_contact(tree, "Выберите контакт для изменения: ");
  Contact old_key;
  Contact updated;
  int key_changed = 0;

  if (node == NULL) {
    return 1;
  }

  old_key = node->data;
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
    key_changed = 1;
    break;
  case 2:
    read_required_string(updated.FirstName, MAX_NAME_LEN, "Введите новое имя: ");
    key_changed = 1;
    break;
  case 3:
    safe_read_string(updated.Patronymic, MAX_NAME_LEN,
                     "Введите новое отчество: ");
    key_changed = 1;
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

  if (key_changed && compare_contacts(&old_key, &updated) != 0) {
    if (tree_find(tree, &updated) != NULL) {
      printf("Контакт с таким ФИО уже существует.\n");
      return 1;
    }
    tree_delete(tree, &old_key);
    if (!tree_insert(tree, &updated)) {
      printf("Ошибка: не удалось сохранить контакт.\n");
      return 1;
    }
  } else {
    node->data = updated;
  }

  printf("Контакт обновлен.\n");
  tree_balance_if_needed(tree);
  return 0;
}

// Удаление выбранного контакта.
int delete_contact(ContactTree *tree) {
  TreeNode *node = choose_contact(tree, "Выберите контакт для удаления: ");
  Contact key;

  if (node == NULL) {
    return 1;
  }

  key = node->data;
  tree_delete(tree, &key);
  printf("Контакт удален.\n");
  tree_balance_if_needed(tree);
  return 0;
}

// Просмотр выбранного контакта.
int view_contact(ContactTree *tree) {
  TreeNode *node = choose_contact(tree, "Выберите контакт для просмотра: ");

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
