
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

# Verify expected failures and their exit codes
check_error() {
    local name="$1"
    local expected_message="$2"
    local expected_code="$3"
    shift 3

    local output
    local actual_code=0

    output=$("$@" 2>&1) || actual_code=$?

    if [[ "$actual_code" -eq "$expected_code" &&
          "$output" == *"$expected_message"* ]]; then
        echo "PASS: $name"
        ((passed+=1))
    else
        echo "FAIL: $name"
        echo "  Expected exit code: $expected_code"
        echo "  Actual exit code: $actual_code"
        echo "  Output: $output"
        ((failed+=1))
    fi
}

check_error "Invalid quantum input" \
    "Error: invalid quantum value" \
    1 \
    ./minios sched -a rr tests/sched-rr.txt -q 0

# Compare context switch cost 0 and 1
check_context_switch_comparison() {
    local output_zero
    local output_one

    output_zero=$(./minios sched -a rr tests/sched-rr.txt -q 2 -c 0)
    output_one=$(./minios sched -a rr tests/sched-rr.txt -q 2 -c 1)

    if [[ "$output_zero" == *"Simulation completed at tick 10"* &&
          "$output_zero" == *"CPU Utilization: 100.00%"* &&
          "$output_zero" == *"Context Switches: 4"* &&
          "$output_one" == *"Simulation completed at tick 14"* &&
          "$output_one" == *"CPU Utilization: 71.43%"* &&
          "$output_one" == *"Context Switches: 4"* &&
          "$output_one" == *"| CS 2-3 |"* ]]; then

        echo "PASS: Context switch cost comparison"
        ((passed+=1))
    else
        echo "FAIL: Context switch cost comparison"
        ((failed+=1))
    fi
}

check_context_switch_comparison

# Verify CPU execution and context-switch durations separately
check_gantt_durations() {
    local output
    local gantt
    local cpu_ticks=0
    local cs_ticks=0

    output=$(./minios sched -a rr tests/sched-rr.txt -q 2 -c 1)
    gantt=$(printf '%s\n' "$output" | grep '^Gantt:')

    for segment in $(printf '%s\n' "$gantt" |
                     grep -oE '(P[0-9]+|CS) [0-9]+-[0-9]+'); do
        :
    done

    # Extract individual Gantt segments
    while read -r process interval; do
        start=${interval%-*}
        end=${interval#*-}
        duration=$((end - start))

        if [[ "$process" == "CS" ]]; then
            cs_ticks=$((cs_ticks + duration))
        else
            cpu_ticks=$((cpu_ticks + duration))
        fi
    done < <(printf '%s\n' "$gantt" |
             grep -oE '(P[0-9]+|CS) [0-9]+-[0-9]+')

    if [[ "$cpu_ticks" -eq 10 && "$cs_ticks" -eq 4 ]]; then
        echo "PASS: CPU and CS durations (CPU=10, CS=4)"
        ((passed+=1))
    else
        echo "FAIL: CPU and CS durations"
        echo "  Expected: CPU=10, CS=4"
        echo "  Actual: CPU=$cpu_ticks, CS=$cs_ticks"
        ((failed+=1))
    fi
}

check_gantt_durations

# Module B1: Shared Counter (safe mode)
check_counter_safe() {
    local output

    if output=$(./minios sync counter 4 100000 safe 2>&1) &&
       [[ "$output" == *"Mode: SAFE (mutex)"* ]] &&
       [[ "$output" == *"Expected: 400000"* ]] &&
       [[ "$output" == *"Actual: 400000"* ]]; then

        echo "PASS: Shared counter safe mode"
        ((passed+=1))
    else
        echo "FAIL: Shared counter safe mode"
        echo "$output"
        ((failed+=1))
    fi
}

check_counter_safe

echo
echo "Tests passed: $passed"
echo "Tests failed: $failed"

if ((failed > 0)); then
    exit 1
fi
