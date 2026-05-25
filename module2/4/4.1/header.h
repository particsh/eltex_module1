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

typedef struct contact_node {
  Contact data;
  struct contact_node *prev;
  struct contact_node *next;
} ContactNode;

typedef struct contact_list {
  ContactNode *head;
  ContactNode *tail;
  size_t size;
} ContactList;

void list_init(ContactList *list);
void list_clear(ContactList *list);
int list_insert_sorted(ContactList *list, const Contact *contact);
void list_remove_node(ContactList *list, ContactNode *node);
ContactNode *list_find_by_index(ContactList *list, size_t index);
int compare_contacts(const Contact *left, const Contact *right);

void menu(ContactList *list);
int add_contact(ContactList *list);
int edit_contact(ContactList *list);
int delete_contact(ContactList *list);
int view_contact(ContactList *list);

int safe_read_int(const char *prompt);
void safe_read_string(char *buffer, int max_len, const char *prompt);

#endif
