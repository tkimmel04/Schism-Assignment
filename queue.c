#include <stdlib.h>
#include <string.h>

#include "queue.h"

// A process is in at most one queue, so capacity = number of processes
void queue_init(Queue *queue, int capacity)
{
    queue->items = malloc(capacity * sizeof *queue->items);
    queue->length = 0;
}

void queue_push(Queue *queue, Process *process)
{
    queue->items[queue->length++] = process;
}

// Keeps the queue ordered by arrival time, ties stay in insertion order
void queue_insert_by_arrival(Queue *queue, Process *process)
{
    int i = queue->length++;
    while (i > 0 && queue->items[i - 1]->arrival > process->arrival) {
        queue->items[i] = queue->items[i - 1];
        i--;
    }
    queue->items[i] = process;
}
//Remove the item pointed at by index
void queue_remove_at(Queue *queue, int index)
{
    memmove(&queue->items[index], &queue->items[index + 1],
            (queue->length - index - 1) * sizeof *queue->items);
    queue->length--;
}
//Fetch the first process from the queue
Process *queue_pop_front(Queue *queue)
{
    Process *front = queue->items[0];
    queue_remove_at(queue, 0);
    return front;
}
//search for certain process pointer and remove it
void queue_remove(Queue *queue, Process *process)
{
    int index = 0;
    while (queue->items[index] != process)
        index++;
    queue_remove_at(queue, index);
}
