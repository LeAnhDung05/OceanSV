#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
P="$(cd ..; pwd)"
ED="/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
name=$1
shift
"$ED" "$PWD/OceanSurvival.uproject" "$@" -unattended -NoP4 -nosplash -nosound -NoScreenMessages -NoCrashDialog -abslog="$P/Evidence/$name.log" >"$P/Evidence/$name.out" 2>&1
