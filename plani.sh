#!/bin/bash

cd query
./bin/query query.config FIFO_1 1 &
./bin/query query.config FIFO_2 1 &
./bin/query query.config FIFO_3 1 &
./bin/query query.config FIFO_4 1 &

wait
