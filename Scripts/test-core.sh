#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
exe="$(mktemp -t oceantest.XXXXXX)"
trap 'rm -f "$exe"' EXIT
"${CXX:-clang++}" -std=c++20 -O2 -Wall -Wextra -Werror -pedantic \
    -I Source/OceanSurvival/Core Source/OceanSurvival/Core/*.cpp Tests/SurvivalTests.cpp Tests/VisualTests.cpp -o "$exe" "$@"
"$exe"
