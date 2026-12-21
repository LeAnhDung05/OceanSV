#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
name=${1:-still}
test -s Content/VisualPilot/L_A0_12m.umap
../Probe/run.sh "$name" /Game/VisualPilot/L_A0_12m -game -A0=Still -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoVSync -ExecCmds="t.MaxFPS 0"
