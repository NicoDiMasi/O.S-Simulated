#!/bin/bash

cd query

gnome-terminal -- bash -c "./bin/query query.config AGING_1 4; exec bash"

sleep 0.2

gnome-terminal -- bash -c "./bin/query query.config AGING_2 3; exec bash"

sleep 0.2

gnome-terminal -- bash -c "./bin/query query.config AGING_3 5; exec bash"

sleep 0.2

gnome-terminal -- bash -c "./bin/query query.config AGING_4 1; exec bash"
 