#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mpicc -O2 -Wall -Wextra integral.c -lm -o integral
mkdir -p results
for N in 1000 1000000 100000000; do
  for p in 1 2 3 4 5 6 7 8 12; do
    mpiexec -np "$p" ./integral "$N"
  done
done > results/new_output.txt
