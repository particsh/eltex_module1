#include "header.h"

// Удаляет элемент после previous; previous == NULL означает удаление головы.
static int pop_after(PriorityQueue *queue, PriorityNode *previous,
                     Message *message) {
  PriorityNode *target = previous == NULL ? queue->head : previous->next;

  if (target == NULL) {
    return 0;
  }

  if (message != NULL) {
    *message = target->data;
  }

  if (previous == NULL) {
    queue->head = target->next;
  } else {
    previous->next = target->next;
  }

  free(target);
  queue->size--;
  return 1;
}

// Инициализация пустой очереди.
void queue_init(PriorityQueue *queue) {
  queue->head = NULL;
  queue->size = 0;
}

// Освобождает все элементы очереди.
void queue_clear(PriorityQueue *queue) {
  PriorityNode *current = queue->head;

  while (current != NULL) {
    PriorityNode *next = current->next;
    free(current);
    current = next;
  }

  queue_init(queue);
}

// Очередь хранится отсортированной: чем больше число, тем выше приоритет.
int queue_push(PriorityQueue *queue, const Message *message) {
  PriorityNode *node = malloc(sizeof(PriorityNode));
  if (node == NULL) {
    return 0;
  }

  node->data = *message;
  node->next = NULL;

  if (queue->head == NULL || message->priority > queue->head->data.priority) {
    node->next = queue->head;
    queue->head = node;
  } else {
    PriorityNode *current = queue->head;
    while (current->next != NULL &&
           current->next->data.priority >= message->priority) {
      current = current->next;
    }
    node->next = current->next;
    current->next = node;
  }

  queue->size++;
  return 1;
}

// Извлекает первый элемент очереди, то есть сообщение с максимальным приоритетом.
int queue_pop_first(PriorityQueue *queue, Message *message) {
  return pop_after(queue, NULL, message);
}

// Извлекает первый найденный элемент с точным значением приоритета.
int queue_pop_priority(PriorityQueue *queue, unsigned char priority,
                       Message *message) {
  PriorityNode *previous = NULL;
  PriorityNode *current = queue->head;

  while (current != NULL) {
    if (current->data.priority == priority) {
      return pop_after(queue, previous, message);
    }
    previous = current;
    current = current->next;
  }

  return 0;
}

// Извлекает элемент с приоритетом не ниже заданного порога.
int queue_pop_min_priority(PriorityQueue *queue, unsigned char min_priority,
                           Message *message) {
  if (queue->head != NULL && queue->head->data.priority >= min_priority) {
    return queue_pop_first(queue, message);
  }

  return 0;
}

// Печатает текущее состояние очереди сверху вниз.
void queue_print(const PriorityQueue *queue) {
  const PriorityNode *current = queue->head;

  if (current == NULL) {
    printf("Очередь пуста.\n");
    return;
  }

  while (current != NULL) {
    print_message(&current->data);
    current = current->next;
  }
}

// Единый формат вывода сообщения.
void print_message(const Message *message) {
  printf("id=%d priority=%u text=\"%s\"\n", message->id,
         (unsigned int)message->priority, message->text);
}
