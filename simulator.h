#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <stdbool.h>

#include "policies.h"
#include "queue.h"

typedef struct {
    Process *processes;  /* every process, in input order */
    int count;
    Policy policy;
    int quantum;
    bool verbose;
    Queue arrival, ready, io, finished;
    Process *cpu;        /* NULL when idle */
    int clock;
} Simulator;

void sim_init(Simulator *sim, Process *processes, int count, Policy policy,
              int quantum, bool verbose);
void sim_run(Simulator *sim);
Process *sim_select(Simulator *sim);  /* removes and returns the next process */
void sim_tick(Simulator *sim);        /* advances the clock by one cycle */

#endif
