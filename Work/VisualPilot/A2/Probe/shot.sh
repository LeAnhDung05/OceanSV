#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
name=$1
stage=$2
shift 2
folder=Saved/VisualPilot/Still
dest=../Evidence/$name
mkdir -p "$dest"
python3 -B ../Probe/shots.py "$name"
cp "$folder/plan.txt" "$dest/"
if [[ "$name" = pie ]];then
 ../Probe/run.sh "$name" /Game/VisualPilot/L_A0_12m -RenderOffscreen -A0=Still -A2Audit -A2Stage="$stage" -ExecCmds=A0PIE "$@"
else
 map=/Game/VisualPilot/L_A0_12m
 if [[ "$name" = entry ]];then map=/Engine/Maps/Entry;fi
 ../Probe/run.sh "$name" "$map" -game -RenderOffscreen -windowed -ResX=1280 -ResY=720 -A0=Still -A2Stage="$stage" -A2Audit -NoVSync -ExecCmds="t.MaxFPS 0" "$@"
fi
while read -r cam rest;do
 file="${cam}_${rest##* }.png"
 test "$folder/$file" -nt "$dest/plan.txt"
 cp "$folder/$file" "$dest/"
done < "$folder/plan.txt"
grep 'A0 shot' "../Evidence/$name.log" |tail -1
