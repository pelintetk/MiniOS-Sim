#include <stdio.h>
#include <string.h>
#include "scheduler.h"

// =======================
// READY QUEUE OPERATIONS
// =======================

void queue_init(ReadyQueue *queue) {
    queue->front = 0;
    queue->rear = 0;
    queue->size = 0;
}

int queue_push(ReadyQueue *queue, int process_index) {
    if (queue->size >= MAX_PROCESSES) {
        return -1;
    }

    queue->items[queue->rear] = process_index;
    queue->rear = (queue->rear + 1) % MAX_PROCESSES;
    queue->size++;

    return 0;
}

int queue_pop(ReadyQueue *queue) {
    if (queue->size == 0) {
        return -1;
    }

    int index = queue->items[queue->front];
    queue->front = (queue->front + 1) % MAX_PROCESSES;
    queue->size--;

    return index;
}

// =======================
// PROCESS STATE FUNCTIONS
// =======================

static const char *state_name(ProcessState state) {
    switch (state) {
        case NEW:        return "NEW";
        case READY:      return "READY";
        case RUNNING:    return "RUNNING";
        case WAITING:    return "WAITING";
        case TERMINATED: return "TERMINATED";
        default:         return "UNKNOWN";
    }
}

static void change_state(PCB *process, ProcessState new_state,
                         int clock, int trace_enabled) {
    if (trace_enabled) {
        printf(
            "t=%d %s %s -> %s\n",
            clock,
            process->pid,
            state_name(process->state),
            state_name(new_state)
        );
    }

    process->state = new_state;
}

// =======================
// FCFS POLICY
// =======================

static void sort_process_indices_by_pid(
    int indices[], int count, const PCB processes[]) {

    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (strcmp(processes[indices[i]].pid,
                       processes[indices[j]].pid) > 0) {

                int temp = indices[i];
                indices[i] = indices[j];
                indices[j] = temp;
            }
        }
    }
}

static int pick_next_fcfs(ReadyQueue *queue) {
    return queue_pop(queue);
}

static int pick_next_sjf(ReadyQueue *queue, PCB processes[]) {
    if (queue->size == 0) {
        return -1;
    }

    int best_position = 0;

    for (int i = 1; i < queue->size; i++) {
        int pos = (queue->front + i) % MAX_PROCESSES;
        int best_pos = (queue->front + best_position) % MAX_PROCESSES;

        int current = queue->items[pos];
        int best = queue->items[best_pos];

        if (processes[current].remaining_time <
                processes[best].remaining_time ||
            (processes[current].remaining_time ==
                processes[best].remaining_time &&
            processes[current].ready_entry_time <
                processes[best].ready_entry_time) ||
            (processes[current].remaining_time ==
                processes[best].remaining_time &&
            processes[current].ready_entry_time ==
                processes[best].ready_entry_time &&
            strcmp(processes[current].pid,
                    processes[best].pid) < 0)) {

            best_position = i;
        }

    }

    int best_pos = (queue->front + best_position) % MAX_PROCESSES;
    int selected = queue->items[best_pos];

    for (int i = best_position; i < queue->size - 1; i++) {
        int from = (queue->front + i + 1) % MAX_PROCESSES;
        int to = (queue->front + i) % MAX_PROCESSES;

        queue->items[to] = queue->items[from];
    }

    queue->rear = (queue->rear - 1 + MAX_PROCESSES) % MAX_PROCESSES;
    queue->size--;

    return selected;
}

static int peek_shortest_remaining(const ReadyQueue *queue,
                                   const PCB processes[]) {
    if (queue->size == 0) {
        return -1;
    }

    int best = queue->items[queue->front];

    for (int i = 1; i < queue->size; i++) {
        int pos = (queue->front + i) % MAX_PROCESSES;
        int current = queue->items[pos];

        if (processes[current].remaining_time <
                processes[best].remaining_time ||
            (processes[current].remaining_time ==
                processes[best].remaining_time &&
            processes[current].ready_entry_time <
                processes[best].ready_entry_time) ||
            (processes[current].remaining_time ==
                processes[best].remaining_time &&
            processes[current].ready_entry_time ==
                processes[best].ready_entry_time &&
            strcmp(processes[current].pid,
                    processes[best].pid) < 0)) {

            best = current;
        }

    }

    return best;
}

static void apply_aging(PCB processes[], int count,
                        int clock, int aging_interval) {
    if (aging_interval <= 0) {
        return;
    }

    for (int i = 0; i < count; i++) {
        PCB *p = &processes[i];

        if (p->state != READY) {
            continue;
        }

        int waited = clock - p->ready_entry_time;
        int improvement = waited / aging_interval;

        p->current_priority = p->priority - improvement;

        if (p->current_priority < 0) {
            p->current_priority = 0;
        }
    }
}

static int peek_highest_priority(const ReadyQueue *queue,
                                 const PCB processes[]) {
    if (queue->size == 0) {
        return -1;
    }

    int best = queue->items[queue->front];

    for (int i = 1; i < queue->size; i++) {
        int pos = (queue->front + i) % MAX_PROCESSES;
        int current = queue->items[pos];

        if (processes[current].current_priority <
                processes[best].current_priority ||
            (processes[current].current_priority ==
                 processes[best].current_priority &&
             processes[current].ready_entry_time <
                 processes[best].ready_entry_time) ||
            (processes[current].current_priority ==
                 processes[best].current_priority &&
             processes[current].ready_entry_time ==
                 processes[best].ready_entry_time &&
             strcmp(processes[current].pid,
                    processes[best].pid) < 0)) {
            best = current;
        }
    }

    return best;
}

static int remove_ready_process(ReadyQueue *queue, int selected) {
    int position = -1;

    for (int i = 0; i < queue->size; i++) {
        int pos = (queue->front + i) % MAX_PROCESSES;

        if (queue->items[pos] == selected) {
            position = i;
            break;
        }
    }

    if (position == -1) {
        return -1;
    }

    for (int i = position; i < queue->size - 1; i++) {
        int from = (queue->front + i + 1) % MAX_PROCESSES;
        int to = (queue->front + i) % MAX_PROCESSES;

        queue->items[to] = queue->items[from];
    }

    queue->rear = (queue->rear - 1 + MAX_PROCESSES) % MAX_PROCESSES;
    queue->size--;

    return selected;
}

// =======================
// GANTT CHART
// =======================

static int record_segment(GanttSegment segments[], int *segment_count,
                          int max_segments, int process_index,
                          int start, int end) {
    if (*segment_count > 0) {
        GanttSegment *last = &segments[*segment_count - 1];

        if (last->process_index == process_index &&
            last->end == start) {
            last->end = end;
            return 0;
        }
    }

    if (*segment_count >= max_segments) {
        return -1;
    }

    segments[*segment_count].process_index = process_index;
    segments[*segment_count].start = start;
    segments[*segment_count].end = end;

    (*segment_count)++;
    return 0;
}

// =======================
// SCHEDULING METRICS
// =======================

static void print_csv(const PCB processes[], int count) {
    int ordered_indices[MAX_PROCESSES];

    for (int i = 0; i < count; i++) {
        ordered_indices[i] = i;
    }

    sort_process_indices_by_pid(ordered_indices, count, processes);

    printf("pid,arrival,completion,turnaround,waiting,response\n");

    for (int i = 0; i < count; i++) {
        const PCB *p = &processes[ordered_indices[i]];

        int turnaround = p->completion_time - p->arrival_time;
        int response = p->first_start_time - p->arrival_time;

        printf("%s,%d,%d,%d,%d,%d\n",
               p->pid,
               p->arrival_time,
               p->completion_time,
               turnaround,
               p->waiting_time,
               response);
    }
}

static void print_metrics(const PCB processes[], int count, int total_time,
                          const GanttSegment segments[], int segment_count) {
    double total_turnaround = 0;
    double total_waiting = 0;
    double total_response = 0;

    printf("\nPID\tArrival\tCompletion\tTurnaround\tWaiting\tResponse\n");

    for (int i = 0; i < count; i++) {
        const PCB *p = &processes[i];

        int turnaround = p->completion_time - p->arrival_time;
        int response = p->first_start_time - p->arrival_time;

        printf("%s\t%d\t%d\t\t%d\t\t%d\t%d\n",
               p->pid,
               p->arrival_time,
               p->completion_time,
               turnaround,
               p->waiting_time,
               response);

        total_turnaround += turnaround;
        total_waiting += p->waiting_time;
        total_response += response;
    }

    printf("\nAverage Turnaround: %.2f\n", total_turnaround / count);
    printf("Average Waiting: %.2f\n", total_waiting / count);
    printf("Average Response: %.2f\n", total_response / count);

    int busy_ticks = 0;
    int context_switches = 0;
    int previous_process = -1;

    for (int i = 0; i < segment_count; i++) {
        const GanttSegment *s = &segments[i];

        if (s->process_index < 0) {
            continue;
        }

        busy_ticks += s->end - s->start;

        if (previous_process != -1 &&
            previous_process != s->process_index) {
            context_switches++;
        }

        previous_process = s->process_index;
    }

    if (total_time > 0) {
        double utilization = 100.0 * busy_ticks / total_time;
        double throughput = 100.0 * count / total_time;

        printf("CPU Utilization: %.2f%%\n", utilization);
        printf("Throughput (per 100 ticks): %.2f\n", throughput);
    }

    printf("Context Switches: %d\n", context_switches);
}

// =======================
// SHARED SCHEDULING ENGINE
// =======================

int run_scheduler(PCB processes[], int count,
                const SchedulerConfig *config,
                SchedulerResult *result) {
    if (count <= 0 || count > MAX_PROCESSES ||
        config == NULL ||
        (config->policy != POLICY_FCFS && 
            config->policy != POLICY_SJF && 
            config->policy != POLICY_SRTF &&
            config->policy != POLICY_PRIORITY &&
            config->policy != POLICY_RR)) {
        return 1;
    }
    
    if (config->csv_enabled && config->trace_enabled) {
        fprintf(stderr, "Error: CSV and trace cannot be used together\n");
        return 1;
    }

    ReadyQueue queue;
    queue_init(&queue);

    int clock = 0;
    int completed = 0;
    int running = -1;
    int quantum_used = 0;
    int last_cpu_process = -1;
    int switch_ticks_remaining = 0;
    int switch_paid = 0;


    GanttSegment segments[MAX_SEGMENTS];
    int segment_count = 0;
    for (int i = 0; i < count; i++) {
        processes[i].current_priority = processes[i].priority;
    }

    while (completed < count) {

        // 1. Move arriving and I/O-completed processes to READY
        int ordered_indices[MAX_PROCESSES];

        for (int i = 0; i < count; i++) {
            ordered_indices[i] = i;
        }

        sort_process_indices_by_pid(ordered_indices, count, processes);

        for (int k = 0; k < count; k++) {
            int i = ordered_indices[k];
            PCB *p = &processes[i];

            if (p->state == NEW && p->arrival_time == clock) {
                change_state(p, READY, clock, config->trace_enabled);
                p->ready_entry_time = clock;

                if (queue_push(&queue, i) != 0) {
                    return 1;
                }
            }

            if (p->state == WAITING &&
                p->io_completion_time == clock) {
                p->current_burst++;
                p->remaining_time = p->bursts[p->current_burst];

                change_state(p, READY, clock, config->trace_enabled);
                p->ready_entry_time = clock;

                if (queue_push(&queue, i) != 0) {
                    return 1;
                }
            }
        }
        if (config->policy == POLICY_PRIORITY) {
            apply_aging(processes, count, clock,
                    config->aging_interval);
        }

        // SRTF: Preempt if a READY process has less remaining time
        if (config->policy == POLICY_SRTF && running != -1) {
            int shortest = peek_shortest_remaining(&queue, processes);

            if (shortest != -1 &&
                processes[shortest].remaining_time <
                processes[running].remaining_time) {

                PCB *p = &processes[running];

                change_state(p, READY, clock, config->trace_enabled);
                p->ready_entry_time = clock;

                if (queue_push(&queue, running) != 0) {
                    fprintf(stderr, "Error: ready queue is full\n");
                    return 1;
                }

                running = -1;
            }
        }

        // PRIORITY: Preempt when a higher-priority process is READY
        if (config->policy == POLICY_PRIORITY && running != -1) {
            int highest = peek_highest_priority(&queue, processes);

            if (highest != -1 &&
                processes[highest].current_priority <
                processes[running].current_priority) {

                PCB *p = &processes[running];

                change_state(p, READY, clock, config->trace_enabled);
                p->ready_entry_time = clock;

                if (queue_push(&queue, running) != 0) {
                    fprintf(stderr, "Error: ready queue is full\n");
                    return 1;
                }

                running = -1;
            }
        }
        
        // Handle context switch cost before dispatch
        if (running == -1 && queue.size > 0 &&
            switch_ticks_remaining == 0 && !switch_paid) {

            int next_process = -1;

            if (config->policy == POLICY_PRIORITY) {
                next_process =
                    peek_highest_priority(&queue, processes);

            } else if (config->policy == POLICY_SJF ||
                       config->policy == POLICY_SRTF) {
                next_process =
                    peek_shortest_remaining(&queue, processes);

            } else {
                next_process = queue.items[queue.front];
            }

            if (last_cpu_process != -1 &&
                next_process != last_cpu_process &&
                config->context_switch_cost > 0) {

                switch_ticks_remaining =
                    config->context_switch_cost;
            }
        }

        // Execute one context-switch tick
        if (switch_ticks_remaining > 0) {

            if (record_segment(
                    segments, &segment_count,
                    MAX_SEGMENTS, -2,
                    clock, clock + 1) != 0) {

                fprintf(stderr,
                        "Error: too many Gantt segments\n");
                return 1;
            }

            switch_ticks_remaining--;
            clock++;

            if (switch_ticks_remaining == 0) {
                switch_paid = 1;
            }

            continue;
        }

        // 2. Dispatch if CPU is free
        if (running == -1 && queue.size > 0) {

            if (config->policy == POLICY_PRIORITY) {
                int highest = peek_highest_priority(&queue, processes);
                running = remove_ready_process(&queue, highest);

            } else if (config->policy == POLICY_SJF ||
                       config->policy == POLICY_SRTF) {
                running = pick_next_sjf(&queue, processes);

            } else {
                running = pick_next_fcfs(&queue);
            }

            if (running == -1) {
                fprintf(stderr, "Error: failed to select process\n");
                return 1;
            }

            PCB *p = &processes[running];

            if (p->first_start_time == -1) {
                p->first_start_time = clock;
            }

            p->waiting_time += clock - p->ready_entry_time;

            change_state(p, RUNNING, clock,
                         config->trace_enabled);
            if (config->policy == POLICY_RR) {
                quantum_used = 0;
            }
            switch_paid = 0;
        }

        // 3. Record CPU usage and execute one tick
        if (record_segment(segments, &segment_count,
                           MAX_SEGMENTS, running,
                           clock, clock + 1) != 0) {
            fprintf(stderr, "Error: too many Gantt segments\n");
            return 1;
        }

        if (running != -1) {
            last_cpu_process = running;
            processes[running].remaining_time--;

            if (config->policy == POLICY_RR) {
                quantum_used++;
            }
        }

        clock++;

        // 4. Check completion of the current CPU burst
        if (running != -1 &&
            processes[running].remaining_time == 0) {
            PCB *p = &processes[running];

            if (p->current_burst + 1 < p->burst_count) {
                int io_duration =
                    p->bursts[p->current_burst + 1];

                p->io_completion_time = clock + io_duration;
                p->current_burst++;

                change_state(p, WAITING, clock,
                             config->trace_enabled);
            } else {
                p->completion_time = clock;

                change_state(p, TERMINATED, clock,
                             config->trace_enabled);

                completed++;
            }

            running = -1;
        }

        // 5. Round Robin: rotate after quantum expires
        if (config->policy == POLICY_RR &&
            running != -1 &&
            quantum_used >= config->quantum) {

            PCB *p = &processes[running];

            change_state(p, READY, clock, config->trace_enabled);
            p->ready_entry_time = clock;

            if (queue_push(&queue, running) != 0) {
                fprintf(stderr, "Error: ready queue is full\n");
                return 1;
            }

            running = -1;
            quantum_used = 0;
        }

    }

    // Store simulation results for comparison
    if (result != NULL) {
        double total_turnaround = 0;
        double total_waiting = 0;
        double total_response = 0;

        int busy_ticks = 0;
        int context_switches = 0;
        int previous_process = -1;

        for (int i = 0; i < count; i++) {
            const PCB *p = &processes[i];

            total_turnaround +=
                p->completion_time - p->arrival_time;

            total_waiting += p->waiting_time;

            total_response +=
                p->first_start_time - p->arrival_time;
        }

        for (int i = 0; i < segment_count; i++) {
            const GanttSegment *s = &segments[i];

            if (s->process_index == -1) {
                continue;
            }

            busy_ticks += s->end - s->start;

            if (previous_process != -1 &&
                previous_process != s->process_index) {
                context_switches++;
            }

            previous_process = s->process_index;
        }

        result->avg_turnaround = total_turnaround / count;
        result->avg_waiting = total_waiting / count;
        result->avg_response = total_response / count;

        result->cpu_utilization =
            clock > 0 ? 100.0 * busy_ticks / clock : 0.0;

        result->throughput =
            clock > 0 ? 100.0 * count / clock : 0.0;

        result->context_switches = context_switches;
        result->total_time = clock;
    }

    if (config->csv_enabled) {
        print_csv(processes, count);
        return 0;
    }

    // Compare mode only stores metrics; it does not print details.
    if (config->compare_enabled) {
        return 0;
    }

    // Print simulation results
    printf("Simulation completed at tick %d\n", clock);
    printf("Gantt: ");

    for (int i = 0; i < segment_count; i++) {
        const GanttSegment *s = &segments[i];

        if (s->process_index == -2) {
            printf("| CS %d-%d ", s->start, s->end);

        } else if (s->process_index == -1) {
            printf("| IDLE %d-%d ", s->start, s->end);

        } else {
            printf("| %s %d-%d ",
                processes[s->process_index].pid,
                s->start, s->end);
        }
    }

    printf("|\n");

    print_metrics(processes, count, clock,
                  segments, segment_count);

    return 0;
}