#ifndef HEADER_H_
#define HEADER_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME_LEN 32
#define MAX_WORK_LEN 64
#define MAX_POSITION_LEN 64
#define MAX_EMAIL_LEN 64
#define MAX_PHONE_LEN 24
#define MAX_LINK_LEN 128
#define MAX_MESSENGER_LEN 64
#define MAX_EMAILS 10
#define MAX_PHONES 10
#define MAX_LINKS 10
#define MAX_MESSENGERS 10
#define BALANCE_PERIOD 3

typedef struct contact {
  char FirstName[MAX_NAME_LEN];
  char LastName[MAX_NAME_LEN];
  char Patronymic[MAX_NAME_LEN];
  char PlaceOfWork[MAX_WORK_LEN];
  char JobTitle[MAX_POSITION_LEN];
  char NumbersOfPhone[MAX_PHONES][MAX_PHONE_LEN];
  char Emails[MAX_EMAILS][MAX_EMAIL_LEN];
  char LinksSocialNetwork[MAX_LINKS][MAX_LINK_LEN];
  char Messengers[MAX_MESSENGERS][MAX_MESSENGER_LEN];
} Contact;

typedef struct tree_node {
  Contact data;
  struct tree_node *left;
  struct tree_node *right;
} TreeNode;

typedef struct contact_tree {
  TreeNode *root;
  size_t size;
  int operations_since_balance;
} ContactTree;

void tree_init(ContactTree *tree);
void tree_clear(ContactTree *tree);
int tree_insert(ContactTree *tree, const Contact *contact);
int tree_delete(ContactTree *tree, const Contact *key);
TreeNode *tree_find(ContactTree *tree, const Contact *key);
TreeNode *tree_find_by_index(ContactTree *tree, size_t index);
void tree_balance(ContactTree *tree);
void tree_balance_if_needed(ContactTree *tree);
int compare_contacts(const Contact *left, const Contact *right);

void menu(ContactTree *tree);
int add_contact(ContactTree *tree);
int edit_contact(ContactTree *tree);
int delete_contact(ContactTree *tree);
int view_contact(ContactTree *tree);

int safe_read_int(const char *prompt);
void safe_read_string(char *buffer, int max_len, const char *prompt);

#endif
