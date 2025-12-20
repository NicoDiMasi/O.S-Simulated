#!/bin/bash

cd query
./bin/query query.config STORAGE_1 0 
./bin/query query.config STORAGE_2 2 
./bin/query query.config STORAGE_3 4 
./bin/query query.config STORAGE_4 6 

wait
