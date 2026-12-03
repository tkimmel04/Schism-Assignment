#ifndef POLICIES_H
#define POLICIES_H

#include "queue.h"

typedef enum { FF, RR, SP, SR, HR, FB } Policy;

typedef Process *(*SelectFn)(const Queue *ready);

Process *select_fcfs(const Queue *ready);
Process *select_rr(const Queue *ready);
Process *select_spn(const Queue *ready);
Process *select_srt(const Queue *ready);
Process *select_hrrn(const Queue *ready);
Process *select_feedback(const Queue *ready);

extern const SelectFn SELECT[];

#endif
