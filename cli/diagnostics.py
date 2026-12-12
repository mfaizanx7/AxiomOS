#!/usr/bin/env python3

import os
import stat
import subprocess
from pathlib import Path

GREEN = "\033[1;32m"
RED = "\033[1;31m"
RESET = "\033[0m"

passed = 0
failed = 0

def check(name, condition):

    global passed, failed

    if condition:
        print(GREEN + "[PASS] " + RESET + name)
        passed += 1
    else:
        print(RED + "[FAIL] " + RESET + name)
        failed += 1

print("\n====================================")
print("     AXIOM OS - SYSTEM DIAGNOSTICS")
print("====================================\n")

check(
    "Compatible AxiomOS kernel",
    os.uname().release == "6.12.1-final-G1-axiomos"
)

modules = {
    line.split()[0]
    for line in Path("/proc/modules").read_text().splitlines()
}

for module in ["schedinfo", "memstat", "axiomdriver"]:
    check(module + " module loaded", module in modules)

for path in [
    "/proc/schedinfo_g1",
    "/proc/memstat_g1",
    "/proc/driverstats_g1"
]:
    check(path + " available", Path(path).exists())

device = Path("/dev/group1")

check(
    "Character device available",
    device.exists() and stat.S_ISCHR(device.stat().st_mode)
)

quantum = Path(
    "/proc/sys/kernel/sched_rr_timeslice_ms"
).read_text().strip()

check("RR quantum is 100 ms", quantum == "100")

threshold = Path(
    "/sys/module/memstat/parameters/threshold_mb"
)

check(
    "Memory threshold is 72 MB",
    threshold.exists() and threshold.read_text().strip() == "72"
)

stats = Path("/proc/driverstats_g1")

check(
    "Device buffer capacity is 2048 bytes",
    stats.exists() and
    "Buffer Capacity: 2048 bytes" in stats.read_text()
)

print("\n--- Kernel Log Inspection ---")

result = subprocess.run(
    ["sudo", "dmesg"],
    capture_output=True,
    text=True
)

if result.returncode == 0:

    import re

    errors = [
        line for line in result.stdout.splitlines()
        if re.search(
            r"kernel panic|BUG:|Oops:|general protection fault|Call Trace:",
            line,
            re.IGNORECASE
        )
    ]

    check("No matching kernel crash signatures", not errors)

    for error in errors:
        print(error)

else:
    print("[SKIP] Unable to access kernel log")

print("\n====================================")
print("Total checks:", passed + failed)
print("Passed:", passed)
print("Failed:", failed)
print("====================================")

print("\n--- System Uptime ---")
subprocess.run(["uptime"])

print("\n--- System Memory ---")
subprocess.run(["free", "-h"])

raise SystemExit(1 if failed else 0)
