#!/bin/bash

cd query

./bin/query query.config ESCRITURA_ARCHIVO_COMMITED 1 
sleep(0.2)
./bin/query query.config FILE_EXISTENTE 1 
sleep(0.2)
./bin/query query.config LECTURA_FUERA_DEL_LIMITE 1 
sleep(0.2)
./bin/query query.config TAG_EXISTENTE 1 

wait
