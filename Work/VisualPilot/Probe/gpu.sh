#!/bin/bash
# Extra profiling only. Do not replace the uninstrumented CSV baseline.
set -eu
cd "$(dirname "$0")/../Trial"
root=$(cd ..;pwd)
data="$HOME/Library/Containers/com.YourCompany.OceanSurvival/Data/Library/Caches/A0-Ocean-GPU"
mkdir -p "$data/Saved/VisualPilot/Bench" "$root/Native/GPU"
exe=$(find Saved/StagedBuilds/Mac -path "*/Contents/MacOS/OceanSurvival" -type f | head -1)
test -x "$exe"
"$exe" /Engine/Maps/Entry -A0=Bench -csvGpuStats -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoVSync -nosplash -nosound -unattended -NoScreenMessages -NoCrashDialog -userdir="$data" -abslog="$data/GPU.log" -ExecCmds="t.MaxFPS 0,stat gpu,r.GPUCsvStatsEnabled,r.ScreenPercentage,r.VSync,r.AntiAliasingMethod" > "$root/Evidence/GPU.out" 2>&1
cp "$data/Saved/VisualPilot/Bench/"*.csv "$root/Native/GPU/"
cp "$data/GPU.log" "$root/Evidence/"
