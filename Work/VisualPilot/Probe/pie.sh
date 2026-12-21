#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
folder=Saved/VisualPilot/Still
test -s Content/VisualPilot/L_A0_12m.umap
cp "$folder/plan.txt" "$folder/full.txt"
trap 'mv "$folder/full.txt" "$folder/plan.txt"' EXIT
grep -E '^(A05|Leaf|A2|Near3) .* (Lit|SM_[A-Za-z]+|Ground|Restored)$' "$folder/full.txt" > "$folder/plan.txt"
../Probe/run.sh pie /Game/VisualPilot/L_A0_12m -RenderOffscreen -A0=Still -ExecCmds=A0PIE
mkdir -p ../Evidence/PIE
cp "$folder/plan.txt" ../Evidence/PIE/
while read -r name rest; do cp "$folder/${name}_${rest##* }.png" ../Evidence/PIE/; done < "$folder/plan.txt"
