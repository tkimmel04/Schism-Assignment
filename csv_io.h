#ifndef CSV_IO_H
#define CSV_IO_H

#include "queue.h"

Process *read_processes(const char *path, int *count);
void write_results(const char *path, const Queue *finished);

#endif
