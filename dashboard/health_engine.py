import os
import stat
import re
import time
import subprocess

from pathlib import Path

cached = None
last_check = 0

def read(path):
    try:
        return Path(path).read_text().strip()
    except OSError:
        return None

def get_health(metrics, expected_kernel):

    global cached, last_check

    now = time.monotonic()

    if cached is not None and now - last_check < 10:
        return cached

    checks = []

    def check(name, condition, category="Core"):
        status = (
            "UNKNOWN" if condition is None
            else "PASS" if condition
            else "FAIL"
        )

        checks.append({
            "name": name,
            "status": status,
            "category": category
        })

    check(
        "Compatible AxiomOS kernel",
        os.uname().release == expected_kernel
    )

    system = metrics.get("system") or {}

    check(
        "Group system call",
        system.get("name") == "AxiomOS"
        and system.get("group") == 1
    )

    modules = metrics.get("modules") or {}

    for module in [
        "schedinfo",
        "memstat",
        "axiomdriver"
    ]:
        check(
            module + " module loaded",
            modules.get(module, False)
        )

    for path in [
        "/proc/schedinfo_g1",
        "/proc/memstat_g1",
        "/proc/driverstats_g1"
    ]:
        check(
            path + " available",
            Path(path).exists()
        )

    try:
        device_ok = stat.S_ISCHR(
            Path("/dev/group1").stat().st_mode
        )
    except OSError:
        device_ok = False

    check("Character device", device_ok)

    check(
        "Round Robin quantum: 100 ms",
        metrics.get("rr_quantum") == "100"
    )

    check(
        "Memory threshold: 72 MB",
        metrics.get("memory_threshold") == "72"
    )

    driver = metrics.get("driver") or {}

    check(
        "Device capacity: 2048 bytes",
        driver.get("Buffer Capacity") == "2048 bytes"
    )

    try:
        result = subprocess.run(
            [
                "journalctl", "-k", "-b",
                "--no-pager", "-o", "cat"
            ],
            capture_output=True,
            text=True,
            timeout=4
        )

        if result.returncode == 0 and result.stdout.strip():
            errors = re.findall(
                r"kernel panic|BUG:|Oops:|"
                r"general protection fault|Call Trace:",
                result.stdout,
                re.IGNORECASE
            )

            check(
                "No matching kernel crash signatures",
                not errors
            )
        else:
            check("Kernel log inspection", None)

    except (OSError, subprocess.TimeoutExpired):
        check("Kernel log inspection", None)

    check(
        "FUSE device available",
        Path("/dev/fuse").exists(),
        "Compatibility"
    )

    for service, name in [
        ("upower.service", "UPower service"),
        (r"run-vmblock\x2dfuse.mount", "VMware FUSE mount")
    ]:
        try:
            result = subprocess.run(
                ["systemctl", "is-active", service],
                capture_output=True,
                text=True,
                timeout=3
            )

            check(
                name,
                result.stdout.strip() == "active",
                "Compatibility"
            )

        except (OSError, subprocess.TimeoutExpired):
            check(name, None, "Compatibility")

    passed = sum(
        c["status"] == "PASS" for c in checks
    )

    failed = sum(
        c["status"] == "FAIL" for c in checks
    )

    unknown = sum(
        c["status"] == "UNKNOWN" for c in checks
    )

    cached = {
        "score": round(100 * passed / len(checks)),
        "passed": passed,
        "failed": failed,
        "unknown": unknown,
        "total": len(checks),
        "checks": checks,
        "timestamp": time.time()
    }

    last_check = now

    return cached
