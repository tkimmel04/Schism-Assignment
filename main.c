#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "csv_io.h"
#include "simulator.h"

static const char *POLICY_NAMES[] = { [FF] = "FF", [RR] = "RR", [SP] = "SP",
                                      [SR] = "SR", [HR] = "HR", [FB] = "FB" 
};
//compare input scheduler argument with policy names, if invalid, exit with a error                                      
static Policy parse_policy(const char *name)
{
    for (Policy policy = FF; policy <= FB; policy++)
        if (strcmp(name, POLICY_NAMES[policy]) == 0)
            return policy;
    fprintf(stderr, "schsim: unknown scheduler '%s'\n", name);
    exit(1);
}

int main(int argc, char **argv)
{
    Policy policy = FF;
    int quantum = 1, option;
    bool verbose = false;

    //getopt process options -s, -q, and -v in the input
    //optarg is the value following -s and -q
    while ((option = getopt(argc, argv, "s:q:v")) != -1) {
        if (option == 's')
            policy = parse_policy(optarg);
        else if (option == 'q')
            quantum = atoi(optarg);
        else if (option == 'v')
            verbose = true;
    }

    //quantum input must be either 1 or 2
    if (policy == FB && quantum != 1 && quantum != 2) {
        fprintf(stderr, "schsim: feedback quantum must be 1 or 2\n");
        return 1;
    }

    int count;
    Process *processes = read_processes(argv[optind], &count);
    Simulator sim;
    sim_init(&sim, processes, count, policy, quantum, verbose);
    sim_run(&sim);
    write_results(argv[optind + 1], &sim.finished);
    return 0;
}
