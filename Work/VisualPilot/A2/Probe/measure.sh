#!/bin/bash
set -eu
cd "$(dirname "$0")"
./walktest.sh
sleep 5
i=0
for order in "0 1 2 3 4" "4 3 2 1 0" "2 4 0 1 3"; do
 i=$((i+1))
 for stage in $order; do
    label=B$stage
    if [[ $stage == 0 ]]; then label=A0; fi
    ./native.sh Bench "$stage" "Bench_$label" "$i"
 done
done
./native.sh Bench 4 NoCanopy 1 -A2NoCanopyShadow
./native.sh Bench 4 FlatLeaf 1 -A2FlatLeaf
./native.sh Bench 4 ShortWind 1 -A2ShortWind
./native.sh Bench 4 FogOff 1
./native.sh Bench 4 OldFloorShadow 1 -A2OldFloorShadow
./native.sh Bench 4 Ref4 1
