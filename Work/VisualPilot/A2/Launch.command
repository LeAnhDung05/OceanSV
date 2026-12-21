#!/bin/bash
set -eu
cd "$(dirname "$0")/Trial"
exe=$(find Saved/StagedBuilds/Mac -path "*/Contents/MacOS/OceanSurvival" -type f | head -1)
test -x "$exe"
data="$HOME/Library/Containers/com.YourCompany.OceanSurvival/Data/Library/Caches/A2-explore"
mkdir -p "$data"
exec "$exe" /Engine/Maps/Entry -A2Walk -A2Stage="${1:-4}" -windowed -ResX=1280 -ResY=720 -userdir="$data" "${@:2}"
