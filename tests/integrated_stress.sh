#!/bin/bash

set -u

ROOT="$HOME/AxiomOS"
RESULTS="$ROOT/tests/stress_results"
RUN="$RESULTS/$(date +%Y%m%d_%H%M%S)"

mkdir -p "$RUN"

exec > >(tee "$RUN/summary.txt") 2>&1

echo "========================================"
echo " AXIOM OS - INTEGRATED STRESS TEST"
echo "========================================"

sudo -v || exit 1

echo "Kernel: $(uname -r)"
echo "Started: $(date)"

sudo dmesg > "$RUN/kernel_before.log"

free -h > "$RUN/memory_before.txt"

OLD_PID=$(sudo cat /proc/memstat_g1 |
    awk '/^PID:/ {print $2; exit}')

restore_monitor() {
    if [[ "$OLD_PID" =~ ^[1-9][0-9]*$ ]]; then
        echo "$OLD_PID" |
            sudo tee /proc/memstat_g1 >/dev/null
    else
        echo 1 |
            sudo tee /proc/memstat_g1 >/dev/null
    fi
}

trap restore_monitor EXIT

echo "[START] Memory workload"

timeout -k 5s 75s "$ROOT/memory/memtest" \
    > "$RUN/memory.log" 2>&1 &

MEM_PID=$!

TARGET_PID=""

for attempt in $(seq 1 30)
do
    TARGET_PID=$(pgrep -P "$MEM_PID" -x memtest | head -n 1)

    if [[ "$TARGET_PID" =~ ^[1-9][0-9]*$ ]]; then
        break
    fi

    sleep 0.1
done

if [[ ! "$TARGET_PID" =~ ^[1-9][0-9]*$ ]]; then
    echo "[FAIL] Actual memory process not found"
    exit 1
fi

echo "Memory workload PID: $TARGET_PID"

echo "$TARGET_PID" |
    sudo tee /proc/memstat_g1 >/dev/null

echo "[START] CPU scheduling workload"

sudo timeout -k 5s 30s "$ROOT/scheduler/schedtest" \
    > "$RUN/scheduler.log" 2>&1 &

SCHED_PID=$!

echo "[START] Concurrent system call validation"

for worker in 1 2 3 4
do
    (
        for iteration in $(seq 1 25)
        do
            "$ROOT/tests/axiomvalidate" || exit 1
            "$ROOT/tests/pidtest" || exit 1
        done
    ) > "$RUN/syscall_worker_$worker.log" 2>&1 &

    WORKERS[$worker]=$!
done

echo "[START] Device driver workload"

(
    for iteration in $(seq 1 5)
    do
        sudo timeout -k 3s 15s \
            "$ROOT/drivers/drivertest" || exit 1
    done
) > "$RUN/driver.log" 2>&1 &

DRIVER_PID=$!

echo "[START] Live subsystem monitoring"

(
    for sample in $(seq 1 12)
    do
        echo "===== SAMPLE $sample ====="
        date

        cat /proc/loadavg
        free -m

        sudo cat /proc/memstat_g1 | head -n 19

        cat /proc/driverstats_g1

        cat /proc/schedinfo_g1 |
            tail -n 3

        sleep 4
    done
) > "$RUN/monitoring.log" 2>&1 &

MONITOR_PID=$!

echo
echo "All workloads launched."
echo "Waiting for completion..."
echo

PASS=0
FAIL=0

check_result() {
    if wait "$2"; then
        echo "[PASS] $1"
        PASS=$((PASS + 1))
    else
        echo "[FAIL] $1"
        FAIL=$((FAIL + 1))
    fi
}

check_result "Memory workload" "$MEM_PID"
check_result "CPU scheduling workload" "$SCHED_PID"

for worker in 1 2 3 4
do
    check_result "Syscall worker $worker" \
        "${WORKERS[$worker]}"
done

check_result "Device driver workload" "$DRIVER_PID"
check_result "Subsystem monitoring" "$MONITOR_PID"

sudo dmesg > "$RUN/kernel_after.log"

diff -u "$RUN/kernel_before.log" \
        "$RUN/kernel_after.log" |
    grep '^+' |
    grep -v '^+++' > "$RUN/new_kernel_messages.log" || true

echo
echo "===== POST-STRESS KERNEL CHECK ====="

if grep -Ei \
'kernel panic|BUG:|Oops:|general protection fault|Call Trace:' \
"$RUN/new_kernel_messages.log"
then
    echo "[FAIL] Kernel error signature detected"
    FAIL=$((FAIL + 1))
else
    echo "[PASS] No new matching kernel crash signatures"
    PASS=$((PASS + 1))
fi

echo
echo "===== MEMORY THRESHOLD WARNINGS ====="

grep -i 'exceeds.*threshold' \
    "$RUN/new_kernel_messages.log" || true

echo
echo "===== FINAL SYSTEM MEMORY ====="

free -h | tee "$RUN/memory_after.txt"

echo
echo "========================================"
echo " Passed checks: $PASS"
echo " Failed checks: $FAIL"
echo " Completed: $(date)"
echo " Results: $RUN"
echo "========================================"

if [ "$FAIL" -ne 0 ]; then
    exit 1
fi
