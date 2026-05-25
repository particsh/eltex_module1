#include "header.h"

int main(void) {
  ContactList list;

  list_init(&list);
  menu(&list);
  list_clear(&list);

  return 0;
}
