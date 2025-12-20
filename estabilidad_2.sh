#!/bin/bash

cd query || exit 1

CANT=100
PRIORIDAD=20
TYPES=(AGING_1 AGING_2 AGING_3 AGING_4)

for ((i=0; i<CANT; i++)); do
  TIPO=${TYPES[$((i % 4))]}
  echo "Lanzando query $i tipo $TIPO"
  nohup ./bin/query query.config "$TIPO" "$PRIORIDAD" &
  sleep 0.1
done

wait
