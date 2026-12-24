#!/bin/sh
SOCK=/tmp/upsock

./task32s "$SOCK" &
SERVER=$!
sleep 0.3

CLIENTS=""
for i in 1 2 3; do
    ./task31c "$SOCK" 1000 "client $i" &
    CLIENTS="$CLIENTS $!"
done

wait $CLIENTS
sleep 0.3

kill -TERM "$SERVER"
wait "$SERVER"