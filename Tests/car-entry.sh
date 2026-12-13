#!/bin/sh
# No UE installation required. Compile the gameplay helper and exercise the real game rules.
set -eu
cd "$(dirname "$0")/.."
runner=$(mktemp "${TMPDIR:-/tmp}/ural-entry.XXXXXX")
trap 'rm -f "$runner"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -ISource/ALongLife Tests/car-entry.cpp -o "$runner"
"$runner"
node Tests/run.js Boarding.spec.js
