#include "header.h"

// Приложение работает только через интерфейс библиотеки contact_list.
int main(void) {
  ContactList list;

  list_init(&list);
  menu(&list);
  list_clear(&list);

  return 0;
}
