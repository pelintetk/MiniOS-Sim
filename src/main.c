
#include <stdio.h>
#include <string.h>
#include "sched/parser.h"
#include "sched/scheduler.h"

int main(int argc, char *argv[]) {

    // Expected:
    // ./minios sched -a fcfs workload.txt
    // ./minios sched -a fcfs workload.txt --trace

    if ((argc != 5 && argc != 6) ||
        strcmp(argv[1], "sched") != 0 ||
        strcmp(argv[2], "-a") != 0) {

        fprintf(stderr, "Error: invalid arguments\n");
        return 1;
    }
    
    int trace_enabled = 0;
    int csv_enabled = 0;

    if (argc == 6) {
        if (strcmp(argv[5], "--trace") == 0) {
            trace_enabled = 1;
        } else if (strcmp(argv[5], "--csv") == 0) {
            csv_enabled = 1;
        } else {
            fprintf(stderr, "Error: unknown option\n");
            return 1;
        }
    }

    SchedulingPolicy selected_policy;

    if (strcmp(argv[3], "fcfs") == 0) {
        selected_policy = POLICY_FCFS;
    } else if (strcmp(argv[3], "sjf") == 0) {
        selected_policy = POLICY_SJF;
    } else if (strcmp(argv[3], "srtf") == 0) {
        selected_policy = POLICY_SRTF;
    } else if (strcmp(argv[3], "priority") == 0) {
        selected_policy = POLICY_PRIORITY;
    } else if (strcmp(argv[3], "rr") == 0) {
        selected_policy = POLICY_RR;
    } else {
        fprintf(stderr, "Error: unsupported algorithm\n");
        return 1;
    }

    PCB processes[MAX_PROCESSES] = {0};

    int count = load_workload(
        argv[4],
        processes,
        MAX_PROCESSES
    );

    if (count <= 0) {
        if (count == 0) {
            fprintf(stderr, "Error: empty workload\n");
        }
        return 1;
    }

    SchedulerConfig config = {
        .policy = selected_policy,
        .quantum = 4,
        .context_switch_cost = 0,
        .aging_interval = 2,
        .trace_enabled = trace_enabled,
        .csv_enabled = csv_enabled
    };

    return run_scheduler(processes, count, &config);
}
