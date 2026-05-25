#ifndef HEADER_H_
#define HEADER_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MESSAGE_TEXT_LEN 80

typedef struct message {
  int id;
  unsigned char priority;
  char text[MESSAGE_TEXT_LEN];
} Message;

typedef struct priority_node {
  Message data;
  struct priority_node *next;
} PriorityNode;

typedef struct priority_queue {
  PriorityNode *head;
  size_t size;
} PriorityQueue;

void queue_init(PriorityQueue *queue);
void queue_clear(PriorityQueue *queue);
int queue_push(PriorityQueue *queue, const Message *message);
int queue_pop_first(PriorityQueue *queue, Message *message);
int queue_pop_priority(PriorityQueue *queue, unsigned char priority,
                       Message *message);
int queue_pop_min_priority(PriorityQueue *queue, unsigned char min_priority,
                           Message *message);
void queue_print(const PriorityQueue *queue);
void print_message(const Message *message);

#endif
