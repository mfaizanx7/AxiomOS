#!/usr/bin/env python3

import subprocess
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

def run_test(path, privileged=False):

    executable = ROOT / path

    if not executable.is_file():
        print("Test executable not found:", executable)
        return

    command = ["timeout", "-k", "5s", "90s",
               str(executable)]

    if privileged:
        command.insert(0, "sudo")

    result = subprocess.run(command)

    print("\nExit status:", result.returncode)

    if result.returncode == 0:
        print("[SUCCESS] Execution completed")
    else:
        print("[WARNING] Check test output")

if os.uname().release != "6.12.1-final-G1-axiomos":
    raise SystemExit("Compatible AxiomOS kernel required")

while True:

    print("\n====================================")
    print("    AXIOM OS - BENCHMARK CENTRE")
    print("====================================")

    print("1. CPU scheduling benchmark")
    print("2. Memory allocation benchmark")
    print("3. Device driver validation")
    print("4. System call validation")
    print("5. PID syscall validation")
    print("6. Security validation")
    print("7. Round Robin quantum validation")
    print("0. Return to main menu")

    try:
        choice = input("\naxiom@benchmark:~$ ")

        if choice == "1":
            run_test("scheduler/schedtest", True)

        elif choice == "2":
            run_test("memory/memtest")

        elif choice == "3":

            print("Warning: This test clears the device buffer.")

            if input("Continue? (y/n): ").lower() == "y":
                run_test("drivers/drivertest", True)

        elif choice == "4":
            run_test("tests/axiomvalidate")

        elif choice == "5":
            run_test("tests/pidtest")

        elif choice == "6":
            run_test("tests/securitytest")

        elif choice == "7":
            run_test("scheduler/quantumtest", True)

        elif choice == "0":
            break

        else:
            print("Invalid option")

    except (KeyboardInterrupt, EOFError):
        break
