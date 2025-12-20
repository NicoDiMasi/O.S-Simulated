#!/bin/bash

cd query

./bin/query query.config FIFO_1 1 &
sleep(0.2)
./bin/query query.config FIFO_2 1 &
sleep(0.2)
./bin/query query.config FIFO_3 1 &
sleep(0.2)
./bin/query query.config FIFO_4 1 &

wait
