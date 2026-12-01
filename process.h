#ifndef PROCESS_H
#define PROCESS_H

typedef struct {
    int at;      /* CPU cycles the process has run when the burst starts */
    int length;  /* cycles the burst takes */
} IoBurst;

typedef struct {
    char *name;
    int arrival;
    int service;       /* initial service time, kept for output */
    IoBurst *io_bursts;
    int io_count;
    int next_io;       /* index of the next burst to perform */
    int remaining;     /* remaining service time */
    int io_left;       /* cycles left in the current I/O burst */
    int wait;          /* cycles spent in the ready queue */
    int start;
    int finish;
    int level;         /* feedback queue level */
    int slice_used;    /* cycles used in the current quantum */
} Process;

static inline int executed(const Process *p)
{
    return p->service - p->remaining;
}

static inline int turnaround(const Process *p)
{
    return p->finish - p->arrival;
}

static inline double normalized_turnaround(const Process *p)
{
    return (double)turnaround(p) / p->service;
}

#endif
