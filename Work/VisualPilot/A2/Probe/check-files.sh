#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
root="$PWD/A2/Evidence"
(cd ../..; shasum -a 256 -c Work/VisualPilot/Evidence/base.sha256) > "$root/base-check.txt"
shasum -a 256 -c Evidence/A0.sha256 > "$root/A0-check.txt"
shasum -a 256 -c A2/Evidence/n1.sha256 > "$root/N1-check.txt"
for f in "$root"/{base,A0,N1}-check.txt; do echo "$f $(grep -c ': OK' "$f")";done
cd A2/Trial
for d in Content Config Source Scripts Tests Tools OceanSurvival.uproject;do
    diff -qr "../../Trial/$d" "$d" || test $? = 1
done > ../Evidence/trial-diff.txt
find Source Config Content -type f ! -name .DS_Store -exec shasum -a 256 {} + > ../Evidence/Trial.sha256
