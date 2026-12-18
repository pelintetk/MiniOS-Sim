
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

| Property | Safe (Mutex) | Unsafe (No Mutex) |
|---|---|---|
| Command | `./build/minios-tsan sync counter 4 100000 safe` | `./build/minios-tsan sync counter 4 100000 unsafe` |
| Threads | 4 | 4 |
| Increments per thread | 100000 | 100000 |
| Expected count | 400000 | 400000 |
| Synchronization | pthread mutex | None |
| ThreadSanitizer result | No data race reported | Data race detected |
| Exit code | 0 (previously verified) | 66 |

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

