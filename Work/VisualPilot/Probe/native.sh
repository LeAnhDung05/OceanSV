#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
root=$(cd ..;pwd)
mode=${1:-Bench}
data="$HOME/Library/Containers/com.YourCompany.OceanSurvival/Data/Library/Caches/A0-Ocean-1221"
mkdir -p "$data/Saved/VisualPilot/$mode"
exe=$(find Saved/StagedBuilds/Mac -path "*/Contents/MacOS/OceanSurvival" -type f | head -1)
test -x "$exe"
pmset -g batt > "$root/Evidence/$mode-power.txt"
pmset -g custom >> "$root/Evidence/$mode-power.txt"
"$exe" /Engine/Maps/Entry -A0="$mode" -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoVSync -nosplash -nosound -unattended -NoScreenMessages -NoCrashDialog -userdir="$data" -abslog="$data/$mode.log" -ExecCmds="t.MaxFPS 0,r.VSync,r.ScreenPercentage,r.AntiAliasingMethod,r.Shadow.Virtual.Enable,r.DynamicGlobalIlluminationMethod,sg.ShadowQuality,sg.EffectsQuality,sg.TextureQuality,sg.GlobalIlluminationQuality,sg.FoliageQuality,sg.ViewDistanceQuality,sg.PostProcessQuality,sg.AntiAliasingQuality,sg.ReflectionQuality,sg.ShadingQuality,sg.LandscapeQuality,r.TextureStreaming,r.Streaming.PoolSize" > "$root/Evidence/$mode.out" 2>&1
cp -R "$data/Saved/VisualPilot/$mode" "$root/Native/"
if test -s "$data/$mode.log"; then cp "$data/$mode.log" "$root/Evidence/"; fi
pmset -g batt >> "$root/Evidence/$mode-power.txt"
