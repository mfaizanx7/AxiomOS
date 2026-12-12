#!/usr/bin/env python3

import json
import os
import time
import ctypes
import platform
from event_monitor import monitor_events
from kernel_logs import get_kernel_logs
from health_engine import get_health
from benchmark_controller import start_benchmark, benchmark_status
import errno
from urllib.parse import urlparse, parse_qs

from pathlib import Path
from http.server import HTTPServer, BaseHTTPRequestHandler

ROOT = Path(__file__).resolve().parent

EXPECTED_KERNEL = "6.12.1-final-G1-axiomos"

if platform.release() != EXPECTED_KERNEL:
    raise SystemExit("Compatible AxiomOS kernel required")

class GroupInfo(ctypes.Structure):
    _fields_ = [
        ("group_id", ctypes.c_uint32),
        ("rr_timeslice_ms", ctypes.c_uint32),
        ("memory_threshold_mb", ctypes.c_uint32),
        ("device_buffer_kb", ctypes.c_uint32),
        ("os_name", ctypes.c_char * 32),
        ("kernel_version", ctypes.c_char * 32)
    ]

libc = ctypes.CDLL(None, use_errno=True)
libc.syscall.restype = ctypes.c_long

def read_file(path):
    try:
        return Path(path).read_text().strip()
    except OSError:
        return None

def group_info():
    info = GroupInfo()

    result = libc.syscall(
        ctypes.c_long(464),
        ctypes.byref(info)
    )

    if result != 0:
        return {"error": "Group syscall failed"}

    return {
        "name": info.os_name.decode(),
        "kernel": info.kernel_version.decode(),
        "group": info.group_id,
        "rr_default": info.rr_timeslice_ms,
        "threshold_default": info.memory_threshold_mb,
        "buffer_kb": info.device_buffer_kb
    }

def cpu_snapshot():
    line = Path("/proc/stat").read_text().splitlines()[0]

    values = list(map(int, line.split()[1:9]))

    idle = values[3] + values[4]

    return sum(values), idle

previous_cpu = cpu_snapshot()

def cpu_usage():
    global previous_cpu

    current = cpu_snapshot()

    total = current[0] - previous_cpu[0]
    idle = current[1] - previous_cpu[1]

    previous_cpu = current

    if total <= 0:
        return None

    return round(
        max(0, min(100, 100 * (total - idle) / total)),
        2
    )

def memory_info():
    values = {}

    for line in Path("/proc/meminfo").read_text().splitlines():
        key, value = line.split(":", 1)
        values[key] = int(value.split()[0])

    total = values["MemTotal"]
    available = values["MemAvailable"]
    used = total - available

    return {
        "total_mb": round(total / 1024, 2),
        "used_mb": round(used / 1024, 2),
        "available_mb": round(available / 1024, 2),
        "percent": round(used * 100 / total, 2)
    }

def scheduler_info():
    raw = read_file("/proc/schedinfo_g1")

    if raw is None:
        return None

    processes = []

    for line in raw.splitlines():
        parts = line.split()

        if len(parts) != 6 or not parts[0].isdigit():
            continue

        try:
            processes.append({
                "pid": int(parts[0]),
                "name": parts[1],
                "nice": int(parts[2]),
                "policy": parts[3],
                "voluntary": int(parts[4]),
                "involuntary": int(parts[5])
            })
        except ValueError:
            continue

    policies = {}

    for process in processes:
        policy = process["policy"]

        policies[policy] = policies.get(policy, 0) + 1

    return {
        "count": len(processes),
        "policies": policies,
        "processes": processes
    }

def driver_info():
    raw = read_file("/proc/driverstats_g1")

    if raw is None:
        return None

    stats = {}

    for line in raw.splitlines():
        if ":" not in line:
            continue

        key, value = line.split(":", 1)

        stats[key.strip()] = value.strip()

    return stats

def module_info():
    raw = read_file("/proc/modules") or ""

    loaded = {
        line.split()[0]
        for line in raw.splitlines()
        if line.strip()
    }

    return {
        name: name in loaded
        for name in [
            "schedinfo",
            "memstat",
            "axiomdriver"
        ]
    }

def get_metrics():
    return {
        "timestamp": time.time(),
        "system": group_info(),
        "cpu_percent": cpu_usage(),
        "memory": memory_info(),
        "scheduler": scheduler_info(),
        "driver": driver_info(),
        "modules": module_info(),
        "rr_quantum": read_file(
            "/proc/sys/kernel/sched_rr_timeslice_ms"
        ),
        "memory_threshold": read_file(
            "/sys/module/memstat/parameters/threshold_mb"
        ),
        "uptime_seconds": float(
            Path("/proc/uptime").read_text().split()[0]
        )
    }


class ProcInfo(ctypes.Structure):
    _fields_ = [
        ("pid", ctypes.c_int32),
        ("ppid", ctypes.c_int32),
        ("uid", ctypes.c_uint32),
        ("nice", ctypes.c_int32),
        ("policy", ctypes.c_uint32),
        ("reserved", ctypes.c_uint32),
        ("voluntary_switches", ctypes.c_uint64),
        ("involuntary_switches", ctypes.c_uint64),
        ("comm", ctypes.c_char * 16)
    ]

def inspect_process(pid):
    info = ProcInfo()

    ctypes.set_errno(0)

    result = libc.syscall(
        ctypes.c_long(465),
        ctypes.c_int(pid),
        ctypes.byref(info)
    )

    if result != 0:
        error = ctypes.get_errno()

        status = {
            errno.EINVAL: 400,
            errno.ESRCH: 404,
            errno.EACCES: 403,
            errno.EPERM: 403
        }.get(error, 500)

        return {
            "error": os.strerror(error),
            "errno": error
        }, status

    policies = {
        0: "NORMAL",
        1: "FIFO",
        2: "RR",
        3: "BATCH",
        5: "IDLE",
        6: "DEADLINE"
    }

    return {
        "pid": info.pid,
        "ppid": info.ppid,
        "uid": info.uid,
        "name": info.comm.decode(errors="replace"),
        "nice": info.nice,
        "policy": policies.get(info.policy, "UNKNOWN"),
        "voluntary": info.voluntary_switches,
        "involuntary": info.involuntary_switches,
        "source": "axiom_getpidinfo (syscall 465)"
    }, 200

class Handler(BaseHTTPRequestHandler):

    def send_data(self, data, content_type, status=200):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)


    def do_POST(self):

        parsed = urlparse(self.path)

        if parsed.path != "/api/benchmark/run":
            self.send_error(404)
            return

        if self.headers.get("Origin") != "http://127.0.0.1:8080":
            self.send_data(
                b'{"error":"Invalid origin"}',
                "application/json",
                403
            )
            return

        key = parse_qs(parsed.query).get("key", [""])[0]

        result, status = start_benchmark(key)

        self.send_data(
            json.dumps(result).encode(),
            "application/json",
            status
        )

    def do_GET(self):

        parsed = urlparse(self.path)


        if parsed.path == "/api/benchmark/status":

            self.send_data(
                json.dumps(benchmark_status()).encode(),
                "application/json"
            )
            return

        if parsed.path == "/api/process":
            try:
                pid = int(
                    parse_qs(parsed.query)["pid"][0]
                )

                if not 1 <= pid <= 2147483647:
                    raise ValueError()

            except (KeyError, ValueError, IndexError):
                self.send_data(
                    json.dumps({
                        "error": "Invalid process ID"
                    }).encode(),
                    "application/json",
                    400
                )
                return

            data, status = inspect_process(pid)

            self.send_data(
                json.dumps(data).encode(),
                "application/json",
                status
            )
            return


        if self.path == "/api/metrics":

            try:
                metrics = get_metrics()
                metrics["events"] = monitor_events(metrics)
                metrics["kernel_logs"] = get_kernel_logs()
                metrics["health"] = get_health(metrics, EXPECTED_KERNEL)
                data = json.dumps(metrics).encode()

                self.send_data(
                    data,
                    "application/json"
                )

            except Exception as error:
                self.send_data(
                    json.dumps({
                        "error": str(error)
                    }).encode(),
                    "application/json",
                    500
                )

        elif self.path == "/":

            page = ROOT / "index.html"

            if page.exists():
                self.send_data(
                    page.read_bytes(),
                    "text/html; charset=utf-8"
                )
            else:
                self.send_data(
                    b"AxiomOS API is running. Dashboard UI pending.",
                    "text/plain"
                )

        else:
            self.send_error(404)

if __name__ == "__main__":

    print("=" * 48)
    print("      AXIOM OS - DASHBOARD SERVER")
    print("=" * 48)
    print("Kernel:", platform.release())
    print("Dashboard: http://127.0.0.1:8080")
    print("Live API:  http://127.0.0.1:8080/api/metrics")
    print("Press Ctrl+C to stop.")

    server = HTTPServer(("127.0.0.1", 8080), Handler)

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nDashboard server stopped.")
    finally:
        server.server_close()
