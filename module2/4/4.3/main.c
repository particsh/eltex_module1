#include "header.h"

int main(void) {
  ContactTree tree;

  tree_init(&tree);
  menu(&tree);
  tree_clear(&tree);

  return 0;
}
