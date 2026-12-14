
#include <stdio.h>
#include <string.h>
#include "sched/parser.h"
#include "sched/scheduler.h"
#include <stdlib.h>
#include "sync/counter.h" 

static int run_comparison(const char *workload_path) {
    const SchedulingPolicy policies[] = {
        POLICY_FCFS,
        POLICY_SJF,
        POLICY_SRTF,
        POLICY_PRIORITY,
        POLICY_RR
    };

    const char *names[] = {
        "FCFS", "SJF", "SRTF", "PRIORITY", "RR"
    };

    printf("%-10s %-12s %-12s %-12s %-10s %-10s\n",
           "Algorithm", "Avg.TAT", "Avg.Wait",
           "Avg.Resp", "CPU(%)", "Switches");

    for (int i = 0; i < 5; i++) {
        PCB processes[MAX_PROCESSES] = {0};

        int count = load_workload(
            workload_path, processes, MAX_PROCESSES
        );

        if (count <= 0) {
            if (count == 0) {
                fprintf(stderr, "Error: empty workload\n");
            }
            return 1;
        }

        SchedulerConfig config = {
            .policy = policies[i],
            .quantum = 4,
            .context_switch_cost = 0,
            .aging_interval = 2,
            .trace_enabled = 0,
            .csv_enabled = 0,
            .compare_enabled = 1
        };

        SchedulerResult result = {0};

        if (run_scheduler(processes, count, &config, &result) != 0) {
            fprintf(stderr, "Error: comparison failed for %s\n",
                    names[i]);
            return 1;
        }

        printf("%-10s %-12.2f %-12.2f %-12.2f %-10.2f %-10d\n",
               names[i],
               result.avg_turnaround,
               result.avg_waiting,
               result.avg_response,
               result.cpu_utilization,
               result.context_switches);
    }

    return 0;
}

int main(int argc, char *argv[]) {
    
    // Module B1: Shared Counter
    if (argc == 6 &&
        strcmp(argv[1], "sync") == 0 &&
        strcmp(argv[2], "counter") == 0) {

        char *end_threads;
        char *end_iterations;

        long threads = strtol(argv[3], &end_threads, 10);
        long iterations = strtol(argv[4], &end_iterations, 10);

        if (*end_threads != '\0' ||
            *end_iterations != '\0' ||
            threads < 1 || threads > 64 ||
            iterations < 1 || iterations > 10000000) {

            fprintf(stderr, "Error: invalid counter arguments\n");
            return 1;
        }
        
        int use_mutex;

        if (strcmp(argv[5], "safe") == 0) {
            use_mutex = 1;
        } else if (strcmp(argv[5], "unsafe") == 0) {
            use_mutex = 0;
        } else {
            fprintf(stderr, "Error: unsupported counter mode\n");
            return 1;
        }

        return run_counter((int)threads, (int)iterations, use_mutex);

    }

        if (argc == 4 &&
        strcmp(argv[1], "sched") == 0 &&
        strcmp(argv[2], "--compare") == 0) {

        return run_comparison(argv[3]);
    }

    // Expected:
    // ./minios sched -a fcfs workload.txt
    // ./minios sched -a fcfs workload.txt --trace

    
    if (argc < 5 ||
        strcmp(argv[1], "sched") != 0 ||
        strcmp(argv[2], "-a") != 0) {

        fprintf(stderr, "Error: invalid arguments\n");
        return 1;
    }
    
    int trace_enabled = 0;
    int csv_enabled = 0;
    int quantum = 4;
    int context_switch_cost = 0;

    for (int i = 5; i < argc; i++) {
        if (strcmp(argv[i], "--trace") == 0) {
            trace_enabled = 1;

        } else if (strcmp(argv[i], "--csv") == 0) {
            csv_enabled = 1;

        } else if (strcmp(argv[i], "-q") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: missing quantum value\n");
                return 1;
            }

            char *endptr;
            long value = strtol(argv[++i], &endptr, 10);

            if (*endptr != '\0' || value <= 0 || value > 10000) {
                fprintf(stderr, "Error: invalid quantum value\n");
                return 1;
            }

            quantum = (int)value;

            } else if (strcmp(argv[i], "-c") == 0) {
                if (i + 1 >= argc) {
                    fprintf(stderr, "Error: missing context switch cost\n");
                    return 1;
                }

                char *endptr;
                long value = strtol(argv[++i], &endptr, 10);

                if (*endptr != '\0' || value < 0 || value > 10000) {
                    fprintf(stderr, "Error: invalid context switch cost\n");
                    return 1;
                }

                context_switch_cost = (int)value;

            } else {
                fprintf(stderr, "Error: unknown option: %s\n", argv[i]);
                return 1;
            }
    }

    if (trace_enabled && csv_enabled) {
        fprintf(stderr, "Error: CSV and trace cannot be used together\n");
        return 1;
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
        .quantum = quantum,
        .context_switch_cost = context_switch_cost,
        .aging_interval = 2,
        .trace_enabled = trace_enabled,
        .csv_enabled = csv_enabled,
        .compare_enabled = 0
    };

    SchedulerResult result = {0};

    return run_scheduler(processes, count, &config, &result);
}
