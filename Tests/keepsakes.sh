#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
app=$(mktemp "${TMPDIR:-/tmp}/ural-keepsakes.XXXXXX")
trap 'rm -f "$app"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -ISource/ALongLife Tests/keepsakes.cpp -o "$app"
"$app"
node Tests/run.js Evening.spec.js
