#!/usr/bin/env python3

import subprocess
from pathlib import Path

BASE = Path("/sys/module/schedinfo/parameters")

POLICIES = {
    -1: "ALL",
    0: "NORMAL",
    1: "FIFO",
    2: "ROUND ROBIN",
    3: "BATCH",
    5: "IDLE",
    6: "DEADLINE"
}

def set_parameter(name, value):
    result = subprocess.run(
        ["sudo", "tee", str(BASE / name)],
        input=str(value) + "\n",
        text=True,
        stdout=subprocess.DEVNULL
    )

    if result.returncode == 0:
        print("[SUCCESS] Configuration updated")
    else:
        print("[ERROR] Configuration failed")

def show_processes():
    print(Path("/proc/schedinfo_g1").read_text())

def show_configuration():
    policy = int(
        (BASE / "policy_filter").read_text()
    )

    nice = int(
        (BASE / "nice_filter").read_text()
    )

    quantum = Path(
        "/proc/sys/kernel/sched_rr_timeslice_ms"
    ).read_text().strip()

    print("\nCURRENT SCHEDULER CONFIGURATION")
    print("Policy filter:", POLICIES.get(policy, policy))
    print("Nice filter:", "ALL" if nice == -21 else nice)
    print("Actual RR quantum:", quantum, "ms")

while True:

    print("\n====================================")
    print("    AXIOM OS - SCHEDULER CONTROL")
    print("====================================")

    print("1. View current configuration")
    print("2. View processes")
    print("3. Filter by scheduling policy")
    print("4. Filter by nice value")
    print("5. Reset all filters")
    print("0. Return to main menu")

    try:
        choice = input("\naxiom@scheduler:~$ ")

        if choice == "1":
            show_configuration()

        elif choice == "2":
            show_processes()

        elif choice == "3":

            for key, value in POLICIES.items():
                print(key, "-", value)

            policy = int(input("Select policy: "))

            if policy in POLICIES:
                set_parameter("policy_filter", policy)
            else:
                print("Invalid policy")

        elif choice == "4":

            nice = int(input(
                "Nice value (-20 to 19, -21 for ALL): "
            ))

            if -21 <= nice <= 19:
                set_parameter("nice_filter", nice)
            else:
                print("Invalid nice value")

        elif choice == "5":
            set_parameter("policy_filter", -1)
            set_parameter("nice_filter", -21)

        elif choice == "0":
            break

        else:
            print("Invalid option")

    except (ValueError, OSError) as error:
        print("Error:", error)

    except (KeyboardInterrupt, EOFError):
        break
