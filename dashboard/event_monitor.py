import time

from collections import deque
from datetime import datetime

events = deque(maxlen=100)

previous = None

def add_event(category, message):

    events.appendleft({
        "time": datetime.now().strftime("%H:%M:%S"),
        "category": category,
        "message": message,
        "source": "Live observation"
    })

def monitor_events(data):

    global previous

    current = {
        "modules": data.get("modules") or {},
        "driver": data.get("driver") or {},
        "quantum": data.get("rr_quantum"),
        "threshold": data.get("memory_threshold")
    }

    if previous is None:

        add_event(
            "SYSTEM",
            "AxiomOS event monitoring initialized"
        )

        for name, loaded in current["modules"].items():

            if loaded:
                add_event(
                    "MODULE",
                    name + " detected as loaded"
                )

        previous = current

        return list(events)

    for name, loaded in current["modules"].items():

        old = previous["modules"].get(name)

        if old != loaded:

            add_event(
                "MODULE",
                name + (" loaded" if loaded else " unloaded")
            )

    labels = {
        "Total Opens": "Device open counter",
        "Total Bytes Read": "Device bytes read",
        "Total Bytes Written": "Device bytes written",
        "Buffer Used": "Device buffer occupancy"
    }

    for key, label in labels.items():

        old = previous["driver"].get(key)
        new = current["driver"].get(key)

        if old != new and new is not None:

            add_event(
                "DEVICE",
                f"{label}: {old} -> {new}"
            )

    if previous["quantum"] != current["quantum"]:

        add_event(
            "SCHEDULER",
            f"RR quantum changed to {current['quantum']} ms"
        )

    if previous["threshold"] != current["threshold"]:

        add_event(
            "MEMORY",
            f"Warning threshold changed to {current['threshold']} MB"
        )

    previous = current

    return list(events)
