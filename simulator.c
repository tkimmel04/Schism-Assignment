#include <stdio.h>
#include <string.h>
#include <limits.h>

#include "simulator.h"

void sim_init(Simulator *sim, Process *processes, int count, Policy policy,
              int quantum, bool verbose)
{
    *sim = (Simulator){ .processes = processes, .count = count,
                        .policy = policy, .quantum = quantum, .verbose = verbose };
    queue_init(&sim->arrival, count);
    queue_init(&sim->ready, count);
    queue_init(&sim->io, count);
    queue_init(&sim->finished, count);
    for (int i = 0; i < count; i++)
        queue_insert_by_arrival(&sim->arrival, &processes[i]);
}

/* ---- scheduler ------------------------------------------------------- */

Process *sim_select(Simulator *sim)
{
    Process *process = SELECT[sim->policy](&sim->ready);
    queue_remove(&sim->ready, process);
    return process;
}

/* Feedback with q=2 gives level i a quantum of 2^i; otherwise it is q. */
static int time_slice(const Simulator *sim, const Process *process)
{
    if (sim->policy == FB && sim->quantum == 2) {
        int slice = 1;
        
        for (int level = 0; level < process->level; level++)
        { 
                if (slice > INT_MAX / 2)
                    return INT_MAX;
                slice *= 2;
        }
        return slice;

    } 
    return sim->quantum;
}


static bool should_preempt(const Simulator *sim, const Process *process)
{
    switch (sim->policy) {
    case RR:
    case FB:
        return process->slice_used >= time_slice(sim, process);
    case SR:
        return sim->ready.length > 0 &&
               select_srt(&sim->ready)->remaining < process->remaining;
    default:
        return false;
    }
}

/* ---- queue transitions at the start of a cycle ----------------------- */

static void admit_arrivals(Simulator *sim)
{
    while (sim->arrival.length > 0 && sim->arrival.items[0]->arrival <= sim->clock)
        queue_push(&sim->ready, queue_pop_front(&sim->arrival));
}

static void return_from_io(Simulator *sim)
{
    for (int i = 0; i < sim->io.length;) {
        Process *process = sim->io.items[i];
        if (process->io_left == 0) {
            queue_remove_at(&sim->io, i);
            queue_push(&sim->ready, process);
        } else {
            i++;
        }
    }
}

/* Moves the running process to the finish, I/O or ready queue if it is due. */
static void release_cpu(Simulator *sim)
{
    Process *process = sim->cpu;
    if (process == NULL)
        return;

    if (process->remaining == 0) {
        process->finish = sim->clock;
        queue_push(&sim->finished, process);
    } else if (process->next_io < process->io_count &&
               executed(process) >= process->io_bursts[process->next_io].at) {
        process->io_left = process->io_bursts[process->next_io++].length;
        queue_push(&sim->io, process);
    } else if (should_preempt(sim, process)) {
        if (sim->policy == FB)
            process->level++;  /* only demoted if others are waiting */
        queue_push(&sim->ready, process);
    } else {
        return;
    }
    sim->cpu = NULL;
}

static void dispatch(Simulator *sim)
{
    if (sim->cpu != NULL || sim->ready.length == 0)
        return;
    sim->cpu = sim_select(sim);
    sim->cpu->slice_used = 0;
    if (executed(sim->cpu) == 0)  /* first time on the CPU */
        sim->cpu->start = sim->clock;
}

/* ---- one cycle of the clock ------------------------------------------ */

void sim_tick(Simulator *sim)
{
    if (sim->cpu != NULL) {
        sim->cpu->remaining--;
        sim->cpu->slice_used++;
    }
    for (int i = 0; i < sim->ready.length; i++)
        sim->ready.items[i]->wait++;
    for (int i = 0; i < sim->io.length; i++)
        sim->io.items[i]->io_left--;
    sim->clock++;
}

/* ---- verbose output ---------------------------------------------------- */

static void print_queue(const char *label, const Queue *queue)
{
    if (queue->length == 0)
        return;
    printf(" %s = {", label);
    for (int i = 0; i < queue->length; i++)
        printf("%s%s", i > 0 ? ", " : "", queue->items[i]->name);
    putchar('}');
}

static void print_header(const Simulator *sim)
{
    printf("    |");
    for (int i = 0; i < sim->count; i++)
        printf(" %s |", sim->processes[i].name);
    putchar('\n');
}

static void print_state(const Simulator *sim)
{
    printf("%3d:", sim->clock);
    for (int i = 0; i < sim->count; i++) {
        const Process *process = &sim->processes[i];
        printf("  %-*s ", (int)strlen(process->name), process == sim->cpu ? "#" : " ");
    }
    putchar('|');
    print_queue("arrival", &sim->arrival);
    print_queue("ready", &sim->ready);
    print_queue("io", &sim->io);
    putchar('\n');
}

/* ---- main loop --------------------------------------------------------- */

void sim_run(Simulator *sim)
{
    if (sim->verbose)
        print_header(sim);
    for (;;) {
        admit_arrivals(sim);
        return_from_io(sim);
        release_cpu(sim);
        dispatch(sim);
        if (sim->verbose)
            print_state(sim);
        if (sim->arrival.length + sim->ready.length + sim->io.length == 0 &&
            sim->cpu == NULL)
            break;
        sim_tick(sim);
    }
}
