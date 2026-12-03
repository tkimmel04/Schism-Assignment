#include <stdio.h>
#include <string.h>
#include <limits.h>

#include "simulator.h"

//simulator setup, create queus and insert eery process into arrival queue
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

//Start of scheduler logic

//Find correct selector, remove chosen process from read list and return pointer
Process *sim_select(Simulator *sim)
{
    Process *process = SELECT[sim->policy](&sim->ready);
    queue_remove(&sim->ready, process);
    return process;
}

// Feedback with q=2 gives level i a quantum of 2^i, otherwise it is q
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

//decide whether current process should be moved off cpu
static bool should_preempt(const Simulator *sim, const Process *process)
{
    switch (sim->policy) {
    //for RR and FB, check whether slice_used reached the process's quantum
    case RR:
    case FB:
        return process->slice_used >= time_slice(sim, process);
    //for SR, check if there is a ready process with less remaining service
    case SR:
        return sim->ready.length > 0 &&
               select_srt(&sim->ready)->remaining < process->remaining;
    //all other policies will continue 
    default:
        return false;
    }
}

//
static void admit_arrivals(Simulator *sim)
{
    while (sim->arrival.length > 0 && sim->arrival.items[0]->arrival <= sim->clock)
        queue_push(&sim->ready, queue_pop_front(&sim->arrival));
}
//check every process in the i/o 
static void return_from_io(Simulator *sim)
{
    for (int i = 0; i < sim->io.length;) {
        Process *process = sim->io.items[i];
        //if io_left is zero, remove process from I/O and append to ready
        //move next I/O process into the array index, dont increment i
        if (process->io_left == 0) {
            queue_remove_at(&sim->io, i);
            queue_push(&sim->ready, process);
        //check the next index position
        } else {
            i++;
        }
    }
}

//determine the next action on the running process
static void release_cpu(Simulator *sim)
{
    Process *process = sim->cpu;
    if (process == NULL)
        return;
    //if remaining is 0, process is finished. finish time is set to current clock
    if (process->remaining == 0) {
        process->finish = sim->clock;
        queue_push(&sim->finished, process);
    //if process has reached next I/O point, copy its duration into io_left
    //next_io advances and the process goes to I/O
    } else if (process->next_io < process->io_count &&
               executed(process) >= process->io_bursts[process->next_io].at) {
        process->io_left = process->io_bursts[process->next_io++].length;
        queue_push(&sim->io, process);
    //if policy calls for preempt, send process back to ready
    } else if (should_preempt(sim, process)) {
        if (sim->policy == FB)
            process->level++;  /* only demoted if others are waiting */
        queue_push(&sim->ready, process);
    //else, keep running without clearing sim->cpu
    } else {
        return;
    }
    sim->cpu = NULL;
}

static void dispatch(Simulator *sim)
{
    //if cpu is already occupied or ready is empty, continue
    if (sim->cpu != NULL || sim->ready.length == 0)
        return;
    //select a process and assign to sim->cpu
    sim->cpu = sim_select(sim);
    //reset slice_used
    sim->cpu->slice_used = 0;
    //if this is the processes first cpu use, start is recorded
    if (executed(sim->cpu) == 0)  
        sim->cpu->start = sim->clock;
}

//one interval of simulation time
void sim_tick(Simulator *sim)
{
    //running process uses one full cpu cycle
    if (sim->cpu != NULL) {
        sim->cpu->remaining--;
        sim->cpu->slice_used++;
    }
    //each process in ready accumulates one waiting cycle
    for (int i = 0; i < sim->ready.length; i++)
        sim->ready.items[i]->wait++;
    //every process in I/O has one I/O cycle deducted
    for (int i = 0; i < sim->io.length; i++)
        sim->io.items[i]->io_left--;
    //advance sim clock by one
    sim->clock++;
}

//print queue when process is present for verbose
static void print_queue(const char *label, const Queue *queue)
{
    if (queue->length == 0)
        return;
    printf(" %s = {", label);
    for (int i = 0; i < queue->length; i++)
        printf("%s%s", i > 0 ? ", " : "", queue->items[i]->name);
    putchar('}');
}
//print process name columns at top of verbose output to match assignment
static void print_header(const Simulator *sim)
{
    printf("    |");
    for (int i = 0; i < sim->count; i++)
        printf(" %s |", sim->processes[i].name);
    putchar('\n');
}

//print singular line for current clock value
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


void sim_run(Simulator *sim)
{
    //print header for verbose mode
    if (sim->verbose)
        print_header(sim);
    for (;;) {
        admit_arrivals(sim);
        return_from_io(sim);
        release_cpu(sim);
        dispatch(sim);
        //print state for verbose mode
        if (sim->verbose)
            print_state(sim);
        //end if nothing reamins active, otherwise advance one cpu cycle
        if (sim->arrival.length + sim->ready.length + sim->io.length == 0 &&
            sim->cpu == NULL)
            break;
        sim_tick(sim);
    }
}
