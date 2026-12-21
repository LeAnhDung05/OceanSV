#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" OceanSurvivalEditor Mac Development -Project="$PWD/OceanSurvival.uproject" -WaitMutex > ../Evidence/probe-build.log 2>&1 || { tail -85 ../Evidence/probe-build.log;exit 1; }
tail -6 ../Evidence/probe-build.log
