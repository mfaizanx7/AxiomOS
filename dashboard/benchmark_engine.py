import subprocess
import time
import threading

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

BENCHMARKS = {
    "syscalls": {
        "name": "System Call Validation",
        "path": "tests/axiomvalidate",
        "timeout": 15
    },
    "pid": {
        "name": "PID Inspection Validation",
        "path": "tests/pidtest",
        "timeout": 15
    },
    "security": {
        "name": "Security Validation",
        "path": "tests/securitytest",
        "timeout": 15
    },
    "memory": {
        "name": "Memory Allocation Benchmark",
        "path": "memory/memtest",
        "timeout": 90
    }
}


BENCHMARKS.update({
    "scheduler": {
        "name": "CPU Scheduling Benchmark",
        "path": "/usr/local/libexec/axiomos/run-benchmark",
        "timeout": 120,
        "privileged": True
    },
    "quantum": {
        "name": "Round Robin Quantum Validation",
        "path": "/usr/local/libexec/axiomos/run-benchmark",
        "timeout": 120,
        "privileged": True
    },
    "driver": {
        "name": "Device Driver Validation",
        "path": "/usr/local/libexec/axiomos/run-benchmark",
        "timeout": 120,
        "privileged": True
    }
})

benchmark_lock = threading.Lock()

def run_benchmark(key):

    if key not in BENCHMARKS:
        return {
            "error": "Unknown benchmark"
        }

    if not benchmark_lock.acquire(blocking=False):
        return {
            "error": "Another benchmark is running"
        }

    try:

        config = BENCHMARKS[key]

        executable = ROOT / config["path"]

        if not executable.is_file():
            return {
                "error": "Benchmark executable missing"
            }

        start = time.monotonic()

        try:

            command = [str(executable)]

            if config.get("privileged"):
                command = [
                    "/usr/bin/pkexec",
                    str(executable),
                    key
                ]

            result = subprocess.run(
                command,
                cwd=str(executable.parent),
                capture_output=True,
                text=True,
                timeout=config["timeout"]
            )

            duration = time.monotonic() - start

            return {
                "name": config["name"],
                "status": (
                    "PASS" if result.returncode == 0
                    else "FAIL"
                ),
                "returncode": result.returncode,
                "duration": round(duration, 3),
                "output": result.stdout + result.stderr
            }

        except subprocess.TimeoutExpired:

            return {
                "name": config["name"],
                "status": "TIMEOUT",
                "error": "Benchmark execution timed out"
            }

        except OSError as error:

            return {
                "status": "ERROR",
                "error": str(error)
            }

    finally:
        benchmark_lock.release()
