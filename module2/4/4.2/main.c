#include "header.h"

int main(void) {
  enum { MESSAGE_COUNT = 15 };
  PriorityQueue queue;
  unsigned char generated_priorities[MESSAGE_COUNT];
  Message message;

  srand((unsigned int)time(NULL));
  queue_init(&queue);

  printf("Генерация сообщений:\n");
  for (int i = 0; i < MESSAGE_COUNT; i++) {
    Message generated;

    generated.id = i + 1;
    generated.priority = (unsigned char)(rand() % 256);
    snprintf(generated.text, sizeof(generated.text), "Сообщение #%d",
             generated.id);
    generated_priorities[i] = generated.priority;

    if (!queue_push(&queue, &generated)) {
      printf("Ошибка: не удалось добавить сообщение.\n");
      queue_clear(&queue);
      return 1;
    }
    print_message(&generated);
  }

  printf("\nОчередь после сортировки по приоритету:\n");
  queue_print(&queue);

  printf("\nИзвлечение первого элемента:\n");
  if (queue_pop_first(&queue, &message)) {
    print_message(&message);
  }

  printf("\nИзвлечение элемента с приоритетом %u:\n",
         generated_priorities[MESSAGE_COUNT / 2]);
  if (queue_pop_priority(&queue, generated_priorities[MESSAGE_COUNT / 2],
                         &message)) {
    print_message(&message);
  } else {
    printf("Элемент не найден.\n");
  }

  printf("\nИзвлечение элемента с приоритетом не ниже 128:\n");
  if (queue_pop_min_priority(&queue, 128, &message)) {
    print_message(&message);
  } else {
    printf("Элемент не найден.\n");
  }

  printf("\nОчередь после извлечений:\n");
  queue_print(&queue);

  queue_clear(&queue);
  return 0;
}
