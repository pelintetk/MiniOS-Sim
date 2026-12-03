
# MiniOS-Sim

An Operating System Simulator developed in C11 for the CEN 302 Operating Systems course.

## Project Overview

MiniOS-Sim is a command-line simulator designed to demonstrate fundamental operating system concepts.

The project is organized into the following modules:

- Module A: CPU Scheduling
- Module B: Concurrency and Synchronization
- Module C: Deadlock Management
- Module D: Memory Management
- Capstone Project

## Development Environment

- Ubuntu 24.04 (WSL2)
- C11
- GCC
- GNU Make
- POSIX Threads
- Visual Studio Code

## Milestone 1 - CPU Scheduling

Module A implements a tick-based CPU scheduling simulator with five scheduling algorithms:

| Algorithm | Description |
|-----------|-------------|
| FCFS | First Come, First Served |
| SJF | Non-preemptive Shortest Job First |
| SRTF | Preemptive Shortest Remaining Time First |
| Priority | Preemptive Priority Scheduling with Aging |
| RR | Round Robin with configurable time quantum |

### Implemented Features

- Process state transitions: NEW, READY, RUNNING, WAITING, TERMINATED
- Deterministic process ordering
- CPU and I/O burst simulation
- Gantt chart generation
- Per-process turnaround, waiting, and response times
- Average scheduling metrics
- CPU utilization and throughput
- Context switch counting
- Configurable context switch overhead
- Optional process state trace
- CSV output
- Scheduling algorithm comparison
- Automated regression tests

## Build

Compile the project using:

```bash
make
```

## Run

General syntax:

```bash
./minios sched -a <algorithm> <workload-file> [options]
```

Supported algorithms:

- `fcfs`
- `sjf`
- `srtf`
- `priority`
- `rr`

### Examples

Run FCFS:

```bash
./minios sched -a fcfs tests/sched-basic.txt
```

Run SJF:

```bash
./minios sched -a sjf tests/sched-sjf.txt
```

Run preemptive SRTF:

```bash
./minios sched -a srtf tests/sched-srtf.txt
```

Run Priority Scheduling with Aging:

```bash
./minios sched -a priority tests/sched-aging.txt
```

Run Round Robin with the default quantum of 4:

```bash
./minios sched -a rr tests/sched-rr.txt
```

### Command-Line Options

| Option | Description |
|--------|-------------|
| `--trace` | Display process state transitions |
| `--csv` | Output scheduling results in CSV format |
| `-q N` | Set Round Robin quantum to N ticks (default: 4) |
| `-c N` | Set context switch cost to N ticks (default: 0) |
| `--compare` | Compare all five scheduling algorithms |

Examples:

```bash
./minios sched -a rr tests/sched-rr.txt -q 2
./minios sched -a rr tests/sched-rr.txt -q 2 -c 1
./minios sched -a fcfs tests/sched-io.txt --trace
./minios sched -a rr tests/sched-rr.txt --csv
./minios sched --compare tests/sched-srtf.txt
```

Note: `--trace` and `--csv` cannot be enabled simultaneously.

## Workload Format

Each process is specified on a separate line:

```text
PID ArrivalTime Priority CPU1 [IO1 CPU2 ...]
```

Example:

```text
# PID Arrival Priority Bursts
P1 0 3 2 2 1
P2 1 1 1
```

In this example:

- P1 arrives at tick 0 with priority 3.
- P1 executes a CPU burst of 2 ticks, performs I/O for 2 ticks, and executes another CPU burst of 1 tick.
- P2 arrives at tick 1 with priority 1 and executes a CPU burst of 1 tick.

Lower priority numbers represent higher scheduling priority.

## Scheduling Metrics

The simulator reports:

- Completion Time
- Turnaround Time
- Waiting Time
- Response Time
- Average Turnaround Time
- Average Waiting Time
- Average Response Time
- CPU Utilization
- Throughput per 100 ticks
- Context Switches

The Gantt chart displays process execution intervals, idle periods, and context-switch overhead (`CS`).

## CSV Export

Export results to a CSV file:

```bash
./minios sched -a rr tests/sched-rr.txt --csv > results.csv
```

CSV columns:

```text
pid,arrival,completion,turnaround,waiting,response
```

## Automated Tests

Run the regression test suite:

```bash
make test
```

The test suite includes eight checks covering:

1. FCFS scheduling
2. SJF scheduling
3. SRTF preemption
4. Priority aging
5. Round Robin with configurable quantum
6. Context switch overhead
7. CSV output
8. Scheduling comparison

## Clean

Remove generated build files:

```bash
make clean
```

## Project Status

Milestone 1 (Module A: CPU Scheduling) has been implemented and tested with the automated regression suite.

Additional operating system modules are planned for later milestones.
