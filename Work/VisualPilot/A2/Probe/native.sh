#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
root=$(cd ..;pwd)
mode=$1
stage=$2
label=$3
run=$4
shift 4
data="$HOME/Library/Containers/com.YourCompany.OceanSurvival/Data/Library/Caches/A2-1221-$label-$run"
if [[ $mode == Check ]]; then data="$HOME/Library/Containers/com.YourCompany.OceanSurvival/Data/Library/Caches/A2-1221-persistence"; fi
src="$data/Saved/VisualPilot/$mode"
out="$root/Native/$label"
log="$root/Evidence/${label}_$run"
mkdir -p "$src" "$out"
exe=$(find Saved/StagedBuilds/Mac -path "*/Contents/MacOS/OceanSurvival" -type f | head -1)
test -x "$exe"
date
echo "$mode" "$stage" "$label" "$run" "$@"
touch "$log.start"
pmset -g batt > "$log-power.txt"
pmset -g custom >> "$log-power.txt"
commands="t.MaxFPS 0,r.VSync,r.ScreenPercentage,r.AntiAliasingMethod,r.Shadow.Virtual.Enable,r.DynamicGlobalIlluminationMethod,sg.ShadowQuality,sg.EffectsQuality,sg.TextureQuality,sg.GlobalIlluminationQuality,sg.FoliageQuality,sg.ViewDistanceQuality,sg.PostProcessQuality,sg.AntiAliasingQuality,sg.ReflectionQuality,sg.ShadingQuality,sg.LandscapeQuality,r.TextureStreaming,r.Streaming.PoolSize"
if [[ $mode == Bench ]];then
 set -- -A2Single -csvGpuStats "$@"
 commands="$commands,stat gpu,r.GPUCsvStatsEnabled"
fi
if [[ $label == FogOff ]];then commands="$commands,r.Fog 0";fi
"$exe" /Engine/Maps/Entry -A0="$mode" -A2Stage="$stage" -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoVSync -nosplash -nosound -unattended -NoScreenMessages -NoCrashDialog -userdir="$data" -abslog="$data/run.log" -ExecCmds="$commands" "$@" > "$log.out" 2>&1
cp "$data/run.log" "$log.log"
pmset -g batt >> "$log-power.txt"
case $mode in
 Bench) for x in path ue; do test "$src/${x}1.csv" -nt "$log.start";cp "$src/${x}1.csv" "$out/${x}$run.csv";done;;
 Check) cp "$src/loaded.png" "$out/loaded$run.png"; grep 'A2 check' "$log.log";;
 Clip) cp "$src"/move*.png "$out/";;
esac
grep -E 'A0 warm|A0 end|A2 missing|A2 stage' "$log.log" |tail -4
