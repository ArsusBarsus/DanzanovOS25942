#!/bin/sh
set -e

cd "$(dirname "$0")"

gcc server.c -o server -lsocket -lnsl
gcc client.c -o client -lsocket -lnsl

./server &
pid=$!
trap 'kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :' EXIT

sleep 1
echo "Starting clients..."

./client task32.sock "xxxxxxxxxxxxxxx" & p1=$!
./client task32.sock "yyyyyyyyyyyyyyy" & p2=$!
./client task32.sock "zzzzzzzzzzzzzzz" & p3=$!

wait "$p1"
wait "$p2"
wait "$p3"

echo "completed"
