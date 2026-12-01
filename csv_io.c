#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "csv_io.h"

/* A line starting with " is a process; a line starting with , is an I/O
 * burst for the process before it. */
Process *read_processes(const char *path, int *count)
{
    FILE *file = fopen(path, "r");
    Process *processes = NULL;
    char line[256], name[64];
    int first, second;

    *count = 0;
    while (fgets(line, sizeof line, file)) {
        if (line[0] == '"') {
            sscanf(line, "\"%[^\"]\", %d, %d", name, &first, &second);
            processes = realloc(processes, (*count + 1) * sizeof *processes);
            processes[(*count)++] = (Process){ .name = strdup(name), .arrival = first,
                                               .service = second, .remaining = second };
        } else if (line[0] == ',') {
            Process *process = &processes[*count - 1];
            sscanf(line, ", %d, %d", &first, &second);
            process->io_bursts = realloc(process->io_bursts,
                                         (process->io_count + 1) * sizeof *process->io_bursts);
            process->io_bursts[process->io_count++] = (IoBurst){ first, second };
        }
    }
    fclose(file);
    return processes;
}

void write_results(const char *path, const Queue *finished)
{
    FILE *file = fopen(path, "w");
    double total_turnaround = 0, total_normalized = 0;

    for (int i = 0; i < finished->length; i++) {
        const Process *p = finished->items[i];
        fprintf(file, "\"%s\", %d, %d, %d, %d, %d, %.2f\n", p->name, p->arrival,
                p->service, p->start, p->finish, turnaround(p), normalized_turnaround(p));
        total_turnaround += turnaround(p);
        total_normalized += normalized_turnaround(p);
    }
    fprintf(file, "%.2f, %.2f\n", total_turnaround / finished->length,
            total_normalized / finished->length);
    fclose(file);
}
