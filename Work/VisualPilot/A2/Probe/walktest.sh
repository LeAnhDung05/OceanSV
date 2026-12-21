#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
log="$HOME/Library/Containers/com.YourCompany.OceanSurvival/Data/Library/Caches/A2-explore/walk.log"
../Launch.command 4 -RenderOffscreen -nosplash -nosound -unattended -NoScreenMessages -NoCrashDialog -abslog="$log" -A2Audit -benchmark -FPS=30 -BENCHMARKSECONDS=3 > ../Evidence/walk.out 2>&1
cp "$log" ../Evidence/walk.log
grep 'A2 walk' "$log"
grep 'A2 placement' "$log" |head -3
