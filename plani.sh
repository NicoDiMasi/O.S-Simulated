#!/bin/bash

cd query
./bin/query query1.config FIFO_1 1 &
./bin/query query2.config FIFO_2 1 &
./bin/query query3.config FIFO_3 1 &
./bin/query query3.config FIFO_4 1 &

wait
