#!/bin/bash

set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

echo "========================================"
echo "          AXIOM OS LAUNCHER"
echo "========================================"

"$ROOT/scripts/load_modules.sh"

cd "$ROOT/dashboard"

if ! curl -fsS --max-time 2 \
    http://127.0.0.1:8080/api/metrics > /dev/null
then
    nohup setsid python3 server.py \
        > "$ROOT/dashboard/server.log" 2>&1 < /dev/null &

    for i in $(seq 1 15)
    do
        if curl -fsS --max-time 2 \
            http://127.0.0.1:8080/api/metrics > /dev/null
        then
            break
        fi
        sleep 1
    done
fi

if ! curl -fsS --max-time 2 \
    http://127.0.0.1:8080/api/metrics > /dev/null
then
    echo "[ERROR] Dashboard server unavailable"
    exit 1
fi

echo "[PASS] Dashboard server online"

nohup setsid google-chrome-stable \
    --disable-gpu \
    --disable-extensions \
    --no-first-run \
    --user-data-dir="$HOME/.axiomos-browser" \
    --app=http://127.0.0.1:8080 \
    > "$ROOT/dashboard/browser.log" 2>&1 < /dev/null &

echo "[SUCCESS] AxiomOS launched"
