import threading
import time
import copy

from benchmark_engine import BENCHMARKS, run_benchmark

lock = threading.Lock()

state = {
    "running": False,
    "benchmark": None,
    "started": None,
    "result": None
}

def worker(key):

    try:
        result = run_benchmark(key)
    except Exception as error:
        result = {
            "status": "ERROR",
            "error": str(error)
        }

    with lock:
        state["result"] = result
        state["running"] = False

def start_benchmark(key):

    if key not in BENCHMARKS:
        return {"error": "Unknown benchmark"}, 400

    with lock:

        if state["running"]:
            return {"error": "Benchmark already running"}, 409

        state.update({
            "running": True,
            "benchmark": key,
            "started": time.time(),
            "result": None
        })

    thread = threading.Thread(
        target=worker,
        args=(key,),
        daemon=True
    )

    thread.start()

    return {
        "status": "STARTED",
        "benchmark": key
    }, 202

def benchmark_status():

    with lock:
        result = copy.deepcopy(state)

    if result["running"]:
        result["elapsed"] = round(
            time.time() - result["started"], 1
        )

    return result
