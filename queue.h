#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

typedef struct {
    Process **items;
    int length;
} Queue;

void queue_init(Queue *queue, int capacity);
void queue_push(Queue *queue, Process *process);
void queue_insert_by_arrival(Queue *queue, Process *process);
Process *queue_pop_front(Queue *queue);
void queue_remove_at(Queue *queue, int index);
void queue_remove(Queue *queue, Process *process);

#endif
