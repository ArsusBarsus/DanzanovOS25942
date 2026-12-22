#!/bin/sh
set -u

BASE_DIR="${1:-.}"
cd "$BASE_DIR" || exit 1

cleanup() {
    if [ -n "${SERVER_PID:-}" ]; then
        kill "$SERVER_PID" 2>/dev/null || true
        wait "$SERVER_PID" 2>/dev/null || true
    fi
    rm -f server31 client31 server32 /tmp/uds_lab31.sock /tmp/uds_lab32.sock
}
trap cleanup EXIT INT TERM

echo "=== Building lab31 & lab32 ==="
gcc -Wall -Wextra lab31/server.c -lsocket -lnsl -o server31 || exit 1
gcc -Wall -Wextra lab31/client.c -lsocket -lnsl -o client31 || exit 1
gcc -Wall -Wextra lab32/server.c -lsocket -lnsl -o server32 || exit 1

echo "=== Lab 31 (poll): two concurrent clients ==="
./server31 &
SERVER_PID=$!
sleep 0.3

# Первый клиент держит соединение и шлёт две порции с паузой;
# второй подключается параллельно и не ждёт завершения первого.
{
    printf "alpha-part1 "
    sleep 1
    printf "alpha-part2\n"
} | ./client31 - /tmp/uds_lab31.sock &
C1_PID=$!

./client31 "beta-fast-message" /tmp/uds_lab31.sock &
C2_PID=$!

wait "$C1_PID" "$C2_PID"
sleep 0.3
kill "$SERVER_PID" 2>/dev/null || true
wait "$SERVER_PID" 2>/dev/null || true
unset SERVER_PID

echo "=== Lab 32 (async signal I/O): two concurrent clients ==="
./server32 &
SERVER_PID=$!
sleep 0.3

{
    printf "gamma-part1 "
    sleep 1
    printf "gamma-part2\n"
} | ./client32 - /tmp/uds_lab32.sock &
C1_PID=$!

./client32 "delta-fast-message" /tmp/uds_lab32.sock &
C2_PID=$!

wait "$C1_PID" "$C2_PID"
sleep 0.3
