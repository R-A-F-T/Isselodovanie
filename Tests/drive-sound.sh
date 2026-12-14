#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
runner=$(mktemp "${TMPDIR:-/tmp}/ural-engine.XXXXXX")
trap 'rm -f "$runner"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -ISource/ALongLife Tests/drive-sound.cpp -o "$runner"
"$runner"
