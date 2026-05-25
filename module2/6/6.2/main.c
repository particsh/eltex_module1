#include "header.h"

// Приложение связывается с libcontact_list.so во время запуска.
int main(void) {
  ContactList list;

  list_init(&list);
  menu(&list);
  list_clear(&list);

  return 0;
}
