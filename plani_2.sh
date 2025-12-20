#!/bin/bash

cd query
./bin/query query.config AGING_1 4 &
sleep(0.2)
./bin/query query.config AGING_2 3 &
sleep(0.2)
./bin/query query.config AGING_3 5 &
sleep(0.2)
./bin/query query.config AGING_4 1 &

wait
