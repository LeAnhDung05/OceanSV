#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
folder=Saved/VisualPilot/Still
dest=../Evidence/EntryCheck
mkdir -p "$dest"
test ! -e "$folder/full.txt"
cp "$folder/plan.txt" "$folder/full.txt"
trap 'mv "$folder/full.txt" "$folder/plan.txt"' EXIT
awk '$11=="Warmup" || $11=="Lit"' "$folder/full.txt" > "$folder/plan.txt"
../Probe/run.sh entryProbe /Engine/Maps/Entry -game -RenderOffscreen -windowed -ResX=1280 -ResY=720 -A0=Still -NoVSync -ExecCmds="t.MaxFPS 0,stat gpu,stat unit"
cp "$folder/plan.txt" "$dest/"
while read -r name rest; do cp "$folder/${name}_${rest##* }.png" "$dest/"; done < "$folder/plan.txt"
