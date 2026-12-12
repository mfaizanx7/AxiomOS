import json
import subprocess
import time

from datetime import datetime

cached_logs = []
last_refresh = 0

def get_kernel_logs():

    global cached_logs, last_refresh

    now = time.monotonic()

    if now - last_refresh < 5:
        return cached_logs

    last_refresh = now

    try:

        result = subprocess.run(
            [
                "journalctl",
                "-k",
                "-b",
                "--no-pager",
                "-o", "json",
                "--grep=^(AxiomOS:|AxiomOS kernel|[ ]*AXIOM OS)"
            ],
            capture_output=True,
            text=True,
            timeout=3
        )

        if result.returncode != 0:
            return cached_logs

        logs = []

        for line in result.stdout.splitlines():

            try:

                entry = json.loads(line)

                message = entry.get("MESSAGE", "")

                timestamp = int(
                    entry.get("__REALTIME_TIMESTAMP", "0")
                ) / 1000000

                priority = int(entry.get("PRIORITY", "6"))

                category = "KERNEL"

                if priority <= 3:
                    category = "ERROR"
                elif priority == 4:
                    category = "WARNING"

                logs.append({
                    "time": datetime.fromtimestamp(
                        timestamp
                    ).strftime("%H:%M:%S"),
                    "category": category,
                    "message": message.strip(),
                    "source": "Linux kernel journal"
                })

            except (ValueError, TypeError):
                continue

        cached_logs = list(reversed(logs[-100:]))

    except (OSError, subprocess.TimeoutExpired):
        pass

    return cached_logs
