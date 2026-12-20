
# B1 - Shared Counter: ThreadSanitizer Comparison

## Experiment Setup

- Operating System: Ubuntu 24.04 (WSL2)
- Compiler: Clang
- Sanitizer: ThreadSanitizer
- Number of threads: 4
- Increments per thread: 100000
- Expected counter value: 400000

## Compilation Command

```bash
clang -std=c11 -Wall -Wextra -pthread \
-fsanitize=thread -g -O1 \
src/main.c src/sched/parser.c src/sched/scheduler.c \
src/sync/counter.c -o build/minios-tsan
```


## Safe and Unsafe Comparison

Both configurations were executed with the same workload:
4 threads and 100000 increments per thread.

| Mode | Threads | Increments/Thread | Expected Count | Actual Count | ThreadSanitizer Warning | Exit Code |
|------|---------|-------------------|----------------|--------------|-------------------------|-----------|
| Safe (Mutex) | 4 | 100000 | 400000 | 400000 | No data race reported | 0 |
| Unsafe (No Mutex) | 4 | 100000 | 400000 | Non-deterministic | Data race detected | 66 |

### ThreadSanitizer Findings

**Safe Mode**
- Synchronization: pthread mutex
- Expected count: 400000
- Actual count: 400000
- ThreadSanitizer: No data race reported in the tested run
- Exit status: 0

**Unsafe Mode**
- Synchronization: None
- Expected count: 400000
- Actual count: May vary across executions
- ThreadSanitizer: Data race detected in counter_worker()
- Exit status: 66
- Reported location: src/sync/counter.c:22:25

### Interpretation

Both modes use identical thread counts and iteration counts.

The safe configuration protects shared counter updates with a mutex and produces the expected result.

The unsafe configuration permits unsynchronized concurrent updates, causing a data race detected by ThreadSanitizer. The actual counter value is not deterministic.


## Observations

In safe mode, the shared counter was protected using a pthread mutex. The observed counter value was 400000, matching the expected value.

In unsafe mode, multiple threads accessed and modified the shared counter without synchronization. ThreadSanitizer detected a data race in counter_worker().

The unsafe program terminated with exit code 66, and the diagnostic identified the conflicting access in src/sync/counter.c.

## Evidence Files

- `evidence/m2/counter-runs.txt` - Five normal runs of each mode.
- `evidence/m2/counter-tsan-safe.txt` - Safe mode ThreadSanitizer output.
- `evidence/m2/counter-tsan-unsafe.txt` - Unsafe mode ThreadSanitizer report.

## Conclusion

Mutex protection prevents concurrent unsynchronized modification of the shared counter in the tested safe configuration.

The unsafe configuration demonstrates a data race, confirmed by ThreadSanitizer. Unsafe behavior is not deterministic and may produce different results across executions.

