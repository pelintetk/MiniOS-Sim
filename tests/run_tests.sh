
#!/usr/bin/env bash
set -euo pipefail

passed=0
failed=0

check_output() {
    local name="$1"
    local expected="$2"
    shift 2

    local output

    if output=$("$@" 2>&1); then
        if [[ "$output" == *"$expected"* ]]; then
            echo "PASS: $name"
            ((passed+=1))
        else
            echo "FAIL: $name (unexpected output)"
            ((failed+=1))
        fi
    else
        echo "FAIL: $name (command failed)"
        ((failed+=1))
    fi
}

check_output "FCFS basic" \
    "Simulation completed at tick 10" \
    ./minios sched -a fcfs tests/sched-basic.txt

check_output "SJF scheduling" \
    "Gantt: | P2 0-2 | P3 2-6 | P1 6-12 |" \
    ./minios sched -a sjf tests/sched-sjf.txt

check_output "SRTF preemption" \
    "Gantt: | P1 0-2 | P2 2-4 | P3 4-5 | P1 5-11 |" \
    ./minios sched -a srtf tests/sched-srtf.txt

check_output "Priority aging" \
    "Gantt: | P1 0-8 | P2 8-10 | P1 10-14 |" \
    ./minios sched -a priority tests/sched-aging.txt

check_output "Round Robin quantum 2" \
    "Gantt: | P1 0-2 | P2 2-4 | P1 4-6 | P2 6-7 | P1 7-10 |" \
    ./minios sched -a rr tests/sched-rr.txt -q 2

check_output "Context switch cost" \
    "Gantt: | P1 0-2 | CS 2-3 | P2 3-5 | CS 5-6 | P1 6-8 | CS 8-9 | P2 9-10 | CS 10-11 | P1 11-14 |" \
    ./minios sched -a rr tests/sched-rr.txt -q 2 -c 1

check_output "CSV output" \
    "P1,0,14,14,7,0" \
    ./minios sched -a rr tests/sched-rr.txt -q 2 -c 1 --csv

check_output "Compare mode" \
    "SRTF       5.00" \
    ./minios sched --compare tests/sched-srtf.txt

echo
echo "Tests passed: $passed"
echo "Tests failed: $failed"

if ((failed > 0)); then
    exit 1
fi
