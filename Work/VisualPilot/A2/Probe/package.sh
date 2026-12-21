#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/OceanSurvival.uproject" -nop4 -ubtargs="-MaxParallelActions=3" -platform=Mac -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -utf8output -unattended -noXcode -noCodeSign > ../Evidence/package.log 2>&1
