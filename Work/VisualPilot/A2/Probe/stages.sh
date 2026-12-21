#!/bin/bash
set -eu
cd "$(dirname "$0")/../Trial"
for pair in "$@"; do
 case $pair in
 A0) set -- 0;;
 B[1234]) set -- "${pair#B}";;
 clay[01]) set -- "${pair#clay}" -A2Clay;;
 leafGrey) set -- 3 -A2LeafClay;;
 seed) set -- 4 -A2Salt=417;;
 *) set -- 4;;
 esac
 date
 echo "$pair" "$@"
 ../Probe/shot.sh "$pair" "$@"
done
