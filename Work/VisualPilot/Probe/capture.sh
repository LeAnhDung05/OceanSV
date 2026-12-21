#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
test ! -e Saved/VisualPilot/Still/full.txt
python3 ../Probe/plan.py
../Probe/shoot.sh still
mkdir -p ../Evidence/A0
python3 - <<'PY'
from pathlib import Path
from shutil import copy2
at=Path('Saved/VisualPilot/Still')
dest=Path('../Evidence/A0')
copy2(at/'plan.txt',dest)
for line in (at/'plan.txt').read_text().splitlines():
 a=line.split()
 copy2(at/(a[0]+'_'+a[-1]+'.png'),dest)
PY
