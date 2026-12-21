#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
clang++ -std=c++20 -O2 -I Source/OceanSurvival Source/OceanSurvival/Core/*.cpp ../Probe/events.cpp -o ../Probe/events
../Probe/events ../Evidence/readback.osv > ../Evidence/events.log
bash Scripts/test-core.sh > ../Evidence/core.log
