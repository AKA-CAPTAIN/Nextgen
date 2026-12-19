#!/usr/bin/env bash
# Measures launcher startup (time until the --alive file appears) and RSS.
# usage: tools/bench/startup.sh [path-to-nextgen] [data-dir]
# Notes: runs with the offscreen Qt platform, so it is an upper-level
# indicator, not a frame-accurate rendering benchmark.
set -euo pipefail

BIN=${1:-build/nextgen}
DATA=${2:-$HOME/.local/share/PrismLauncher}
RUNS=${RUNS:-5}

measure_once() {
    local dir=$1
    local start end rss
    QT_QPA_PLATFORM=offscreen "$BIN" --dir "$dir" --alive >/dev/null 2>&1 &
    local pid=$!
    start=$(date +%s%N)
    while [ ! -f "$dir/live.check" ] && kill -0 "$pid" 2>/dev/null; do
        sleep 0.02
    done
    end=$(date +%s%N)
    rss=$(ps -o rss= -p "$pid" 2>/dev/null | tr -d ' ' || echo 0)
    kill "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
    rm -f "$dir/live.check"
    echo $(( (end - start) / 1000000 )) "${rss:-0}"
}

echo "binary: $BIN"
echo "data:   $DATA"
TMP=$(mktemp -d)
read -r COLD_MS COLD_RSS <<< "$(measure_once "$TMP")"
echo "cold start (empty data dir): ${COLD_MS} ms, RSS $(( COLD_RSS / 1024 )) MB"
for i in $(seq "$RUNS"); do
    read -r MS RSS <<< "$(measure_once "$TMP")"
    echo "warm $i: ${MS} ms, RSS $(( RSS / 1024 )) MB"
done
rm -rf "$TMP"

if [ -d "$DATA" ]; then
    for i in 1 2 3; do
        read -r MS RSS <<< "$(measure_once "$DATA")"
        echo "with your real instances $i: ${MS} ms, RSS $(( RSS / 1024 )) MB"
    done
fi
