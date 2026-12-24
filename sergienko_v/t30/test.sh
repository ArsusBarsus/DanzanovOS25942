#!/bin/sh
set -e

cd "$(dirname "$0")"

gcc server.c -o server -lsocket -lnsl
gcc client.c -o client -lsocket -lnsl

./server &
pid=$!
trap 'kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :' EXIT

sleep 1
echo "Message: Hello World 123"
./client "Hello World 123"

wait "$pid"
trap - EXIT
echo "completed"
