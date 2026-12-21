#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
../Probe/run.sh create /Engine/Maps/Entry -RenderOffscreen -ExecCmds="A0Create,Quit"
test -s Content/VisualPilot/L_A0_12m.umap
