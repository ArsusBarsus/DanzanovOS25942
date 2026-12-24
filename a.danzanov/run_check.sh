#!/bin/sh
set -u

BASE_DIR="${1:-.}"
cd "$BASE_DIR" || exit 1

SOCK31="/tmp/uds_lab31.sock"
SOCK32="/tmp/uds_lab32.sock"
LOG31="/tmp/lab31_check.log"
LOG32="/tmp/lab32_check.log"
SERVER_PID=""

cleanup() {
    if [ -n "$SERVER_PID" ]; then
        kill "$SERVER_PID" 2>/dev/null || true
        wait "$SERVER_PID" 2>/dev/null || true
    fi
    rm -f server31 client31 server32 "$SOCK31" "$SOCK32" "$LOG31" "$LOG32"
}
trap cleanup EXIT INT TERM

run_flood_clients() {
    SOCK="$1"
    PIDS=""
    for tag in A B C D E F G H; do
        (
            for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
                ./client31 "${tag}-${n}-xxxxxxxxxxxxxxxxxxxxxxxx" "$SOCK" >/dev/null 2>&1 || true
            done
        ) &
        PIDS="$PIDS $!"
    done
    for p in $PIDS; do
        wait "$p" 2>/dev/null || true
    done
}

echo "=== Build ==="
gcc -Wall -Wextra lab31/server.c -lsocket -lnsl -o server31 || exit 1
gcc -Wall -Wextra lab31/client.c -lsocket -lnsl -o client31 || exit 1
gcc -Wall -Wextra lab32/server.c -lsocket -lnsl -o server32 || exit 1

echo "=== Lab 31 (poll): interleaved clients ==="
./server31 "$SOCK31" >"$LOG31" 2>&1 &
SERVER_PID=$!
sleep 0.3
run_flood_clients "$SOCK31"
sleep 0.4
kill "$SERVER_PID" 2>/dev/null || true
wait "$SERVER_PID" 2>/dev/null || true
SERVER_PID=""
head -n 30 "$LOG31"
echo "--- lab31 lines: $(wc -l < "$LOG31") ---"

echo "=== Lab 32 (async signal I/O): interleaved clients ==="
./server32 "$SOCK32" >"$LOG32" 2>&1 &
SERVER_PID=$!
sleep 0.3
run_flood_clients "$SOCK32"
sleep 0.4
kill "$SERVER_PID" 2>/dev/null || true
wait "$SERVER_PID" 2>/dev/null || true
SERVER_PID=""
head -n 30 "$LOG32"
echo "--- lab32 lines: $(wc -l < "$LOG32") ---"
