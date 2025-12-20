#!/bin/bash
set -euo pipefail

cd query
mkdir -p logs

run_many () {
  local tag="$1"
  local n="$2"
  local prio="$3"
  for i in $(seq 1 "$n"); do
    ./bin/query query.config "$tag" "$prio" > "logs/${tag}_${i}.log" 2>&1 &
    sleep 0.1
  done
}

run_many AGING_1 25 20
run_many AGING_2 25 20
run_many AGING_3 25 20
run_many AGING_4 25 20

wait