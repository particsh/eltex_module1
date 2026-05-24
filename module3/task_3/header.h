#ifndef HEADER_H_
#define HEADER_H_

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// дефайны для статических массивов

#define MAX_CONTACTS 10
#define MAX_NAME_LEN 20
#define MAX_WORK_LEN 30
#define MAX_EMAIL_LEN 60
#define MAX_PHONE_LEN 15
#define MAX_LINK_LEN 100
#define MAX_EMAILS 10
#define MAX_PHONES 10
#define MAX_LINKS 10

// структура для одного человека

typedef struct person {
  char FirstName[MAX_NAME_LEN];
  char LastName[MAX_NAME_LEN];
  char Patronymic[MAX_NAME_LEN];
  char PlaceOfWork[MAX_WORK_LEN];
  char Emails[MAX_EMAILS][MAX_EMAIL_LEN];
  char NumbersOfPhone[MAX_PHONES][MAX_PHONE_LEN];
  char LinksSocialNetwork[MAX_LINKS][MAX_LINK_LEN];
} Person;

void menu(Person *target, int size); // менюшка

int del_person(Person *target, int size); // удаление человека из списка
int add_person(Person *target, int size); // добавление человека из списка
int edit_person(Person *target, int size); // редактор человека из списка
int check_person(const Person *target, int size); // просмотр человека из списка
int check_actual_size(const Person *target, int size); // актуальный размер массива
int find_first_free(const Person *target,
                    int size); // первая свободная ячейка в массиве
int safe_read_int(const char *prompt); // безопасное чтение целого числа + сообщение
void safe_read_string(char *buffer, int max_len,
                      const char *prompt); // безопасное чтение строки + сообщение
int read_file(Person *target, int max_size); // чтение файла
int write_file(Person *target, int size);    // запись в файл

#endif
