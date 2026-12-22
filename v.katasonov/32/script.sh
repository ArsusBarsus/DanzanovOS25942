#!/bin/bash

SOCKET=./socket

echo "- Clearing old socket -"
rm -f $SOCKET

echo "- Server start -"
./server &
SERVER_PID=$!
sleep 1

echo "- Client start -"

(
  while true; do
    printf "words "
    sleep 0.02
  done
) | ./client &

CLIENT1_PID=$!

(
  while true; do
    printf "text "
    sleep 0.02
  done
) | ./client &

CLIENT2_PID=$!

sleep 10

echo
echo "- Stopping -"

kill $CLIENT1_PID $CLIENT2_PID 2>/dev/null
kill $SERVER_PID 2>/dev/null

wait 2>/dev/null

echo "- Done -"
