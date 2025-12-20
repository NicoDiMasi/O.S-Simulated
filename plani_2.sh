#!/bin/bash

cd query
./bin/query query.config AGING_1 4 
./bin/query query.config AGING_2 3 
./bin/query query.config AGING_3 5 
./bin/query query.config AGING_4 1 

wait
