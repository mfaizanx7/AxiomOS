#!/bin/bash

ROOT="$HOME/AxiomOS"

exec >> "$ROOT/dashboard/launcher.log" 2>&1

echo "Launch requested: $(date)"

if [ "$(uname -r)" != "6.12.1-final-G1-axiomos" ]; then
    notify-send "AxiomOS" "Compatible kernel required"
    exit 1
fi

for module in schedinfo memstat axiomdriver
do
    if [ ! -d "/sys/module/$module" ]; then
        notify-send "AxiomOS" "Kernel module missing: $module"
        exit 1
    fi
done

notify-send "AxiomOS" "Starting Kernel Control Centre..."

"$ROOT/scripts/launch_axiomos.sh"
