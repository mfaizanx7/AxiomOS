#!/bin/bash

set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

EXPECTED="6.12.1-final-G1-axiomos"

if [ "$(uname -r)" != "$EXPECTED" ]; then
    echo "[ERROR] Incompatible kernel."
    exit 1
fi

echo "[PASS] AxiomOS kernel verified"

for module in scheduler/schedinfo.ko memory/memstat.ko drivers/axiomdriver.ko
do
    name=$(basename "$module" .ko)

    if [ -d "/sys/module/$name" ]; then
        echo "[PASS] $name already loaded"
    else
        sudo insmod "$ROOT/$module"
        echo "[PASS] $name loaded successfully"
    fi
done

echo "[SUCCESS] AxiomOS kernel environment ready"
