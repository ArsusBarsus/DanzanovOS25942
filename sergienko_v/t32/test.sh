#!/bin/sh
set -e

cd "$(dirname "$0")"

gcc server.c -o server -lsocket -lnsl
gcc client.c -o client -lsocket -lnsl

./server &
pid=$!

trap 'kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :' 0

sleep 1

echo "Starting clients..."

set --

for ch in a b c d e f g h i j k l m n o p q r s t
do
    msg=""
    for i in 1 2 3 4 5 6 7 8 9 10 11
    do
        msg="$msg$ch"
    done
    set -- "$@" "$msg"
done

./client task32.sock "$@" &
p1=$!

set --

for ch in 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0
do
    msg=""
    for i in 1 2 3 4 5 6 7 8 9 10 11
    do
        msg="$msg$ch"
    done
    set -- "$@" "$msg"
done

./client task32.sock "$@" &
p2=$!

wait "$p1"
wait "$p2"

sleep 1
echo "completed"

