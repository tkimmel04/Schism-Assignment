#include "policies.h"

typedef double (*KeyFn)(const Process *);

static Process *first_minimum(const Queue *ready, KeyFn key)
{
    //first ready process is selected as best candidate
    Process *best = ready->items[0];
    //check all other processes
    for (int i = 1; i < ready->length; i++)
        if (key(ready->items[i]) < key(best))
            best = ready->items[i];
    return best;
}

static double arrival_time(const Process *p)    { return p->arrival; }
static double service_time(const Process *p)    { return p->service; }
static double remaining_time(const Process *p)  { return p->remaining; }
static double feedback_level(const Process *p)  { return p->level; }

// HRRN picks the largest (w + s) / s, so minimize its negative
static double negative_response_ratio(const Process *p)
{
    return -(double)(p->wait + p->service) / p->service;
}
//Select smalled original arrival time for FF
Process *select_fcfs(const Queue *ready)     { return first_minimum(ready, arrival_time); }
//Select first ready-queue entry for RR
Process *select_rr(const Queue *ready)       { return ready->items[0]; }
//select smallest total service time for SP
Process *select_spn(const Queue *ready)      { return first_minimum(ready, service_time); }
//Select smallest remaining service for SR
Process *select_srt(const Queue *ready)      { return first_minimum(ready, remaining_time); }
//select largest response ratio for HR
Process *select_hrrn(const Queue *ready)     { return first_minimum(ready, negative_response_ratio); }
//pick the smallest level for FB
Process *select_feedback(const Queue *ready) { return first_minimum(ready, feedback_level); }

const SelectFn SELECT[] = {
    [FF] = select_fcfs,
    [RR] = select_rr,
    [SP] = select_spn,
    [SR] = select_srt,
    [HR] = select_hrrn,
    [FB] = select_feedback,
};
